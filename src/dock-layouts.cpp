#include "dock-layouts.h"
#include "panels.h"
#include "dock-dimensions.h"
#include <QLayout>
#include <QDebug>
#include <QMainWindow>
#include <QDockWidget>
#include <QSaveFile>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QCryptographicHash>
#include <QSet>
#include <QUuid>
#include <QDialog>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QInputDialog>
#include <QMessageBox>
#include <QShowEvent>
#include <QTimer>
#include <QLabel>
#include <algorithm>
#include <utility>

namespace augment {
namespace {
constexpr auto previewId="aftermarket-preview-dock";
constexpr int maxLayouts=32;
constexpr int maxName=80;
constexpr int maxState=512*1024;
constexpr int maxFile=24*1024*1024;

QByteArray hash(const QByteArray &state) {
    return QCryptographicHash::hash(state,QCryptographicHash::Sha256).toHex();
}
QJsonObject extrasJson(const DockLayoutExtras &extras){
    QJsonObject locks;
    for(auto it=extras.locks.cbegin();it!=extras.locks.cend();++it)
        locks.insert(it.key(),QJsonArray{it->width(),it->height()});
    QJsonArray collapsed;for(const auto &id:extras.collapsed)collapsed.append(id);
    QJsonObject result{{"locks",locks},{"collapsed",collapsed}};
    if(extras.preview)result["preview"]=QJsonObject{{"docked",extras.preview->docked},{"mode",extras.preview->mode}};
    return result;
}
bool readExtras(const QJsonValue &value,const QStringList &docks,DockLayoutExtras &out){
    if(!value.isObject())return false;
    const auto obj=value.toObject();
    if(obj.size()!=(obj.contains("preview")?3:2)||!obj.value("locks").isObject()||!obj.value("collapsed").isArray())return false;
    if(obj.contains("preview")){
        const auto preview=obj.value("preview").toObject();
        if(preview.size()!=2||!preview.value("docked").isBool()||!preview.value("mode").isString())return false;
        const auto mode=preview.value("mode").toString();const bool docked=preview.value("docked").toBool();
        if(!QStringList{"auto","both","program","preview","pip"}.contains(mode)||(!docked&&mode!="auto")||docked!=docks.contains(previewId))return false;
        out.preview=DockLayoutPreview{docked,mode};
    }
    const auto locks=obj.value("locks").toObject();
    const auto collapsed=obj.value("collapsed").toArray();
    if(locks.size()>256||collapsed.size()>256)return false;
    for(auto it=locks.begin();it!=locks.end();++it){
        if(!docks.contains(it.key())||!it.value().isArray())return false;
        const auto size=it.value().toArray();
        if(size.size()!=2)return false;
        int axes[2];
        for(int i=0;i<2;++i){
            const auto n=size[i].toDouble(-1);
            if(!size[i].isDouble()||n<0||n>QWIDGETSIZE_MAX||n!=int(n))return false;
            axes[i]=int(n);
        }
        if(axes[0]==0&&axes[1]==0)return false;
        out.locks.insert(it.key(),QSize(axes[0],axes[1]));
    }
    for(const auto &v:collapsed){
        if(!v.isString()||!docks.contains(v.toString())||out.collapsed.contains(v.toString())||out.locks.contains(v.toString()))return false;
        out.collapsed.append(v.toString());
    }
    out.collapsed.sort();return true;
}
QByteArray snapshotHash(const DockLayoutSnapshot &s){
    if(!s.extras)return hash(s.state);
    return hash(s.state+QByteArray(1,'\0')+QJsonDocument(extrasJson(*s.extras)).toJson(QJsonDocument::Compact));
}
bool uniqueNames(const QList<DockLayoutSnapshot> &items) {
    QSet<QString> names,ids;
    for(const auto &s:items){
        const QString name=s.name.toCaseFolded();
        if(names.contains(name)||ids.contains(s.id))return false;
        names.insert(name);ids.insert(s.id);
    }
    return true;
}
} // namespace

DockLayouts::DockLayouts(QString configPath,QMainWindow *main)
    :path_(std::move(configPath)),main_(main){reload();}

void DockLayouts::setAdapters(Panels *panels,DockDimensions *dimensions){
    if(panels_==panels&&dimensions_==dimensions)return;
    panels_=panels;dimensions_=dimensions;undoState_.reset();
}
bool DockLayouts::validName(const QString &name){
    if(name!=name.trimmed()||name.isEmpty()||name.size()>maxName)return false;
    for(const QChar c:name)if(c.isNull()||c.isLowSurrogate()||c.isHighSurrogate()||c.category()==QChar::Other_Control)return false;
    return true;
}

QStringList DockLayouts::dockIds()const{
    if(!main_)return {};
    QStringList names;
    for(auto *dock:main_->findChildren<QDockWidget*>()){
        if(dock->objectName().isEmpty()||
           (main_->dockWidgetArea(dock)==Qt::NoDockWidgetArea && !dock->isFloating()))continue;
        names.append(dock->objectName());
    }
    names.sort();
    if(QSet<QString>(names.begin(),names.end()).size()!=names.size())return {};
    return names;
}

bool DockLayouts::write(const QList<DockLayoutSnapshot> &snapshots)const{
    if(snapshots.size()>maxLayouts||!uniqueNames(snapshots))return false;
    QJsonArray array;
    for(const auto &s:snapshots){
        if(!validName(s.name)||QUuid(s.id).isNull()||
           s.state.isEmpty()||s.state.size()>maxState||s.requiredDocks.isEmpty())return false;
        QJsonArray docks;
        for(const auto &id:s.requiredDocks)docks.append(id);
        QJsonObject row{{"id",s.id},{"name",s.name},
                        {"state",QString::fromLatin1(s.state.toBase64())},
                        {"sha256",QString::fromLatin1(snapshotHash(s))},{"docks",docks}};
        if(s.extras){
            const auto extra=extrasJson(*s.extras);DockLayoutExtras checked;
            if(!readExtras(extra,s.requiredDocks,checked)||!(checked==*s.extras))return false;
            row["extras"]=extra;
        }
        array.append(row);
    }
    const bool extended=std::any_of(snapshots.begin(),snapshots.end(),[](const auto &s){return s.extras.has_value();});
    const QByteArray bytes=QJsonDocument(QJsonObject{{"version",extended?2:1},{"layouts",array}})
        .toJson(QJsonDocument::Indented);
    if(bytes.size()>maxFile)return false;
    if(!QDir().mkpath(QFileInfo(path_).absolutePath()))return false;
    QSaveFile file(path_);
    if(!file.open(QIODevice::WriteOnly))return false;
    if(file.write(bytes)!=bytes.size()){file.cancelWriting();return false;}
    return file.commit();
}

bool DockLayouts::reload(){
    QFile file(path_);
    if(!file.exists()){presets_.clear();return true;}
    if(!file.open(QIODevice::ReadOnly)||file.size()>maxFile)return false;
    QJsonParseError error;
    const auto doc=QJsonDocument::fromJson(file.readAll(),&error);
    if(error.error!=QJsonParseError::NoError||!doc.isObject())return false;
    const auto root=doc.object();
    const int version=root.value("version").toInt();
    if((version!=1&&version!=2)||!root.value("layouts").isArray())return false;
    const auto array=root.value("layouts").toArray();
    if(array.size()>maxLayouts)return false;
    QList<DockLayoutSnapshot> parsed;
    for(const auto &entry:array){
        if(!entry.isObject())return false;
        const auto row=entry.toObject();
        for(const auto &key:{"id","name","state","sha256"})
            if(!row.value(key).isString())return false;
        if(!row.value("docks").isArray())return false;
        DockLayoutSnapshot snapshot;
        snapshot.id=row.value("id").toString();
        snapshot.name=row.value("name").toString();
        const QString encoded=row.value("state").toString();
        if(encoded.size()>maxState*2)return false;
        snapshot.state=QByteArray::fromBase64(encoded.toLatin1());
        if(snapshot.state.isEmpty()||snapshot.state.size()>maxState||
           snapshot.state.toBase64()!=encoded.toLatin1()||
           !validName(snapshot.name)||QUuid(snapshot.id).isNull())return false;
        QSet<QString> dockSet;
        for(const auto &v:row.value("docks").toArray()){
            if(!v.isString()||v.toString().isEmpty()||v.toString().size()>256||
               dockSet.contains(v.toString()))return false;
            dockSet.insert(v.toString());
            snapshot.requiredDocks.append(v.toString());
        }
        if(dockSet.isEmpty())return false;
        if(row.contains("extras")){
            DockLayoutExtras extra;
            if(version!=2||!readExtras(row.value("extras"),snapshot.requiredDocks,extra))return false;
            snapshot.extras=extra;
        }
        if(snapshotHash(snapshot)!=row.value("sha256").toString().toLatin1())return false;
        parsed.append(snapshot);
    }
    if(!uniqueNames(parsed))return false;
    presets_=parsed;
    return true;
}

std::optional<DockLayoutSnapshot> DockLayouts::liveSnapshot()const{
    if(!main_)return std::nullopt;
    DockLayoutSnapshot s;s.requiredDocks=dockIds();s.state=main_->saveState();
    if(s.requiredDocks.isEmpty()||s.state.isEmpty()||s.state.size()>maxState)return std::nullopt;
    if(panels_&&dimensions_){
        DockLayoutExtras extra;
        const auto locks=dimensions_->layoutLocks();if(!locks)return std::nullopt;
        extra.locks=*locks;
        const auto mode=panels_->studioViewMode(main_);
        extra.preview=DockLayoutPreview{panels_->previewDocked(main_),
            mode==Panels::StudioViewMode::Both?"both":mode==Panels::StudioViewMode::Program?"program":mode==Panels::StudioViewMode::Preview?"preview":mode==Panels::StudioViewMode::PictureInPicture?"pip":"auto"};
        for(auto *dock:main_->findChildren<QDockWidget*>())
            if(panels_->collapsed(dock)&&s.requiredDocks.contains(dock->objectName()))extra.collapsed.append(dock->objectName());
        extra.collapsed.sort();
        DockLayoutExtras checked;
        if(!readExtras(extrasJson(extra),s.requiredDocks,checked))return std::nullopt;
        s.extras=extra;
    }
    return s;
}
QString DockLayouts::capture(const QString &name){
    const QString trimmed=name.trimmed();
    if(!validName(trimmed)||!main_||presets_.size()>=maxLayouts)return {};
    for(const auto &item:presets_)if(item.name.compare(trimmed,Qt::CaseInsensitive)==0)return {};
    auto snapshot=liveSnapshot();if(!snapshot)return {};
    snapshot->id=QUuid::createUuid().toString(QUuid::WithoutBraces);snapshot->name=trimmed;
    auto next=presets_;next.append(*snapshot);
    if(!write(next))return {};
    presets_=next;return snapshot->id;
}

bool DockLayouts::replace(const QString &id){
    auto live=liveSnapshot();if(!live)return false;
    auto next=presets_;
    for(auto &snapshot:next)if(snapshot.id==id){
        live->id=snapshot.id;live->name=snapshot.name;snapshot=*live;
        if(!write(next))return false;
        presets_=next;return true;
    }
    return false;
}

bool DockLayouts::rename(const QString &id,const QString &name){
    const QString trimmed=name.trimmed();
    if(!validName(trimmed))return false;
    auto next=presets_;
    for(const auto &snapshot:next)
        if(snapshot.id!=id&&snapshot.name.compare(trimmed,Qt::CaseInsensitive)==0)return false;
    for(auto &snapshot:next)if(snapshot.id==id){
        snapshot.name=trimmed;
        if(!write(next))return false;
        presets_=next;return true;
    }
    return false;
}

bool DockLayouts::remove(const QString &id){
    auto next=presets_;
    for(int i=0;i<next.size();++i)if(next[i].id==id){
        next.removeAt(i);
        if(!write(next))return false;
        presets_=next;return true;
    }
    return false;
}

bool DockLayouts::canApply(const DockLayoutSnapshot &snapshot)const{
    if(!main_)return false;
    if(snapshot.extras&&(!panels_||!dimensions_))return false;
    const auto available=dockIds();
    if(available.isEmpty())return false;
    const auto preview=snapshot.extras?snapshot.extras->preview:std::optional<DockLayoutPreview>{};
    // Only our own managed preview can be created or removed on demand.
    if(preview&&main_->findChild<QDockWidget*>(previewId)&&!panels_->previewDocked(main_))return false;
    for(const auto &needed:snapshot.requiredDocks)
        if(!available.contains(needed)&&!(preview&&preview->docked&&needed==previewId))return false;
    return true;
}
bool DockLayouts::apply(const DockLayoutSnapshot &snapshot){
    if(!canApply(snapshot))return false;
    if(!snapshot.extras)return main_->restoreState(snapshot.state);
    panels_->restoreAll();
    if(!dimensions_->replaceLayoutLocks({},false))return false;
    if(const auto &preview=snapshot.extras->preview){
        if(panels_->previewDocked(main_)!=preview->docked&&!panels_->setPreviewDocked(main_,preview->docked))return false;
        if(preview->docked){
            const auto mode=preview->mode=="both"?Panels::StudioViewMode::Both:
                preview->mode=="program"?Panels::StudioViewMode::Program:
                preview->mode=="preview"?Panels::StudioViewMode::Preview:preview->mode=="pip"?Panels::StudioViewMode::PictureInPicture:Panels::StudioViewMode::Auto;
            if(!panels_->setStudioViewMode(main_,mode))return false;
        }
    }
    const auto available=dockIds();
    for(const auto &needed:snapshot.requiredDocks)if(!available.contains(needed))return false;
    if(!panels_->restoreDockState(main_,snapshot.state))return false;
    if(main_->layout())main_->layout()->activate();
    if(!dimensions_->replaceLayoutLocks(snapshot.extras->locks,true))return false;
    for(const auto &id:snapshot.extras->collapsed){
        auto *dock=main_->findChild<QDockWidget*>(id);
        if(!dock||!panels_->toggle(dock,false))return false;
    }
    return true;
}
bool DockLayouts::restore(const QString &id){
    if(!main_)return false;
    for(const auto &snapshot:presets_)if(snapshot.id==id){
        if(!canApply(snapshot))return false;
        auto previous=liveSnapshot();if(!previous)return false;
        if(!apply(snapshot)){
            if(!apply(*previous))qWarning("Aftermarket: dock layout rollback failed");
            return false;
        }
        undoState_=*previous;return true;
    }
    return false;
}
bool DockLayouts::undo(){
    if(!main_||!undoState_)return false;
    auto previous=liveSnapshot();if(!previous)return false;
    if(!apply(*undoState_)){
        if(!apply(*previous))qWarning("Aftermarket: dock layout undo rollback failed");
        return false;
    }
    undoState_.reset();return true;
}

QWidget *DockLayouts::createPage(QWidget *owner,std::function<void(QWidget*)> checkpoints,std::function<void()> openCollectionManager,std::function<void()> changed){
    if(!main_)return nullptr;
    class Page final:public QWidget {
    public:
        using QWidget::QWidget;
        std::function<void()> refresh;
    protected:
        void showEvent(QShowEvent *event)override{
            QWidget::showEvent(event);
            if(refresh)refresh();
        }
    };
    auto *page=new Page(owner);
    page->setObjectName("aftermarket-dock-layouts-page");
    auto *root=new QVBoxLayout(page);
    root->setContentsMargins(6,6,6,6);root->setSpacing(5);
    auto *help=new QLabel("Save and switch native OBS dock arrangements. "
        "These snapshots do not change scenes, audio, or recording settings.",page);
    help->setWordWrap(true);root->addWidget(help);
    auto *list=new QListWidget(page);
    list->setObjectName("aftermarket-layout-list");
    auto *saved=new QGroupBox("Saved layouts",page);
    auto *savedLayout=new QVBoxLayout(saved);savedLayout->setContentsMargins(6,4,6,4);
    savedLayout->addWidget(list,1);root->addWidget(saved,1);
    auto refresh=[this,list]{
        const QString selected=list->currentItem()?
            list->currentItem()->data(Qt::UserRole).toString():QString{};
        list->clear();
        for(const auto &s:presets_){
            auto *item=new QListWidgetItem(s.name,list);
            item->setData(Qt::UserRole,s.id);
            if(s.id==selected)list->setCurrentItem(item);
        }
        if(!list->currentItem()&&list->count())list->setCurrentRow(0);
    };
    auto selected=[list]{
        return list->currentItem()?list->currentItem()->data(Qt::UserRole).toString():QString{};
    };
    auto row1=new QHBoxLayout;
    auto *save=new QPushButton("Save current…",page);
    auto *load=new QPushButton("Switch to layout",page);
    auto *undoBtn=new QPushButton("Undo switch",page);
    row1->addWidget(save);row1->addWidget(load);row1->addWidget(undoBtn);
    savedLayout->addLayout(row1);
    auto row2=new QHBoxLayout;
    auto *renameBtn=new QPushButton("Rename…",page);
    auto *replaceBtn=new QPushButton("Update from current",page);
    auto *deleteBtn=new QPushButton("Delete",page);
    row2->addWidget(renameBtn);row2->addWidget(replaceBtn);row2->addWidget(deleteBtn);
    auto *actions=new QGroupBox("Manage layouts",page);
    actions->setObjectName("aftermarket-layout-actions");
    auto *actionsLayout=new QVBoxLayout(actions);actionsLayout->setContentsMargins(6,4,6,4);actionsLayout->setSpacing(3);
    actionsLayout->addLayout(row2);root->addWidget(actions);
    QVBoxLayout *recovery=nullptr;
    if(checkpoints||openCollectionManager){
        auto *group=new QGroupBox("Recovery",page);
        recovery=new QVBoxLayout(group);recovery->setContentsMargins(6,4,6,4);recovery->setSpacing(3);
        root->addWidget(group);
    }
    if(checkpoints){
        auto *checkpointBtn=new QPushButton("Workspace checkpoints…",page);
        checkpointBtn->setObjectName("aftermarket-workspace-checkpoints");
        recovery->addWidget(checkpointBtn);
        QObject::connect(checkpointBtn,&QPushButton::clicked,page,[checkpoints,page]{checkpoints(page);});
    }
    if(openCollectionManager){
        auto *managerBtn=new QPushButton("Open Scene Collection Manager…",page);
        managerBtn->setObjectName("aftermarket-open-collection-manager");
        recovery->addWidget(managerBtn);
        QObject::connect(managerBtn,&QPushButton::clicked,page,[openCollectionManager,page]{
            QTimer::singleShot(0,page,openCollectionManager);
        });
    }
    QObject::connect(save,&QPushButton::clicked,page,[=]{
        bool ok=false;
        const QString name=QInputDialog::getText(page,"Save dock layout","Layout name:",
            QLineEdit::Normal,QString{},&ok);
        if(!ok)return;
        if(capture(name).isEmpty())
            QMessageBox::warning(page,"Layout not saved",
                "Choose a unique name and ensure OBS docks are available.");
        else if(changed)changed();
        refresh();
    });
    QObject::connect(load,&QPushButton::clicked,page,[=]{
        if(selected().isEmpty())return;
        if(!restore(selected()))
            QMessageBox::warning(page,"Cannot switch layout",
                "The saved dock layout is unavailable or needs docks that are not loaded. "
                "Check the current layout; a failed restore attempts rollback.");
        undoBtn->setEnabled(canUndo());
    });
    QObject::connect(undoBtn,&QPushButton::clicked,page,[=]{
        if(!undo())
            QMessageBox::warning(page,"Undo unavailable",
                "The previous dock arrangement could not be restored.");
        undoBtn->setEnabled(canUndo());
    });
    QObject::connect(renameBtn,&QPushButton::clicked,page,[=]{
        const QString id=selected();
        if(id.isEmpty())return;
        const auto it=std::find_if(presets_.begin(),presets_.end(),
            [&id](const auto &s){return s.id==id;});
        if(it==presets_.end())return;
        bool ok=false;
        const auto name=QInputDialog::getText(page,"Rename layout","Layout name:",
            QLineEdit::Normal,it->name,&ok);
        if(ok){
            if(!rename(id,name))QMessageBox::warning(page,"Rename failed",
                "The layout name must be unique.");
            else if(changed)changed();
        }
        refresh();
    });
    QObject::connect(replaceBtn,&QPushButton::clicked,page,[=]{
        const QString id=selected();
        if(id.isEmpty())return;
        if(QMessageBox::question(page,"Update dock layout",
            "Replace this saved arrangement with the current OBS dock layout?")!=QMessageBox::Yes)return;
        if(!replace(id))QMessageBox::warning(page,"Update failed","Could not save the current dock layout.");
        refresh();
    });
    QObject::connect(deleteBtn,&QPushButton::clicked,page,[=]{
        const QString id=selected();
        if(id.isEmpty())return;
        if(QMessageBox::question(page,"Delete dock layout",
            "Delete this saved dock arrangement?")!=QMessageBox::Yes)return;
        if(!remove(id))QMessageBox::warning(page,"Delete failed","Could not delete the layout.");
        else if(changed)changed();
        refresh();
    });
    QObject::connect(list,&QListWidget::itemDoubleClicked,page,[=](QListWidgetItem *item){
        if(item&&!restore(item->data(Qt::UserRole).toString()))
            QMessageBox::warning(page,"Cannot switch layout","The saved layout could not be applied. Check available docks and current constraints.");
        undoBtn->setEnabled(canUndo());
    });
    auto selectionState=[=]{
        const bool hasSelection=list->currentItem()!=nullptr;
        for(auto *button:{load,renameBtn,replaceBtn,deleteBtn})button->setEnabled(hasSelection);
    };
    QObject::connect(list,&QListWidget::currentRowChanged,page,selectionState);
    page->refresh=[this,refresh,undoBtn,selectionState]{refresh();undoBtn->setEnabled(canUndo());selectionState();};
    page->refresh();
    return page;
}
} // namespace augment
