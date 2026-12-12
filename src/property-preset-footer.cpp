#include "property-preset-footer.h"
#include "property-presets.h"
#include "dock-header-button.h"
#include "filter-chain-presets.h"
#include <obs.hpp>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QBoxLayout>
#include <QComboBox>
#include <QToolButton>
#include <QMenu>
#include <QInputDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QListWidget>
#include <QPointer>
#include <QTimer>
#include <QMap>
#include <QSignalBlocker>
#include <QPushButton>
#include <functional>
Q_DECLARE_METATYPE(OBSSource);
namespace augment {
namespace {
QString utf8(const char *s){return s?QString::fromUtf8(s):QString{};}
QString typeOf(obs_source_t *s){
    if(!s)return {};
    return (obs_source_get_type(s)==OBS_SOURCE_TYPE_FILTER?QStringLiteral("filter:"):QStringLiteral("input:"))+utf8(obs_source_get_id(s));
}
OBSSource titleTarget(QDialog *dialog,bool filters){
    const auto format=utf8(obs_frontend_get_locale_string(filters?"Basic.Filters.Title":"Basic.PropertiesWindow"));
    if(!format.contains("%1"))return {};
    struct Lookup{QString format,title;OBSSource result;int count=0;};
    Lookup lookup{format,dialog->windowTitle(),{},0};
    auto match=[](void *p,obs_source_t *s){
        auto &l=*static_cast<Lookup*>(p);
        if(!obs_source_removed(s)&&l.format.arg(utf8(obs_source_get_name(s)))==l.title){
            if(l.result==s)return true;
            ++l.count;l.result=s;
        }
        return true;
    };
    obs_enum_sources(match,&lookup);
    // Scene sources aren't included by all OBS source enumerators.
    if(filters)obs_enum_scenes(match,&lookup);
    return lookup.count==1?lookup.result:OBSSource{};
}
OBSSource listTarget(QListWidget *list){
    if(!list||!list->currentItem())return {};
    const auto v=list->currentItem()->data(Qt::UserRole);
    if(v.metaType()!=QMetaType::fromType<OBSSource>())return {};
    return v.value<OBSSource>();
}
QWidget *visibleView(QDialog *dialog){
    QWidget *view=nullptr;
    for(auto *w:dialog->findChildren<QWidget*>()){
        if(!w->inherits("OBSPropertiesView")||!w->isVisible())continue;
        if(view)return nullptr;
        view=w;
    }
    return view;
}
QByteArray settingsOf(obs_source_t *source){
    OBSDataAutoRelease data=obs_source_get_settings(source);
    return data?QByteArray(obs_data_get_json(data)):QByteArray{};
}
bool supports(obs_source_t *s){
    if(!s||obs_source_removed(s))return false;
    if(obs_source_get_type(s)!=OBS_SOURCE_TYPE_INPUT&&obs_source_get_type(s)!=OBS_SOURCE_TYPE_FILTER)return false;
    // Deferred native property editors require a separate transaction path.
    auto *props=obs_source_properties(s);
    const bool okay=props&&!(obs_properties_get_flags(props)&OBS_PROPERTIES_DEFER_UPDATE);
    if(props)obs_properties_destroy(props);
    return okay;
}
struct Footer:QWidget {
    Footer(QDialog *owner):QWidget(owner),dialog(owner){
        setObjectName("aftermarket-property-presets");
        auto *layout=new QHBoxLayout(this);layout->setContentsMargins(0,0,0,0);layout->setSpacing(3);
        combo=new QComboBox(this);combo->setObjectName("aftermarket-preset-select");
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setMinimumContentsLength(8);combo->setMaximumWidth(190);
        load=new QToolButton(this);load->setObjectName("aftermarket-preset-load");load->setText("Load");load->setToolTip("Apply selected preset");
        save=new QToolButton(this);save->setObjectName("aftermarket-preset-save");save->setText("Save");save->setToolTip("Save current properties as a new preset");
        more=new DockHeaderButton(DockHeaderGlyph::More,this);more->setObjectName("aftermarket-preset-more");more->setAccessibleName("Manage presets");more->setPopupMode(QToolButton::InstantPopup);more->setToolTip("Manage presets");
        menu=new QMenu(more);more->setMenu(menu);
        update=menu->addAction("Update selected preset…");rename=menu->addAction("Rename…");remove=menu->addAction("Delete…");
        menu->addSeparator();undo=menu->addAction("Undo last preset load");
        menu->addSeparator();importFile=menu->addAction("Import preset…");exportFile=menu->addAction("Export selected preset…");
        chainMode=menu->addAction("Whole filter chain");chainMode->setCheckable(true);chainMode->setVisible(false);
        layout->addWidget(combo);layout->addWidget(load);layout->addWidget(save);layout->addWidget(more);
        setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
    }
    QPointer<QDialog> dialog;
    QPointer<QWidget> view;
    QPointer<QListWidget> lastList;
    QComboBox *combo;QToolButton *load,*save,*more;QMenu *menu;QAction *update,*rename,*remove,*undo,*importFile,*exportFile,*chainMode;
    QString uuid,type,ownerUuid,undoUuid;QByteArray previous,lastApplied;
    bool filter=false,chain=false;
    FilterChain chainBefore,chainAfter;
    QByteArray beforeBytes,afterBytes;
    bool chainUndo=false;
    OBSSource target(){
        if(!dialog)return {};
        if(!chain&&(!view||visibleView(dialog)!=view))return {};
        OBSSource parent=titleTarget(dialog,filter);
        if(!parent||utf8(obs_source_get_uuid(parent))!=ownerUuid)return {};
        if(chain)return parent;
        if(!filter)return utf8(obs_source_get_uuid(parent))==uuid?parent:OBSSource{};
        auto *a=dialog->findChild<QListWidget*>("asyncFilters");
        auto *b=dialog->findChild<QListWidget*>("effectFilters");
        OBSSource x=listTarget(a),y=listTarget(b),result;
        if(x&&y){
            if(lastList==a)result=x;else if(lastList==b)result=y;
        }else result=x?x:y;
        if(!result||obs_filter_get_parent(result)!=parent||utf8(obs_source_get_uuid(result))!=uuid)return {};
        return result;
    }
    void refresh(PropertyPresets &store,const QString &selection={}){
        QString wanted=selection.isEmpty()?combo->currentData().toString():selection;
        QSignalBlocker block(combo);combo->clear();combo->addItem(chain?"Chains…":"Presets…",QString{});
        for(const auto &name:store.names(type))combo->addItem(name,name);
        int i=combo->findData(wanted);combo->setCurrentIndex(i<0?0:i);
        buttons();
    }
    void buttons(){
        bool bound=!uuid.isEmpty()&&!type.isEmpty();
        bool chosen=bound&&!combo->currentData().toString().isEmpty();
        combo->setEnabled(bound);save->setEnabled(bound);load->setEnabled(chosen);update->setEnabled(chosen);
        rename->setEnabled(chosen);remove->setEnabled(chosen);
        importFile->setEnabled(bound);exportFile->setEnabled(chosen);
        undo->setEnabled(bound&&(chain?chainUndo:(uuid==undoUuid&&!previous.isEmpty())));
        chainMode->setChecked(chain);
        more->setToolTip(chain?"Manage whole filter chain presets":"Manage presets");
        combo->setToolTip(chain?"Whole filter chain presets":"Presets for selected source or filter type");
        load->setToolTip(chain?"Replace the whole filter chain with the selected preset":"Apply selected preset");
        save->setToolTip(chain?"Save the whole filter chain as a new preset":"Save current properties as a new preset");
    }
    QByteArray snapshot(obs_source_t *s){return chain?encodeFilters(captureFilters(s)):settingsOf(s);}
    bool apply(const QByteArray &bytes){
        auto source=target();if(!source||!supports(source)||typeOf(source)!=type)return false;
        OBSDataAutoRelease data=obs_data_create_from_json(bytes.constData());
        if(!data)return false;
        // Flush any pending native widget undo callback before changing settings.
        QPointer<QWidget> guarded=view;
        QMetaObject::invokeMethod(view,"ReloadProperties",Qt::DirectConnection);
        if(!guarded||!target()||obs_source_removed(source))return false;
        obs_source_reset_settings(source,data);
        QMetaObject::invokeMethod(guarded,"ReloadProperties",Qt::DirectConnection);
        QMetaObject::invokeMethod(guarded,"SignalChanged",Qt::DirectConnection);
        if(filter)obs_frontend_save();
        return true;
    }
};
}
struct PropertyPresetFooter::State{
    explicit State(QString path):store(std::move(path)){}
    PropertyPresets store;
    QList<QPointer<Footer>> footers;
    bool queued=false;
};
QString nativePropertyTargetScope(QWidget *view){
    if(!view)return {};
    auto *dialog=qobject_cast<QDialog*>(view->window());
    if(!dialog||visibleView(dialog)!=view)return {};
    const bool filters=dialog->inherits("OBSBasicFilters");
    if(!filters&&!dialog->inherits("OBSBasicProperties"))return {};
    OBSSource target=titleTarget(dialog,filters);
    if(!target)return {};
    if(filters){
        const auto a=listTarget(dialog->findChild<QListWidget*>("asyncFilters"));
        const auto b=listTarget(dialog->findChild<QListWidget*>("effectFilters"));
        if(a&&b)return {}; // do not guess between two current selections
        const auto selected=a?a:b;
        if(!selected||obs_source_removed(selected)||obs_filter_get_parent(selected)!=target)return {};
        target=selected;
    }
    const auto uuid=utf8(obs_source_get_uuid(target));
    const auto type=typeOf(target);
    if(uuid.isEmpty()||type.isEmpty())return {};
    return (filters?QStringLiteral("filter:"):QStringLiteral("properties:"))+uuid+":"+type;
}
PropertyPresetFooter::PropertyPresetFooter(QString path,QObject *parent):QObject(parent),state(new State(std::move(path))){
    qApp->installEventFilter(this);schedule();
}
PropertyPresetFooter::~PropertyPresetFooter(){
    qApp->removeEventFilter(this);
    for(auto &f:state->footers)if(f)delete f.data();
}
void PropertyPresetFooter::schedule(){
    if(state->queued)return;state->queued=true;
    QTimer::singleShot(0,this,[this]{state->queued=false;scan();});
}
bool PropertyPresetFooter::eventFilter(QObject *obj,QEvent *event){
    auto *w=qobject_cast<QWidget*>(obj);
    if(!w)return false;
    const auto kind=event->type();
    if(kind==QEvent::Show||kind==QEvent::Hide||kind==QEvent::WindowTitleChange){
        if(w->inherits("OBSBasicProperties")||w->inherits("OBSBasicFilters")||w->inherits("OBSPropertiesView"))schedule();
    }
    if(kind==QEvent::StyleChange&&w->objectName()=="buttonBox")schedule();
    if(kind==QEvent::FocusIn){
        auto *list=qobject_cast<QListWidget*>(w);
        if(list&&(list->objectName()=="asyncFilters"||list->objectName()=="effectFilters")){
            for(auto &f:state->footers)if(f&&list->window()==f->dialog){f->lastList=list;schedule();}
        }
    }
    return false;
}
void PropertyPresetFooter::scan(){
    for(auto it=state->footers.begin();it!=state->footers.end();)if(it->isNull())it=state->footers.erase(it);else ++it;
    for(auto *window:QApplication::topLevelWidgets()){
        auto *dialog=qobject_cast<QDialog*>(window);
        if(!dialog||!dialog->isVisible())continue;
        const bool filter=dialog->inherits("OBSBasicFilters");
        if(!filter&&!dialog->inherits("OBSBasicProperties"))continue;
        auto *box=dialog->findChild<QDialogButtonBox*>("buttonBox");
        auto *layout=box?qobject_cast<QBoxLayout*>(box->layout()):nullptr;
        if(!layout||!box->button(filter?QDialogButtonBox::Close:QDialogButtonBox::Ok))continue;
        Footer *f=nullptr;for(auto &item:state->footers)if(item&&item->dialog==dialog){f=item;break;}
        if(!f){
            f=new Footer(dialog);f->filter=filter;f->chainMode->setVisible(filter);state->footers.append(f);
            for(auto *list:{dialog->findChild<QListWidget*>("asyncFilters"),dialog->findChild<QListWidget*>("effectFilters")}){
                if(!list)continue;
                if(list->hasFocus())f->lastList=list;
                connect(list,&QListWidget::currentRowChanged,f,[this,f,list](int){f->lastList=list;schedule();});
            }
            auto refreshAll=[this,f](const QString &name){
                for(auto &entry:state->footers)if(entry)entry->refresh(state->store,entry==f?name:QString{});
            };
            auto warn=[f](const QString &message){if(!f->dialog)return;auto *box=new QMessageBox(QMessageBox::Warning,"Presets",message,QMessageBox::Ok,f);box->setTextFormat(Qt::PlainText);box->setAttribute(Qt::WA_DeleteOnClose);box->open();};
            // Heap-owned asynchronous prompt; recovery/removal destroys it with the footer.
            auto askName=[f](const QString &title,const QString &initial,std::function<void(QString)> callback){
                auto *prompt=new QInputDialog(f);prompt->setAttribute(Qt::WA_DeleteOnClose);prompt->setWindowTitle(title);
                prompt->setLabelText("Preset name (settings may include local paths or credentials)");prompt->setTextValue(initial);
                QObject::connect(prompt,&QInputDialog::textValueSelected,f,[callback](const QString &value){callback(value.trimmed());});
                prompt->open();
            };
            connect(f->combo,qOverload<int>(&QComboBox::currentIndexChanged),f,[f]{f->buttons();});
            connect(f->save,&QToolButton::clicked,f,[this,f,askName,refreshAll,warn]{
                auto source=f->target();if(!source)return;
                auto type=f->type,uuid=f->uuid;
                askName("Save preset",{},[this,f,type,uuid,refreshAll,warn](QString name){
                    auto target=f->target();if(!target||f->uuid!=uuid||f->type!=type){warn("The preset target changed. Select it again before saving.");return;}
                    QString error;
                    if(!state->store.save(type,name,f->snapshot(target),false,&error)){warn(error);return;}
                    refreshAll(name);
                });
            });
            // Destructive operations require an explicit confirmation; the
            // callback is disconnected if recovery destroys the footer.
            auto confirm=[f](QString title,QString message,std::function<void()> callback){
                auto *prompt=new QMessageBox(QMessageBox::Question,title,message,QMessageBox::Yes|QMessageBox::No,f);
                prompt->setAttribute(Qt::WA_DeleteOnClose);prompt->setTextFormat(Qt::PlainText);prompt->setDefaultButton(QMessageBox::No);
                QObject::connect(prompt,&QMessageBox::finished,f,[callback](int result){if(result==QMessageBox::Yes)callback();});
                prompt->open();
            };
            connect(f->load,&QToolButton::clicked,f,[this,f,warn,confirm]{
                auto target=f->target();if(!target)return;
                auto data=state->store.read(f->type,f->combo->currentData().toString());
                if(f->chain){
                    if(!PropertyPresets::validChain(data)){warn("The selected filter chain is missing or invalid. Choose a valid chain preset.");return;}
                    const auto old=captureFilters(target);
                    const auto oldBytes=encodeFilters(old);
                    const auto uuid=f->ownerUuid;
                    if(oldBytes.isEmpty()){warn("Cannot capture the current filter chain for undo. No replacement attempted.");return;}
                    confirm("Replace filter chain","Replace every filter on this source? The previous chain can be restored with Undo last preset load while this dialog remains open.",[f,warn,data,old,oldBytes,uuid]{
                        auto parent=f->target();
                        if(!f->chain||!parent||f->ownerUuid!=uuid||
                           captureFilters(parent)!=old||encodeFilters(old)!=oldBytes){warn("The source or filter chain changed during review. Reopen the preset and try again.");return;}
                        FilterChain next;
                        if(!prepareFilters(parent,data,next)){warn("Cannot prepare the filter chain. Check that its filter plugins are installed and compatible.");return;}
                        if(!replaceFilters(parent,old,next)){warn("Filter chain replacement could not be verified. Review the current filters before retrying.");return;}
                        f->chainBefore=old;f->beforeBytes=oldBytes;f->chainAfter=next;
                        f->afterBytes=encodeFilters(next);f->chainUndo=!f->afterBytes.isEmpty();
                        obs_frontend_save();f->buttons();
                    });
                    return;
                }
                auto previous=settingsOf(target);
                if(data.isEmpty()){warn("The selected preset is missing or the preset library cannot be read.");return;}
                if(!f->apply(data)){warn("Cannot apply this preset to the current target. Reopen Properties or Filters and check compatibility.");return;}
                f->undoUuid=f->uuid;f->previous=previous;f->lastApplied=settingsOf(target);f->buttons();
            });
            connect(f->undo,&QAction::triggered,f,[f,warn]{
                if(f->chain){
                    auto parent=f->target();
                    if(!parent||!f->chainUndo||captureFilters(parent)!=f->chainAfter||
                       encodeFilters(f->chainAfter)!=f->afterBytes||encodeFilters(f->chainBefore)!=f->beforeBytes||
                       !replaceFilters(parent,f->chainAfter,f->chainBefore)){warn("Cannot restore the previous chain. Its target or filters may have changed; review the current chain.");return;}
                    f->chainUndo=false;f->chainBefore.clear();f->chainAfter.clear();
                    obs_frontend_save();f->buttons();return;
                }
                if(f->uuid!=f->undoUuid||f->previous.isEmpty())return;
                auto target=f->target();
                if(!target||settingsOf(target)!=f->lastApplied){f->previous.clear();f->buttons();warn("The target or its settings changed since the preset was applied. Undo is no longer available.");return;}
                if(!f->apply(f->previous)){warn("Cannot restore the previous settings to this target.");return;}
                f->previous.clear();f->buttons();
            });
            connect(f->rename,&QAction::triggered,f,[this,f,askName,refreshAll,warn]{
                const auto type=f->type,old=f->combo->currentData().toString();
                askName("Rename preset",old,[this,f,type,old,refreshAll,warn](QString name){
                    if(f->type!=type){warn("The preset target type changed. Reopen the rename dialog.");return;}
                    if(name==old)return;
                    QString error;
                    if(!state->store.rename(type,old,name,&error)){warn(error);return;}
                    refreshAll(name);
                });
            });
            connect(f->update,&QAction::triggered,f,[this,f,confirm,refreshAll,warn]{
                const auto type=f->type,uuid=f->uuid,name=f->combo->currentData().toString();
                confirm("Update preset","Replace the saved settings for "+name+"?",[this,f,type,uuid,name,refreshAll,warn]{
                    auto target=f->target();if(!target||f->uuid!=uuid||f->type!=type){warn("The preset target changed. Select it again before saving.");return;}
                    QString error;
                    if(!state->store.save(type,name,f->snapshot(target),true,&error)){warn(error);return;}
                    refreshAll(name);
                });
            });
            connect(f->remove,&QAction::triggered,f,[this,f,confirm,refreshAll,warn]{
                const auto type=f->type,name=f->combo->currentData().toString();
                confirm("Delete preset","Delete "+name+"?",[this,f,type,name,refreshAll,warn]{
                    if(f->type!=type){warn("The preset target type changed. Reopen the operation.");return;}
                    QString error;
                    if(!state->store.remove(type,name,&error)){warn(error);return;}
                    refreshAll({});
                });
            });
            connect(f->chainMode,&QAction::triggered,f,[this,f](bool enabled){
                f->chain=enabled;f->type.clear();f->uuid.clear();scan();
            });
            // Pickers are heap-owned and asynchronous; no nested event loop
            // can outlive the adapter during emergency recovery.
            connect(f->importFile,&QAction::triggered,f,[this,f,askName,refreshAll,warn]{
                const auto type=f->type;
                auto *picker=new QFileDialog(f,"Import preset");picker->setAttribute(Qt::WA_DeleteOnClose);
                picker->setOption(QFileDialog::DontUseNativeDialog);picker->setFileMode(QFileDialog::ExistingFile);picker->setNameFilter("Aftermarket presets (*.json)");
                connect(picker,&QFileDialog::fileSelected,f,[this,f,type,askName,refreshAll,warn](const QString &path){
                    if(f->type!=type){warn("The preset target type changed. Reopen the operation.");return;}
                    QString name;QByteArray payload;
                    QString error;
                    if(!PropertyPresets::readPortable(type,path,name,payload,&error)){warn(error);return;}
                    if(!state->store.names(type).contains(name)){
                        if(!state->store.save(type,name,payload,false,&error)){warn(error);return;}
                        refreshAll(name);return;
                    }
                    askName("Import under a different name",name,[this,f,type,payload,refreshAll,warn](QString name){
                        if(f->type!=type){warn("The preset target type changed. Reopen the operation.");return;}
                        QString error;
                        if(!state->store.save(type,name,payload,false,&error)){warn(error);return;}
                        refreshAll(name);
                    });
                });
                picker->open();
            });
            connect(f->exportFile,&QAction::triggered,f,[this,f,warn]{
                const auto type=f->type,name=f->combo->currentData().toString();
                auto *picker=new QFileDialog(f,"Export preset (may contain credentials or local paths)");
                picker->setAttribute(Qt::WA_DeleteOnClose);picker->setOption(QFileDialog::DontUseNativeDialog);picker->setAcceptMode(QFileDialog::AcceptSave);
                picker->setFileMode(QFileDialog::AnyFile);picker->setNameFilter("Aftermarket presets (*.json)");
                picker->setDefaultSuffix("json");picker->selectFile("preset.json");
                picker->setOption(QFileDialog::DontConfirmOverwrite,true);
                connect(picker,&QFileDialog::fileSelected,f,[this,f,type,name,warn](const QString &path){
                    if(f->type!=type){warn("Preset target changed. Reopen the export dialog.");return;}
                    QString error;
                    if(!state->store.exportPreset(type,name,path,&error))warn(error);
                });
                picker->open();
            });

        }
        if(layout->indexOf(f)<0){
            QAbstractButton *defaults=box->button(QDialogButtonBox::RestoreDefaults);
            if(!defaults)for(auto *button:box->buttons())if(box->buttonRole(button)==QDialogButtonBox::ResetRole){defaults=button;break;}
            int index=defaults?layout->indexOf(defaults):-1;
            layout->insertWidget(index<0?0:index+1,f);
        }
        auto *view=visibleView(dialog);
        OBSSource target=titleTarget(dialog,filter);
        const auto ownerId=target?utf8(obs_source_get_uuid(target)):QString{};
        if(f->ownerUuid.isEmpty())f->ownerUuid=ownerId;
        if(ownerId!=f->ownerUuid)target={};
        if(filter&&!f->chain){
            auto *a=dialog->findChild<QListWidget*>("asyncFilters");
            auto *b=dialog->findChild<QListWidget*>("effectFilters");
            auto x=listTarget(a),y=listTarget(b);OBSSource selected;
            if(x&&y){if(f->lastList==a)selected=x;else if(f->lastList==b)selected=y;}
            else selected=x?x:y;
            if(!selected||!target||obs_filter_get_parent(selected)!=target)target={};else target=selected;
        }
        const auto uuid=target?utf8(obs_source_get_uuid(target)):QString{};
        if(f->view!=view||f->uuid!=uuid){
            f->view=view;f->uuid.clear();f->type.clear();
            if(f->chain&&target){f->uuid=uuid;f->type="chain";}
            else if(view&&supports(target)){f->uuid=uuid;f->type=typeOf(target);}
            f->refresh(state->store);
        }
        f->setVisible(!dialog->property("aftermarketNativeGraphActive").toBool()&&(!f->uuid.isEmpty()||(filter&&!ownerId.isEmpty()&&ownerId==f->ownerUuid)));
    }
}
}
