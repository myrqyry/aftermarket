#include "tooltip-width.h"
#include "obs-settings-page.h"
#include "mixer-source-selection.h"
#include "augment.h"
#include "dock-title-icons.h"
#include "gradient.h"
#include "surface-texture-editor.h"
#include "palette-preview.h"
#include "settings-glyphs.h"
#include <QGroupBox>
#include <QColorDialog>
#include <QPainter>
#include <QTabBar>
#include <QApplication>
#include <QDialog>
#include <QListWidget>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>
#include <QStyle>
#include <typeinfo>
#include <QStackedWidget>
#include <QDialogButtonBox>
#include <QAbstractButton>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QTabWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QSlider>
#include <QPushButton>
#include <QTimer>
#include <QEvent>
#include <QSettings>
#include <QSignalBlocker>
#include <QMenu>
#include <QFont>
#include <QJsonArray>
#include <QIcon>
#include <QPointer>
#include <QVector>
#include <QStringList>
#include <algorithm>

namespace augment {
namespace {
// Keep the native style's layout, row backgrounds and labels. Only replace
// the decoration in the paint option; never modify another plugin's item.
// A staged picker: its OK changes only the Settings draft, never the controller.
bool selectMixerNames(const QStringList &initial,QStringList &selected){
    QDialog dialog;dialog.setWindowTitle("Select mixer sources");dialog.resize(480,410);
    auto *layout=new QVBoxLayout(&dialog);
    auto *all=new QCheckBox("All current and future mixer sources",&dialog);all->setObjectName("augment-knob-all");
    all->setChecked(initial.isEmpty());layout->addWidget(all);
    auto *filter=new QLineEdit(&dialog);filter->setObjectName("augment-knob-source-filter");
    filter->setPlaceholderText("Filter mixer sources…");filter->setClearButtonEnabled(true);layout->addWidget(filter);
    auto *list=new QListWidget(&dialog);list->setObjectName("augment-knob-source-list");layout->addWidget(list,1);
    auto *row=new QHBoxLayout;
    auto *name=new QLineEdit(&dialog);name->setObjectName("augment-knob-add-name");name->setPlaceholderText("Exact source name (including offline sources)");
    auto *add=new QPushButton("Add source",&dialog);add->setObjectName("augment-knob-add");
    auto *refresh=new QPushButton("Refresh sources",&dialog);
    row->addWidget(name,1);row->addWidget(add);row->addWidget(refresh);layout->addLayout(row);
    auto *hint=new QLabel(&dialog);hint->setWordWrap(true);layout->addWidget(hint);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
    auto *ok=buttons->button(QDialogButtonBox::Ok);
    auto update=[&]{
        const auto count=checkedMixerNames(list).size();
        const bool specific=!all->isChecked();
        for(auto *w:{static_cast<QWidget*>(filter),static_cast<QWidget*>(list),static_cast<QWidget*>(name),static_cast<QWidget*>(add)})w->setEnabled(specific);
        ok->setEnabled(!specific||(count>0&&count<=256));
        hint->setText(!specific?"All current and future sources.":count==0?"Check at least one source or choose All sources.":count>256?"Select at most 256 sources.":QString("%1 selected. Apply or OK in OBS Settings to save.").arg(count));
    };
    auto populate=[&](const QStringList &chosen){populateMixerNames(list,mixerSources(nullptr),chosen,filter->text());update();};
    QObject::connect(all,&QCheckBox::toggled,&dialog,update);
    QObject::connect(list,&QListWidget::itemChanged,&dialog,update);
    QObject::connect(list,&QListWidget::itemDoubleClicked,&dialog,[](QListWidgetItem *item){if(item)item->setCheckState(item->checkState()==Qt::Checked?Qt::Unchecked:Qt::Checked);});
    QObject::connect(filter,&QLineEdit::textChanged,&dialog,[&]{filterMixerNames(list,filter->text());});
    QObject::connect(refresh,&QPushButton::clicked,&dialog,[&]{populate(checkedMixerNames(list));});
    auto addName=[&]{
        const auto value=name->text();if(value.trimmed().isEmpty())return;
        auto names=checkedMixerNames(list);if(!names.contains(value))names.append(value);
        populate(names);name->clear();
    };
    QObject::connect(add,&QPushButton::clicked,&dialog,addName);
    QObject::connect(name,&QLineEdit::returnPressed,&dialog,addName);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{if(ok->isEnabled())dialog.accept();});
    QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    populate(initial);
    if(dialog.exec()!=QDialog::Accepted)return false;
    selected=all->isChecked()?QStringList{}:checkedMixerNames(list);
    return true;
}
class NavigationInkDelegate final : public QStyledItemDelegate {
public:
    explicit NavigationInkDelegate(QListWidget *nav):QStyledItemDelegate(nav){nav->installEventFilter(this);}
    bool eventFilter(QObject *object,QEvent *event)override{
        switch(event->type()){
        case QEvent::StyleChange:case QEvent::PaletteChange:case QEvent::ApplicationPaletteChange:
        case QEvent::FontChange:case QEvent::ScreenChangeInternal:
            hoverInks_.clear();break;
        default:break;
        }
        return object==parent()?false:QStyledItemDelegate::eventFilter(object,event);
    }
    void paint(QPainter *painter,const QStyleOptionViewItem &option,
               const QModelIndex &index)const override {
        QStyleOptionViewItem opt(option);initStyleOption(&opt,index);
        if(!opt.icon.isNull()){
            const auto group=!(opt.state&QStyle::State_Enabled)?QPalette::Disabled:
                (opt.state&QStyle::State_Active)?QPalette::Active:QPalette::Inactive;
            const auto role=(opt.state&QStyle::State_Selected)?QPalette::HighlightedText:QPalette::Text;
            QColor ink=opt.palette.color(group,role);
            if(opt.state&QStyle::State_MouseOver)ink=hoverInk(opt,ink);
            const auto mode=!(opt.state&QStyle::State_Enabled)?QIcon::Disabled:
                (opt.state&QStyle::State_Selected)?QIcon::Selected:QIcon::Normal;
            const qreal dpr=painter->device()->devicePixelRatioF();
            const QSize size=opt.decorationSize;
            const QString key=QStringLiteral("%1:%2:%3:%4:%5:%6").arg(opt.icon.cacheKey())
                .arg(size.width()).arg(size.height()).arg(dpr,0,'f',3).arg(ink.rgba()).arg(int(mode));
            auto found=cache_.constFind(key);
            if(found==cache_.cend()){
                QPixmap pix=opt.icon.pixmap(size,dpr,mode);
                if(!pix.isNull()){
                    QPainter tint(&pix);tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
                    tint.fillRect(QRectF(QPointF(0,0),pix.deviceIndependentSize()),ink);tint.end();
                    QIcon glyph;
                    for(auto m:{QIcon::Normal,QIcon::Active,QIcon::Selected,QIcon::Disabled})glyph.addPixmap(pix,m);
                    if(cache_.size()>=256)cache_.clear();
                    cache_.insert(key,glyph);
                    found=cache_.constFind(key);
                }
            }
            if(found!=cache_.cend())opt.icon=found.value();
        }
        const QStyle *style=opt.widget?opt.widget->style():QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem,&opt,painter,opt.widget);
    }
private:
    // QSS item:hover can override the option's palette during painting.
    // Compare the native label against the same empty row, and cache the
    // resulting ink by style state. No model edits or per-frame sampling.
    QColor hoverInk(QStyleOptionViewItem opt,const QColor &fallback)const{
        const auto key=QStringLiteral("%1:%2:%3:%4").arg(opt.palette.cacheKey())
            .arg(int(opt.state)).arg(opt.font.toString()).arg(opt.rect.height());
        const auto existing=hoverInks_.constFind(key);
        if(existing!=hoverInks_.cend())return existing.value();
        opt.rect=QRect(0,0,240,qBound(20,opt.rect.height(),80));
        opt.icon=QIcon();opt.features.setFlag(QStyleOptionViewItem::HasDecoration,false);
        opt.text=QStringLiteral("MMMM");opt.features.setFlag(QStyleOptionViewItem::HasDisplay,true);
        opt.showDecorationSelected=true;
        QImage sample(opt.rect.size(),QImage::Format_ARGB32_Premultiplied),blank(sample.size(),sample.format());
        const auto *style=opt.widget?opt.widget->style():QApplication::style();
        for(auto *im:{&sample,&blank}){
            im->fill(Qt::transparent);
            if(im==&blank)opt.text.clear();
            QPainter p(im);p.setFont(opt.font);
            style->drawControl(QStyle::CE_ItemViewItem,&opt,&p,opt.widget);
        }
        QColor ink=fallback;int strongest=0;
        for(int y=0;y<sample.height();++y)for(int x=0;x<sample.width();++x){
            const auto a=sample.pixelColor(x,y),b=blank.pixelColor(x,y);
            if(!a.alpha()||a==b)continue;
            const int r=a.red()-b.red(),g=a.green()-b.green(),bl=a.blue()-b.blue();
            const int strength=b.alpha()==0?a.alpha()*a.alpha():r*r+g*g+bl*bl;
            if(strength>strongest){strongest=strength;ink=a;ink.setAlpha(255);}
        }
        if(hoverInks_.size()>=64)hoverInks_.clear();
        hoverInks_.insert(key,ink);
        return ink;
    }
    mutable QHash<QString,QColor> hoverInks_;
    mutable QHash<QString,QIcon> cache_;
};
}
struct ObsSettingsPage::Entry {
    QPointer<QDialog> dialog;
    QPointer<QListWidget> navigation;
    QPointer<QAbstractItemDelegate> originalDelegate,inkDelegate;
    QPointer<QStackedWidget> pages;
    QPointer<QWidget> page;
    QPointer<QLabel> message;
    QPointer<QComboBox> ellipsis,propertyColumns,gradientPattern,tooltipWidth,healthPlacement;
    int columnsBaseline=0,tooltipBaseline=360,healthPlacementBaseline=0,diskWarningBaseline=5;
    QPointer<QSpinBox> diskWarning,propertyColumnWidth;
    int columnWidthBaseline=240;
    QPointer<QPushButton> applyButton;
    QHash<QString,QPointer<QCheckBox>> flags;
    QHash<QString,bool> baseline;
    QPointer<QLineEdit> gradientColors,knobSources;
    QStringList selectedKnobSources;
    QPointer<QPushButton> selectKnobSources;
    QPointer<QSpinBox> gradientPeriod,gradientScale,titlebarStrength,accentStrength,ditherStrength,ditherPixelSize,ditherColorStep;
    QPointer<QComboBox> ditherPattern;
    QPointer<QSlider> stripeStrength;
    QPointer<SurfaceTextureEditor> textures;
    QJsonObject gradientBaseline,listRowsBaseline;
    QString existingMode;
    bool editPending=false;
};
ObsSettingsPage::ObsSettingsPage(Controller &controller,DockTitleIcons &titles,
                                  Services services,QObject *parent)
    :QObject(parent),controller_(&controller),titles_(&titles),services_(std::move(services)){
    if(qApp)qApp->installEventFilter(this);
    scheduleScan();
}
ObsSettingsPage::~ObsSettingsPage(){
    if(qApp)qApp->removeEventFilter(this);
    detach();
}
bool ObsSettingsPage::eventFilter(QObject *object,QEvent *event){
    if(!object||!event)return false;
    if(event->type()==QEvent::Show||event->type()==QEvent::Polish){
        if(object->objectName()=="OBSBasicSettings")
            scheduleScan();
    }
    return false;
}
void ObsSettingsPage::scheduleScan(){
    if(scheduled_||!qApp)return;
    scheduled_=true;
    QTimer::singleShot(0,this,[this]{
        scheduled_=false;
        scan();
    });
}
void ObsSettingsPage::scan(){
    if(!qApp||!controller_||!titles_)return;
    for(auto *widget:QApplication::allWidgets()){
        auto *dialog=qobject_cast<QDialog*>(widget);
        if(!dialog||dialog->objectName()!="OBSBasicSettings"||
           entries_.contains(dialog))continue;
        attach(dialog);
    }
}
bool ObsSettingsPage::selectCategory(const std::shared_ptr<Entry> &entry,const QString &category){
    if(!entry||!entry->page||!entry->navigation||!entry->pages)return false;
    auto *tabs=entry->page->findChild<QTabWidget*>("aftermarket-settings-tabs");
    if(!tabs)return false;
    const int row=entry->pages->indexOf(entry->page);
    if(row<0||row>=entry->navigation->count()||
       entry->navigation->item(row)->data(Qt::UserRole)!=QStringLiteral("aftermarket"))return false;
    for(int i=0;i<tabs->count();++i)if(tabs->tabText(i)==category){
        entry->navigation->setCurrentRow(row);
        entry->pages->setCurrentIndex(row);
        tabs->setCurrentIndex(i);
        return true;
    }
    return false;
}
bool ObsSettingsPage::openCategory(const QString &category,const std::function<void()> &openNative){
    const QStringList categories{"Appearance","Menus","Mixer","Gradients","Panels","Action strip"};
    if(!categories.contains(category)||!pendingCategory_.isEmpty())return false;
    scan();
    for(const auto &entry:entries_)if(entry->dialog&&entry->dialog->isVisible()&&selectCategory(entry,category)){
        entry->dialog->raise();entry->dialog->activateWindow();return true;
    }
    if(!openNative)return false;
    pendingCategory_=category;
    // The native action may enter a modal event loop; attach() consumes the
    // request when the dialog is created, before that loop returns.
    QPointer<ObsSettingsPage> safe(this);
    openNative();
    if(!safe)return false;
    scan();
    const bool selected=pendingCategory_.isEmpty();
    pendingCategory_.clear(); // never redirect a later unrelated opening
    return selected;
}
void ObsSettingsPage::attach(QDialog *dialog){
    if(!dialog||!controller_||!titles_)return;
    auto *nav=dialog->findChild<QListWidget*>("listWidget");
    auto *stack=dialog->findChild<QStackedWidget*>("settingsPages");
    auto *buttons=dialog->findChild<QDialogButtonBox*>("buttonBox");
    // OBS 32.x owns this pair. Abort if another theme/plugin replaced it
    // or its native index alignment is already inconsistent.
    if(!nav||!stack||!buttons||nav->count()<8||nav->count()!=stack->count())
        return;
    if(nav->findItems("Aftermarket",Qt::MatchExactly).size())return;
    auto entry=std::make_shared<Entry>();
    entry->dialog=dialog;
    entry->navigation=nav;
    // A custom delegate may own specialized semantics. Do not replace it.
    if(auto *original=nav->itemDelegate();original&&typeid(*original)==typeid(QStyledItemDelegate)){
        entry->originalDelegate=original;
        entry->inkDelegate=new NavigationInkDelegate(nav);
        nav->setItemDelegate(entry->inkDelegate);
    }
    entry->pages=stack;
    entry->page=new QWidget(stack);
    entry->page->setObjectName("aftermarket-native-settings");
    auto *page=entry->page.data();
    auto *root=new QVBoxLayout(page);
    root->setContentsMargins(9,0,0,0);
    root->setSpacing(-1);
    auto *tabs=new QTabWidget(page);
    tabs->setObjectName("aftermarket-settings-tabs");
    tabs->setUsesScrollButtons(true);
    tabs->setIconSize(QSize(16,16));
    tabs->tabBar()->setExpanding(false);
    root->addWidget(tabs,1);
    auto makeTab=[tabs](const QString &name){
        auto *scroller=new QScrollArea(tabs);
        scroller->setFrameShape(QFrame::NoFrame);
        scroller->setWidgetResizable(true);
        auto *contents=new QWidget(scroller);
        auto *layout=new QVBoxLayout(contents);
        layout->setContentsMargins(6,6,6,6);
        layout->setSpacing(-1);
        scroller->setWidget(contents);
        tabs->addTab(scroller,settings_glyphs::icon(tabs,name),name);
        return qMakePair(contents,layout);
    };
    auto section=[](const auto &tab,const QString &title){
        auto *group=new QGroupBox(title,tab.first);
        group->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Maximum);
        auto *layout=new QVBoxLayout(group);
        layout->setSpacing(-1);
        tab.second->addWidget(group);
        return qMakePair(static_cast<QWidget*>(group),layout);
    };
    auto formLayout=[]{
        auto *form=new QFormLayout;
        form->setContentsMargins(0,0,0,0);
        form->setHorizontalSpacing(-1);form->setVerticalSpacing(-1);
        form->setLabelAlignment(Qt::AlignRight|Qt::AlignVCenter);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);
        return form;
    };
    auto describe=[](const auto &group,const QString &text){
        auto *label=new QLabel(text,group.first);label->setWordWrap(true);
        group.second->addWidget(label);
        return label;
    };
    auto checkbox=[entry](const QString &id,const QString &text,QVBoxLayout *layout,QWidget *parent,bool value){
        auto *check=new QCheckBox(text,parent);
        check->setObjectName("aftermarket-setting-"+id);
        check->setChecked(value);
        layout->addWidget(check);
        entry->flags.insert(id,check);
        entry->baseline.insert(id,value);
        return check;
    };
    auto appearance=makeTab("Appearance");
    auto textGroup=section(appearance,"Text and preview");
    auto *form=formLayout();
    entry->ellipsis=new QComboBox(appearance.first);
    entry->ellipsis->setObjectName("augment-global-ellipsis");
    entry->ellipsis->setAccessibleName("Ellipsis placement throughout OBS");
    entry->ellipsis->addItem("At end",QStringLiteral("end"));
    entry->ellipsis->addItem("In middle",QStringLiteral("middle"));
    entry->existingMode=titles_->ellipsisMode()==Qt::ElideMiddle?"middle":"end";
    entry->ellipsis->setCurrentIndex(entry->existingMode=="middle"?1:0);
    form->addRow("Long text",entry->ellipsis);
    textGroup.second->addLayout(form);
    checkbox("transform","Theme-colored transform frame and handles",
             textGroup.second,textGroup.first,controller_->modernTransformFrame());
    auto listGroup=section(appearance,"Scene and source lists");
    const auto stripes=controller_->listRowSettings();
    entry->listRowsBaseline=stripes;
    checkbox("scene-stripes","Alternate Scenes rows",
             listGroup.second,listGroup.first,stripes.value("scenes").toBool());
    checkbox("source-stripes","Alternate Sources rows",
             listGroup.second,listGroup.first,stripes.value("sources").toBool());
    auto *stripeRow=new QHBoxLayout;
    stripeRow->addWidget(new QLabel("Strength",listGroup.first));
    entry->stripeStrength=new QSlider(Qt::Horizontal,listGroup.first);
    entry->stripeStrength->setObjectName("aftermarket-setting-stripe-strength");
    entry->stripeStrength->setAccessibleName("Alternating row background strength");
    entry->stripeStrength->setToolTip("0% = no alternating contrast, 100% = original colors, 200% = twice the contrast.");
    entry->stripeStrength->setRange(0,200);
    entry->stripeStrength->setSingleStep(5);
    entry->stripeStrength->setPageStep(10);
    entry->stripeStrength->setValue(stripes.value("strength").toInt(100));
    stripeRow->addWidget(entry->stripeStrength,1);
    auto *stripeValue=new QLabel(QString::number(entry->stripeStrength->value())+"%",listGroup.first);
    stripeValue->setMinimumWidth(stripeValue->fontMetrics().horizontalAdvance("200%")+6);
    stripeRow->addWidget(stripeValue);
    QObject::connect(entry->stripeStrength,&QSlider::valueChanged,page,
                     [stripeValue](int amount){stripeValue->setText(QString::number(amount)+"%");});
    listGroup.second->addLayout(stripeRow);
    if(services_.healthStatsEnabled&&services_.setHealthStats){
        auto healthGroup=section(appearance,"Performance alerts");
        checkbox("health-stats","Show stats only when performance needs attention",healthGroup.second,healthGroup.first,services_.healthStatsEnabled());
        if(services_.healthPlacement&&services_.setHealthPlacement){
            auto*form=formLayout();
            entry->healthPlacement=new QComboBox(healthGroup.first);
            entry->healthPlacement->setObjectName("aftermarket-setting-health-placement");
            entry->healthPlacement->addItem("Status bar (bottom)",0);
            entry->healthPlacement->addItem("File / menu bar (top)",1);
            entry->healthPlacement->addItem("Both",2);
            entry->healthPlacement->addItem("Command field",3);
            entry->healthPlacementBaseline=services_.healthPlacement();
            entry->healthPlacement->setCurrentIndex(entry->healthPlacement->findData(entry->healthPlacementBaseline));
            form->addRow("Alert placement",entry->healthPlacement);healthGroup.second->addLayout(form);
            entry->healthPlacement->setToolTip("Command field shows alerts inside the launcher; if hidden, alerts fall back to the status bar. Top placement uses the Settings corner.");
        }
        if(services_.diskWarningGiB&&services_.setDiskWarningGiB){
            auto *form=formLayout();entry->diskWarning=new QSpinBox(healthGroup.first);
            entry->diskWarning->setObjectName("aftermarket-setting-disk-warning");
            entry->diskWarning->setRange(1,1000);entry->diskWarning->setSuffix(" GiB");
            entry->diskWarningBaseline=services_.diskWarningGiB();
            entry->diskWarning->setValue(entry->diskWarningBaseline);
            form->addRow("Recording disk warning below",entry->diskWarning);healthGroup.second->addLayout(form);
            entry->diskWarning->setToolTip("Amber below this threshold; red below 1 GiB. Uses the active recording destination.");
        }
        if(services_.micWarnings&&services_.setMicWarnings){
            auto *mic=checkbox("mic-warning","Remind me when a global microphone is muted on air",healthGroup.second,healthGroup.first,services_.micWarnings());
            mic->setToolTip("Optional reminder during streaming or unpaused recording. Only configured Mic/Aux inputs are checked; intentional muting may be normal.");
        }
        describe(healthGroup,"Amber for sustained pressure or low recording space; red for output impairment or critically low space. Hidden while healthy; hover or click for details.");
    }
    auto textures=section(appearance,"Surface textures");
    entry->textures=new SurfaceTextureEditor(*controller_,textures.first);
    textures.second->addWidget(entry->textures);
    textures.first->setVisible(!controller_->textureRoles().isEmpty()&&!controller_->texturePatterns().isEmpty());
    QObject::connect(tabs,&QTabWidget::currentChanged,page,[entry,textures](int index){
        if(index==0&&entry->textures){
            entry->textures->refreshChoices();
            textures.first->setVisible(!entry->textures->isHidden());
        }
    });
    QObject::connect(nav,&QListWidget::currentRowChanged,page,[entry,textures,tabs,stack,page](int index){
        if(index==stack->indexOf(page)&&tabs->currentIndex()==0&&entry->textures){
            entry->textures->refreshChoices();
            textures.first->setVisible(!entry->textures->isHidden());
        }
    });
    appearance.second->addStretch(1);

    auto menus=makeTab("Menus");
    auto menuGroup=section(menus,"Menu presentation");
    checkbox("compact-menus","Compact menus",menuGroup.second,menuGroup.first,
             controller_->compactMenusEnabled());
    checkbox("hamburger","Compact top menu bar",menuGroup.second,menuGroup.first,
             controller_->hamburgerMenuBarEnabled());
    checkbox("selections","Show selected submenu choices",menuGroup.second,menuGroup.first,
             controller_->showSubmenuSelections());
    auto interaction=section(menus,"Motion and tooltips");
    checkbox("motion","Interface animations",interaction.second,interaction.first,
             controller_->motionEnabled())->setToolTip("Menus, docks, AudioBus and gradient animation.");
    auto *tooltipRow=formLayout();
    entry->tooltipWidth=new QComboBox(menus.first);
    entry->tooltipWidth->setObjectName("aftermarket-setting-tooltip-width");
    entry->tooltipWidth->setAccessibleName("Maximum tooltip width");
    entry->tooltipBaseline=controller_->tooltipWidth();
    populateTooltipWidths(entry->tooltipWidth,entry->tooltipBaseline);
    tooltipRow->addRow("Maximum tooltip width",entry->tooltipWidth);
    interaction.second->addLayout(tooltipRow);
    menus.second->addStretch(1);

    auto mixer=makeTab("Mixer");
    auto routingGroup=section(mixer,"Routing");
    checkbox("mixer-back","AudioBus routing view (Audio Mixer)",routingGroup.second,routingGroup.first,
             controller_->mixerBacksideEnabled());
    describe(routingGroup,"Switch between the native mixer and AudioBus using the dock footer. Native routing and gain stay intact.");
    const auto gradient=controller_->gradientSettings();
    entry->gradientBaseline=gradient;
    GradientSpec spec;
    GradientSpec::parse(gradient,spec);
    auto gainGroup=section(mixer,"Gain controls");
    auto *knobs=checkbox("knobs","Use gain knobs",gainGroup.second,gainGroup.first,spec.knobs);
    auto *knobMeters=checkbox("knob-meters","Peak meters integrated into knobs",gainGroup.second,gainGroup.first,spec.knobMeters);
    auto *gainForm=formLayout();
    entry->selectedKnobSources=spec.knobSources;
    auto *sourceRow=new QWidget(gainGroup.first);auto *sourceLayout=new QHBoxLayout(sourceRow);
    sourceLayout->setContentsMargins(0,0,0,0);
    entry->knobSources=new QLineEdit(sourceRow);
    entry->knobSources->setObjectName("aftermarket-setting-knob-sources");
    entry->knobSources->setReadOnly(true);
    entry->knobSources->setText(spec.knobSources.isEmpty()?"All sources":spec.knobSources.join(", "));
    entry->knobSources->setToolTip("Selection summary. Choose Select sources to edit.");
    entry->selectKnobSources=new QPushButton("Select sources…",sourceRow);
    entry->selectKnobSources->setObjectName("aftermarket-select-knob-sources");
    sourceLayout->addWidget(entry->knobSources,1);sourceLayout->addWidget(entry->selectKnobSources);
    gainForm->addRow("Knob sources",sourceRow);
    gainGroup.second->addLayout(gainForm);
    auto updateGain=[entry,knobs,knobMeters]{
        knobMeters->setEnabled(knobs->isChecked());
        if(entry->knobSources)entry->knobSources->setEnabled(knobs->isChecked());
        if(entry->selectKnobSources)entry->selectKnobSources->setEnabled(knobs->isChecked());
    };
    QObject::connect(knobs,&QCheckBox::toggled,page,updateGain);updateGain();
    auto meterGroup=section(mixer,"Audio effects");
    checkbox("reactive","Audio-reactive mixer gradients",meterGroup.second,meterGroup.first,spec.audioReactive);
    checkbox("meter-pulse","Pulse native meter colors",meterGroup.second,meterGroup.first,spec.meters);
    describe(meterGroup,"Reactive effects use the gradient and Motion preferences.");
    mixer.second->addStretch(1);

    auto gradients=makeTab("Gradients");
    auto surfaceGroup=section(gradients,"Gradient surfaces");
    checkbox("gradients","Enable gradient tracks",surfaceGroup.second,surfaceGroup.first,spec.enabled);
    checkbox("slider-gradients","Sliders and rotary rings",surfaceGroup.second,surfaceGroup.first,spec.sliders);
    checkbox("progress-gradients","Progress bars",surfaceGroup.second,surfaceGroup.first,spec.progress);
    checkbox("title-gradients","Dock titlebar accents",surfaceGroup.second,surfaceGroup.first,spec.titlebars);
    checkbox("titlebar-fill","Gradient dock headers",surfaceGroup.second,surfaceGroup.first,spec.titlebarFill)
        ->setToolTip("Tint the entire dock header; takes precedence over the underline.");
    auto ditherGroup=section(gradients,"Dithering");
    auto *dither=checkbox("gradient-dither","Dither gradients",ditherGroup.second,ditherGroup.first,spec.dither);
    dither->setToolTip("Reduce 8-bit color banding with a stable physical-pixel pattern.");
    auto *ditherForm=formLayout();
    entry->ditherStrength=new QSpinBox(ditherGroup.first);entry->ditherStrength->setObjectName("aftermarket-setting-dither-strength");
    entry->ditherStrength->setRange(0,100);entry->ditherStrength->setSingleStep(5);entry->ditherStrength->setSuffix(" %");entry->ditherStrength->setValue(spec.ditherStrength);
    entry->ditherStrength->setToolTip("0% bypasses dithering; 100% distributes the full chosen color step. A color step of 1 is subtle debanding.");
    entry->ditherPattern=new QComboBox(ditherGroup.first);entry->ditherPattern->setObjectName("aftermarket-setting-dither-pattern");
    for(const auto &id:GradientSpec::ditherPatterns())entry->ditherPattern->addItem(GradientSpec::ditherPatternLabel(id),id);
    entry->ditherPattern->setCurrentIndex(entry->ditherPattern->findData(spec.ditherPattern));
    entry->ditherPixelSize=new QSpinBox(ditherGroup.first);entry->ditherPixelSize->setObjectName("aftermarket-setting-dither-pixel-size");
    entry->ditherPixelSize->setRange(1,GradientSpec::maxDitherPixelSize);entry->ditherPixelSize->setSuffix(" px");entry->ditherPixelSize->setValue(spec.ditherPixelSize);
    entry->ditherPixelSize->setToolTip("Physical pixels per dither cell, independent of the gradient size and matrix. Larger cells make a blockier pattern without pixelating the gradient or text.");
    entry->ditherColorStep=new QSpinBox(ditherGroup.first);entry->ditherColorStep->setObjectName("aftermarket-setting-dither-color-step");
    entry->ditherColorStep->setRange(1,GradientSpec::maxDitherColorStep);entry->ditherColorStep->setValue(spec.ditherColorStep);
    entry->ditherColorStep->setToolTip("1: subtle 8-bit debanding. 8–16: visible texture. 32: pronounced retro quantization. Larger steps reduce the number of available colors on gradient surfaces.");
    ditherForm->addRow("Strength",entry->ditherStrength);ditherForm->addRow("Color step",entry->ditherColorStep);ditherForm->addRow("Pattern",entry->ditherPattern);ditherForm->addRow("Pixel size",entry->ditherPixelSize);ditherGroup.second->addLayout(ditherForm);
    auto intensityGroup=section(gradients,"Intensity");
    auto *strengthForm=formLayout();
    auto strength=[&](const char *name,const char *label,int maximum,int value,const char *tip){
        auto *spin=new QSpinBox(intensityGroup.first);
        spin->setObjectName(name);spin->setRange(0,maximum);spin->setSingleStep(10);
        spin->setSuffix(" %");spin->setValue(value);spin->setToolTip(tip);
        strengthForm->addRow(label,spin);return spin;
    };
    entry->titlebarStrength=strength("aftermarket-setting-titlebar-strength","Titlebar strength",GradientSpec::maxTitlebarStrength,spec.titlebarStrength,
        "Full dock header and active-tab gradient. 200% is full color; 300% boosts color intensity; 0% restores native background.");
    entry->accentStrength=strength("aftermarket-setting-accent-strength","Accent strength",100,spec.accentStrength,
        "Gradient underlines, slider tracks, progress and gain rings. 0% retains native value cues; meter colors are unchanged.");
    intensityGroup.second->addLayout(strengthForm);
    auto paletteGroup=section(gradients,"Palette and animation");
    auto *mixerForm=formLayout();
    entry->gradientPattern=new QComboBox(paletteGroup.first);
    entry->gradientPattern->setObjectName("aftermarket-setting-gradient-pattern");
    for(const auto &id:GradientSpec::patterns())entry->gradientPattern->addItem(GradientSpec::patternLabel(id),id);
    entry->gradientPattern->setCurrentIndex(entry->gradientPattern->findData(spec.pattern));
    mixerForm->addRow("Animation",entry->gradientPattern);
    auto describePattern=[entry]{entry->gradientPattern->setToolTip(GradientSpec::patternDescription(entry->gradientPattern->currentData().toString()));};
    QObject::connect(entry->gradientPattern,&QComboBox::currentIndexChanged,page,[describePattern](int){describePattern();});describePattern();
    entry->gradientPeriod=new QSpinBox(paletteGroup.first);
    entry->gradientPeriod->setObjectName("aftermarket-setting-gradient-period");
    entry->gradientPeriod->setRange(400,GradientSpec::maxPeriod);
    entry->gradientPeriod->setSuffix(" ms");
    entry->gradientPeriod->setSingleStep(100);
    entry->gradientPeriod->setValue(spec.period);
    mixerForm->addRow("Loop duration",entry->gradientPeriod);
    entry->gradientScale=new QSpinBox(paletteGroup.first);
    entry->gradientScale->setObjectName("aftermarket-setting-gradient-scale");
    entry->gradientScale->setRange(GradientSpec::minScale,GradientSpec::maxScale);
    entry->gradientScale->setSingleStep(25);entry->gradientScale->setSuffix(" %");
    entry->gradientScale->setValue(spec.scale);
    entry->gradientScale->setToolTip("Larger regions and gentler color variation. 100% restores the original size.");
    mixerForm->addRow("Gradient size",entry->gradientScale);
    entry->gradientColors=new QLineEdit(paletteGroup.first);
    entry->gradientColors->setObjectName("aftermarket-setting-gradient-colors");
    entry->gradientColors->setPlaceholderText("Theme palette");
    entry->gradientColors->setToolTip("2–6 opaque colors, comma-separated; empty uses the theme.");
    QStringList colors;
    for(const auto &color:spec.colors)colors.append(color.name());
    entry->gradientColors->setText(colors.join(", "));
    mixerForm->addRow("Colors",entry->gradientColors);
    paletteGroup.second->addLayout(mixerForm);
    auto *preview=new PalettePreview(paletteGroup.first);
    auto updateDither=[entry,dither,preview]{entry->ditherStrength->setEnabled(dither->isChecked());entry->ditherPattern->setEnabled(dither->isChecked());entry->ditherPixelSize->setEnabled(dither->isChecked());entry->ditherColorStep->setEnabled(dither->isChecked());preview->setDither(dither->isChecked(),entry->ditherStrength->value(),entry->ditherPattern->currentData().toString(),entry->ditherPixelSize->value(),entry->ditherColorStep->value());};
    QObject::connect(dither,&QCheckBox::toggled,preview,updateDither);
    QObject::connect(entry->ditherStrength,&QSpinBox::valueChanged,preview,updateDither);
    QObject::connect(entry->ditherPixelSize,&QSpinBox::valueChanged,preview,updateDither);
    QObject::connect(entry->ditherColorStep,&QSpinBox::valueChanged,preview,updateDither);
    QObject::connect(entry->ditherPattern,&QComboBox::currentIndexChanged,preview,updateDither);updateDither();
    paletteGroup.second->addWidget(preview);
    QObject::connect(entry->gradientPattern,&QComboBox::currentIndexChanged,preview,[entry,preview](int){preview->setPattern(entry->gradientPattern->currentData().toString());});
    preview->setPattern(entry->gradientPattern->currentData().toString());
    QObject::connect(entry->gradientScale,&QSpinBox::valueChanged,preview,&PalettePreview::setScale);
    preview->setScale(spec.scale);
    auto *actions=new QHBoxLayout;actions->setContentsMargins(0,0,0,0);actions->setSpacing(4);
    auto *pick=new QPushButton("Add color…",paletteGroup.first);
    pick->setObjectName("aftermarket-settings-add-color");
    auto *theme=new QPushButton("Use theme",paletteGroup.first);
    theme->setObjectName("aftermarket-settings-use-theme");
    actions->addStretch();actions->addWidget(pick);actions->addWidget(theme);
    paletteGroup.second->addLayout(actions);
    auto *paletteHint=describe(paletteGroup,"");
    auto updatePalette=[entry,preview,pick,theme,paletteHint]{
        const auto text=entry->gradientColors->text().trimmed();
        preview->setColors(text);
        const auto valid=preview->property("validPalette").toBool();
        const auto count=text.isEmpty()?0:text.split(',').size();
        pick->setEnabled(count<6);
        theme->setEnabled(!text.isEmpty());
        paletteHint->setText(text.isEmpty()?"Using active theme colors.":valid?
            "Custom palette. Motion controls animation.":"Enter 2–6 valid opaque colors, or use the theme.");
    };
    QObject::connect(entry->gradientColors,&QLineEdit::textChanged,page,updatePalette);
    QObject::connect(theme,&QPushButton::clicked,entry->gradientColors,&QLineEdit::clear);
    QObject::connect(pick,&QPushButton::clicked,page,[entry,page]{
        const auto chosen=QColorDialog::getColor(page->palette().color(QPalette::Highlight),page,"Add gradient color");
        if(!chosen.isValid()||!entry->gradientColors)return;
        const auto current=entry->gradientColors->text().trimmed();
        // A single color is not a valid custom palette. Start with the
        // chosen color and the theme accent (also editable afterwards).
        entry->gradientColors->setText(current.isEmpty()?
            chosen.name()+", "+page->palette().color(QPalette::Highlight).name():
            current+", "+chosen.name());
    });
    updatePalette();
    gradients.second->addStretch(1);

    auto panels=makeTab("Panels");
    auto propertyGroup=section(panels,"Source and filter properties");
    if(services_.compactSourcePickerEnabled&&services_.setCompactSourcePicker){
        auto *embedded=checkbox("source-picker","Embed Add Source picker in OBS",
            propertyGroup.second,propertyGroup.first,services_.compactSourcePickerEnabled());
        embedded->setToolTip("Keep OBS's native source picker and source creation, "
                            "but display it as a compact panel inside the Sources area. "
                            "Takes effect the next time Add Source opens.");
    }
    checkbox("source-editor-tabs","Tabbed Properties / Filters",propertyGroup.second,propertyGroup.first,
             controller_->unifiedSourceEditor())->setToolTip("Switch between native source Properties and Filters in the same workspace. Native save/discard/cancel remains in control.");
    checkbox("sections","Collapsible property and filter groups",propertyGroup.second,propertyGroup.first,
             controller_->collapsiblePropertyGroups());
    auto *propertyForm=formLayout();
    entry->propertyColumns=new QComboBox(panels.first);
    entry->propertyColumns->setObjectName("aftermarket-setting-property-columns");
    entry->propertyColumns->addItem("Auto",0);
    entry->propertyColumns->addItem("1 column (native)",1);
    entry->propertyColumns->addItem("Up to 2 columns",2);
    entry->propertyColumns->addItem("Up to 3 columns",3);
    if(entry->healthPlacement)entry->healthPlacementBaseline=entry->healthPlacement->currentData().toInt();
    if(entry->diskWarning)entry->diskWarningBaseline=entry->diskWarning->value();
    entry->columnsBaseline=controller_->propertyColumns();
    entry->propertyColumns->setCurrentIndex(entry->propertyColumns->findData(entry->columnsBaseline));
    propertyForm->addRow("Source / filter settings",entry->propertyColumns);
    entry->propertyColumnWidth=new QSpinBox(propertyGroup.first);
    entry->propertyColumnWidth->setObjectName("aftermarket-setting-property-column-width");
    entry->propertyColumnWidth->setRange(180,420);
    entry->propertyColumnWidth->setSingleStep(10);
    entry->propertyColumnWidth->setSuffix(" px");
    entry->propertyColumnWidth->setToolTip("Lower values add columns sooner when resizing. Native editor minimum sizes still apply.");
    entry->columnWidthBaseline=controller_->propertyColumnWidth();
    entry->propertyColumnWidth->setValue(entry->columnWidthBaseline);
    propertyForm->addRow("Preferred column width",entry->propertyColumnWidth);
    auto updateWidthEnabled=[entry]{entry->propertyColumnWidth->setEnabled(entry->propertyColumns->currentData().toInt()!=1);};
    updateWidthEnabled();
    QObject::connect(entry->propertyColumns,&QComboBox::currentIndexChanged,page,[updateWidthEnabled](int){updateWidthEnabled();});
    propertyGroup.second->addLayout(propertyForm);

    auto dockGroup=section(panels,"Dock controls");
    checkbox("hover-overflow","Show dock overflow menu only on hover",dockGroup.second,dockGroup.first,
             titles_->hoverRevealOverflow())->setToolTip("When disabled, the three-dot menu remains subtly visible. Hover, keyboard focus and an open menu reveal it fully.");
    auto *panelsHint=new QLabel("Each dock's three-dot menu provides Collapse / Expand. "
                                 "These actions are local to the dock.",panels.first);
    panelsHint->setWordWrap(true);
    dockGroup.second->addWidget(panelsHint);
    panels.second->addStretch(1);

    auto actionStrip=makeTab("Action strip");
    auto stripGroup=section(actionStrip,"Menu bar shortcuts");
    checkbox("action-strip","Show OBS action strip",stripGroup.second,stripGroup.first,
             services_.actionStripEnabled?services_.actionStripEnabled():false);
    if(services_.editActionStrip){
        auto *edit=new QPushButton("Configure action-strip buttons…",actionStrip.first);
        edit->setObjectName("aftermarket-action-strip-edit");
        stripGroup.second->addWidget(edit);

    }
    actionStrip.second->addStretch(1);
    auto *workspaceRow=new QHBoxLayout;
    workspaceRow->setContentsMargins(0,0,0,0);
    workspaceRow->setSpacing(5);
    auto *workspaceHint=new QLabel("Interactive menu rules, mixer/gradient previews, dock layouts and Cue Deck live in the Workspace.",page);
    workspaceHint->setObjectName("aftermarket-settings-workspace-hint");
    workspaceHint->setWordWrap(true);
    workspaceRow->addWidget(workspaceHint,1);
    auto *openWorkspace=new QPushButton("Open Workspace…",page);
    openWorkspace->setObjectName("aftermarket-settings-open-workspace");
    openWorkspace->setAutoDefault(false);
    openWorkspace->setEnabled(bool(services_.openWorkspace));
    openWorkspace->setToolTip(services_.openWorkspace?
        "Closes Settings without applying staged Aftermarket changes, then opens Tools → Aftermarket → Workspace.":
        "Workspace is available from Tools → Aftermarket → Workspace.");
    if(services_.openWorkspace){
        QPointer<QDialog> safeDialog(dialog);
        const auto open=services_.openWorkspace;
        QObject::connect(openWorkspace,&QPushButton::clicked,page,[safeDialog,open]{
            if(safeDialog)safeDialog->reject();
            if(open)open();
        });
    }
    workspaceRow->addWidget(openWorkspace);
    root->addLayout(workspaceRow);
    entry->message=new QLabel("Changes take effect when you choose Apply or OK.",page);
    entry->message->setObjectName("aftermarket-settings-status");
    entry->message->setWordWrap(true);
    entry->message->setAccessibleName("Aftermarket settings status");
    root->addWidget(entry->message);
    entry->applyButton=buttons->button(QDialogButtonBox::Apply);
    auto updateDirty=[entry]{
        if(!entry->page)return;
        bool changed=entry->ellipsis &&
            entry->ellipsis->currentData().toString()!=entry->existingMode;
        for(auto it=entry->flags.cbegin();it!=entry->flags.cend();++it)
            if(it.value()&&it.value()->isChecked()!=entry->baseline.value(it.key(),false))
                changed=true;
        if(entry->textures&&entry->textures->dirty())changed=true;
        GradientSpec spec;
        GradientSpec::parse(entry->gradientBaseline,spec);
        QStringList originalColors;
        for(const auto &color:spec.colors)originalColors.append(color.name());
        if(entry->gradientPattern&&entry->gradientPattern->currentData().toString()!=spec.pattern)changed=true;
        if(entry->gradientPeriod&&entry->gradientPeriod->value()!=spec.period)
            changed=true;
        if(entry->gradientScale&&entry->gradientScale->value()!=spec.scale)changed=true;
        if(entry->titlebarStrength&&entry->titlebarStrength->value()!=spec.titlebarStrength)changed=true;
        if(entry->accentStrength&&entry->accentStrength->value()!=spec.accentStrength)changed=true;
        if(entry->ditherColorStep->value()!=spec.ditherColorStep||entry->ditherPixelSize->value()!=spec.ditherPixelSize||entry->ditherStrength->value()!=spec.ditherStrength||entry->ditherPattern->currentData().toString()!=spec.ditherPattern)changed=true;
        if(entry->gradientColors&&entry->gradientColors->text()!=originalColors.join(", "))
            changed=true;
        if(entry->knobSources&&entry->selectedKnobSources!=spec.knobSources)
            changed=true;
        if(entry->healthPlacement&&entry->healthPlacement->currentData().toInt()!=entry->healthPlacementBaseline)changed=true;
        if(entry->diskWarning&&entry->diskWarning->value()!=entry->diskWarningBaseline)changed=true;
        if(entry->tooltipWidth&&entry->tooltipWidth->currentData().toInt()!=entry->tooltipBaseline)changed=true;
        if(entry->propertyColumnWidth&&entry->propertyColumnWidth->value()!=entry->columnWidthBaseline)changed=true;
        if(entry->propertyColumns&&entry->propertyColumns->currentData().toInt()!=entry->columnsBaseline)
            changed=true;
        if(entry->stripeStrength&&entry->stripeStrength->value()!=
           entry->listRowsBaseline.value("strength").toInt(100))
            changed=true;
        if(changed){
            entry->editPending=true;
            // Native OBS only watches its own fields; enable the existing
            // Apply button for plugin-owned edits without faking an OBS edit.
            if(entry->applyButton)entry->applyButton->setEnabled(true);
            if(entry->message)entry->message->setText(
                "Unapplied Aftermarket changes. Choose Apply or OK to save.");
        }else{
            entry->editPending=false;
            if(entry->message)entry->message->setText(
                "Changes take effect when you choose Apply or OK.");
            // Do not disable native Apply: OBS may have OTHER unsaved fields.
        }
    };
    if(auto *edit=page->findChild<QPushButton*>("aftermarket-action-strip-edit")){
        QPointer<ObsSettingsPage> safe=this;
        QObject::connect(edit,&QPushButton::clicked,page,[safe,entry,updateDirty]{
            if(!safe||!safe->services_.editActionStrip||!entry->dialog)return;
            auto *flag=entry->flags.value("action-strip").data();
            const bool before=entry->baseline.value("action-strip");
            const bool hadDraft=flag&&flag->isChecked()!=before;
            safe->services_.editActionStrip(entry->dialog);
            if(!safe||!entry->page||!safe->services_.actionStripEnabled)return;
            const bool actual=safe->services_.actionStripEnabled();
            entry->baseline["action-strip"]=actual;
            if(auto *current=entry->flags.value("action-strip").data();current&&!hadDraft){
                const QSignalBlocker blocker(current);
                current->setChecked(actual);
            }
            updateDirty();
        });
    }
    if(entry->textures)entry->textures->changed=updateDirty;
    if(entry->healthPlacement)QObject::connect(entry->healthPlacement,&QComboBox::currentIndexChanged,page,[updateDirty](int){updateDirty();});
    if(entry->diskWarning)QObject::connect(entry->diskWarning,&QSpinBox::valueChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->tooltipWidth,&QComboBox::currentIndexChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->propertyColumnWidth,qOverload<int>(&QSpinBox::valueChanged),page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->propertyColumns,qOverload<int>(&QComboBox::currentIndexChanged),page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->ellipsis,qOverload<int>(&QComboBox::currentIndexChanged),
                     page,[updateDirty](int){updateDirty();});
    for(const auto &checkbox:entry->flags)
        if(checkbox)QObject::connect(checkbox,&QCheckBox::toggled,page,
                                     [updateDirty](bool){updateDirty();});
    QObject::connect(entry->stripeStrength,&QSlider::valueChanged,page,
                     [updateDirty](int){updateDirty();});
    QObject::connect(entry->gradientPattern,&QComboBox::currentIndexChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->gradientPeriod,qOverload<int>(&QSpinBox::valueChanged),
                     page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->gradientScale,&QSpinBox::valueChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->titlebarStrength,&QSpinBox::valueChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->accentStrength,&QSpinBox::valueChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->ditherStrength,&QSpinBox::valueChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->ditherPixelSize,&QSpinBox::valueChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->ditherColorStep,&QSpinBox::valueChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->ditherPattern,&QComboBox::currentIndexChanged,page,[updateDirty](int){updateDirty();});
    QObject::connect(entry->gradientColors,&QLineEdit::textChanged,
                     page,[updateDirty](const QString &){updateDirty();});
    QObject::connect(entry->selectKnobSources,&QPushButton::clicked,page,[entry,updateDirty]{
        QStringList selected;
        if(!selectMixerNames(entry->selectedKnobSources,selected)||!entry->page||!entry->knobSources)return;
        entry->selectedKnobSources=selected;
        entry->knobSources->setText(selected.isEmpty()?"All sources":selected.join(", "));
        updateDirty();
    });

    stack->addWidget(page);
    auto *item=new QListWidgetItem("Aftermarket",nav);
    item->setData(Qt::UserRole,QStringLiteral("aftermarket"));
    item->setIcon(settings_glyphs::icon(nav,"aftermarket",true));
    new settings_glyphs::PaletteWatch(nav,page,[entry]{
        if(!entry->navigation||!entry->pages||!entry->page)return;
        const int row=entry->pages->indexOf(entry->page);
        if(row>=0&&row<entry->navigation->count()){
            auto *item=entry->navigation->item(row);
            if(item->data(Qt::UserRole)==QStringLiteral("aftermarket"))item->setIcon(settings_glyphs::icon(entry->navigation,"aftermarket",true));
        }
    });
    const auto refreshTabInk=[tabs]{
        for(int i=0;i<tabs->count();++i)tabs->setTabIcon(i,settings_glyphs::tabIcon(tabs,i));
    };
    new settings_glyphs::PaletteWatch(tabs->tabBar(),page,refreshTabInk);
    QObject::connect(tabs,&QTabWidget::currentChanged,page,[refreshTabInk](int){refreshTabInk();});
    refreshTabInk();
    entries_.insert(dialog,entry);
    if(!pendingCategory_.isEmpty()&&selectCategory(entry,pendingCategory_))
        pendingCategory_.clear();
    QObject::connect(dialog,&QObject::destroyed,this,[this,dialog]{
        entries_.remove(dialog);
    });
    // OBS owns the Apply/OK/Cancel action. We only stage changed controls
    // until those native buttons are activated, leaving Cancel untouched.
    QObject::connect(buttons,&QDialogButtonBox::clicked,this,
        [this,entry,buttons](QAbstractButton *button){
            const auto role=buttons->buttonRole(button);
            if(role==QDialogButtonBox::ApplyRole||role==QDialogButtonBox::AcceptRole)
                commit(entry);
        });
}
bool ObsSettingsPage::commit(const std::shared_ptr<Entry> &entry){
    if(!controller_||!titles_||!entry||!entry->page)return false;
    // Build from CURRENT config to avoid overwriting unrelated edits made
    // outside the settings dialog while it was open.
    QString error;
    struct Change {
        std::function<bool(QString&)> apply;
        std::function<void()> undo;
    };
    QVector<Change> changes;
    auto addFlag=[&](const QString &key,
                     std::function<bool(bool,QString&)> write){
        auto it=entry->flags.find(key);
        if(it==entry->flags.end()||!it.value())return;
        const bool previous=entry->baseline.value(key,false);
        const bool current=it.value()->isChecked();
        if(current==previous)return;
        changes.append({[write,current](QString &err){return write(current,err);},
                       [write,previous]{QString ignored;write(previous,ignored);}});
    };
    const auto priorMode=titles_->ellipsisMode();
    const auto mode=entry->ellipsis->currentData().toString()=="middle"?
        Qt::ElideMiddle:Qt::ElideRight;
    if(mode!=priorMode){
        QPointer<DockTitleIcons> target=titles_;
        changes.append({[target,mode](QString &err){
                            if(target&&target->setEllipsisMode(mode))return true;
                            err="Unable to save app-wide ellipsis placement.";return false;
                        },
                        [target,priorMode]{if(target)target->setEllipsisMode(priorMode);}});
    }
    QPointer<DockTitleIcons> dockTitles=titles_;
    addFlag("hover-overflow",[dockTitles](bool enabled,QString &error){
        if(dockTitles&&dockTitles->setHoverRevealOverflow(enabled))return true;
        error="Unable to save dock overflow visibility.";return false;
    });
    QPointer<Controller> c=controller_;
    const int previousTooltip=entry->tooltipBaseline;
    const int tooltip=entry->tooltipWidth->currentData().toInt();
    if(tooltip!=previousTooltip)
        changes.append({[c,tooltip](QString &e){return c&&c->setTooltipWidth(tooltip,&e);},
                        [c,previousTooltip]{QString ignored;if(c)c->setTooltipWidth(previousTooltip,&ignored);}});
    const int previousColumns=entry->columnsBaseline;
    const int columns=entry->propertyColumns->currentData().toInt();
    if(columns!=previousColumns){
        auto write=[this,c](int mode,QString &e){
            if(!c||!c->setPropertyColumns(mode,&e))return false;
            if(services_.setPropertyColumns)services_.setPropertyColumns(mode);
            return true;
        };
        changes.append({[write,columns](QString &e){return write(columns,e);},
                        [write,previousColumns]{QString ignored;write(previousColumns,ignored);}});
    }

    const int previousColumnWidth=entry->columnWidthBaseline;
    const int columnWidth=entry->propertyColumnWidth->value();
    if(columnWidth!=previousColumnWidth){
        auto write=[this,c](int width,QString &e){
            if(!c||!c->setPropertyColumnWidth(width,&e))return false;
            if(services_.setPropertyColumnWidth)services_.setPropertyColumnWidth(width);
            return true;
        };
        changes.append({[write,columnWidth](QString &e){return write(columnWidth,e);},
                        [write,previousColumnWidth]{QString ignored;write(previousColumnWidth,ignored);}});
    }

    addFlag("transform",[c](bool b,QString &e){return c&&c->setModernTransformFrame(b,&e);});
    if(services_.setCompactSourcePicker)
        addFlag("source-picker",[this](bool b,QString &e){
            if(services_.setCompactSourcePicker(b))return true;
            e="Unable to save the Add Source picker setting.";
            return false;
        });
    if(services_.setHealthStats)
        addFlag("health-stats",[this](bool b,QString &e){
            if(services_.setHealthStats(b))return true;
            e="Unable to save the performance alerts setting.";return false;
        });
    if(entry->healthPlacement&&services_.setHealthPlacement){
        const int old=entry->healthPlacementBaseline,next=entry->healthPlacement->currentData().toInt();
        if(old!=next){
            auto write=[this](int value,QString &e){
                if(services_.setHealthPlacement(value))return true;
                e="Unable to save the performance alert placement.";return false;
            };
            changes.append({[write,next](QString&e){return write(next,e);},[write,old]{QString ignored;write(old,ignored);}});
        }
    }
    if(services_.setMicWarnings)addFlag("mic-warning",[this](bool value,QString &error){
        if(services_.setMicWarnings(value))return true;
        error="Unable to save the microphone reminder setting.";return false;
    });
    if(entry->diskWarning&&services_.setDiskWarningGiB){
        const int old=entry->diskWarningBaseline,next=entry->diskWarning->value();
        if(old!=next){
            auto write=[this](int value,QString &error){
                if(services_.setDiskWarningGiB(value))return true;
                error="Unable to save the recording disk warning threshold.";return false;
            };
            changes.append({[write,next](QString&e){return write(next,e);},[write,old]{QString ignored;write(old,ignored);}});
        }
    }
    addFlag("compact-menus",[c](bool b,QString &e){return c&&c->setCompactMenus(b,&e);});
    addFlag("motion",[c](bool b,QString &e){return c&&c->setMotionEnabled(b,&e);});
    addFlag("selections",[c](bool b,QString &e){return c&&c->setShowSubmenuSelections(b,&e);});
    addFlag("source-editor-tabs",[this,c](bool b,QString &e){
        if(!c||!c->setUnifiedSourceEditor(b,&e))return false;
        if(services_.setUnifiedSourceEditor)services_.setUnifiedSourceEditor(b);
        return true;
    });
    addFlag("sections",[this,c](bool b,QString &e){
        if(!c||!c->setCollapsiblePropertyGroups(b,&e))return false;
        if(services_.setPropertySections)services_.setPropertySections(b);
        return true;
    });
    addFlag("hamburger",[this,c](bool b,QString &e){
        if(services_.setHamburger&&!services_.setHamburger(b)){
            e="Cannot switch the native OBS menu bar in this layout.";return false;
        }
        if(c&&c->setHamburgerMenuBarEnabled(b,&e))return true;
        if(services_.setHamburger)services_.setHamburger(!b);
        return false;
    });
    addFlag("mixer-back",[this,c](bool b,QString &e){
        if(services_.setMixer&&!services_.setMixer(b)){
            e="Native OBS Audio Mixer is unavailable.";return false;
        }
        if(c&&c->setMixerBacksideEnabled(b,&e))return true;
        if(services_.setMixer)services_.setMixer(!b);
        return false;
    });
    addFlag("action-strip",[this](bool b,QString &e){
        if(services_.setActionStrip&&services_.setActionStrip(b))return true;
        e="Cannot update the OBS action strip in this layout.";return false;
    });
    auto currentRows=controller_->listRowSettings();
    auto newRows=currentRows;
    for(const auto &[key,field]:{qMakePair("scenes","scene-stripes"),
                                  qMakePair("sources","source-stripes")}){
        const bool old=entry->baseline.value(field,false);
        const bool next=entry->flags.value(field)->isChecked();
        if(old!=next)newRows[key]=next;
    }
    if(entry->stripeStrength&&entry->stripeStrength->value()!=
       entry->listRowsBaseline.value("strength").toInt(100))
        newRows["strength"]=entry->stripeStrength->value();
    if(newRows!=currentRows){
        changes.append({[this,c,newRows](QString &e){
                            if(!c||!c->setListRowSettings(newRows,&e))return false;
                            if(services_.setRowStripes)services_.setRowStripes(newRows);
                            return true;
                        },
                        [this,c,currentRows]{
                            QString ignored;
                            if(c)c->setListRowSettings(currentRows,&ignored);
                            if(services_.setRowStripes)services_.setRowStripes(currentRows);
                        }});
    }
    const QJsonObject originalGradient=controller_->gradientSettings();
    auto updatedGradient=originalGradient;
    const auto fields=QVector<QPair<QString,QString>>{
        {"knobs","knobs"},{"knob-meters","knobMeters"},
        {"gradients","enabled"},{"slider-gradients","sliders"},
        {"progress-gradients","progress"},{"reactive","audioReactive"},
        {"meter-pulse","meters"},{"title-gradients","titlebars"},{"titlebar-fill","titlebarFill"},{"gradient-dither","dither"}
    };
    for(const auto &field:fields){
        const bool before=entry->baseline.value(field.first,false);
        const bool now=entry->flags.value(field.first)->isChecked();
        if(before!=now)updatedGradient[field.second]=now;
    }
    GradientSpec originalSpec;
    GradientSpec::parse(entry->gradientBaseline,originalSpec);
    if(entry->gradientPattern->currentData().toString()!=originalSpec.pattern)updatedGradient["pattern"]=entry->gradientPattern->currentData().toString();
    if(entry->gradientPeriod->value()!=originalSpec.period)
        updatedGradient["period"]=entry->gradientPeriod->value();
    if(entry->gradientScale->value()!=originalSpec.scale)updatedGradient["scale"]=entry->gradientScale->value();
    if(entry->titlebarStrength->value()!=originalSpec.titlebarStrength)updatedGradient["titlebarStrength"]=entry->titlebarStrength->value();
    if(entry->accentStrength->value()!=originalSpec.accentStrength)updatedGradient["accentStrength"]=entry->accentStrength->value();
    if(entry->ditherColorStep->value()!=originalSpec.ditherColorStep)updatedGradient["ditherColorStep"]=entry->ditherColorStep->value();
    if(entry->ditherPixelSize->value()!=originalSpec.ditherPixelSize)updatedGradient["ditherPixelSize"]=entry->ditherPixelSize->value();
    if(entry->ditherStrength->value()!=originalSpec.ditherStrength)updatedGradient["ditherStrength"]=entry->ditherStrength->value();
    if(entry->ditherPattern->currentData().toString()!=originalSpec.ditherPattern)updatedGradient["ditherPattern"]=entry->ditherPattern->currentData().toString();
    if(entry->selectedKnobSources!=originalSpec.knobSources)
        updatedGradient["knobSources"]=QJsonArray::fromStringList(entry->selectedKnobSources);
    QStringList existingColors;
    for(const auto &color:originalSpec.colors)existingColors.append(color.name());
    if(entry->gradientColors->text().trimmed()!=existingColors.join(", ")){
        QJsonArray arr;
        for(const auto &token:entry->gradientColors->text().trimmed().isEmpty()?QStringList{}:entry->gradientColors->text().split(',')){
            QColor color(token.trimmed());
            if(!color.isValid()||color.alpha()!=255){
                entry->message->setText("Invalid gradient color: "+token.trimmed());
                if(entry->applyButton)entry->applyButton->setEnabled(true);
                return false;
            }
            arr.append(color.name());
        }
        updatedGradient["colors"]=arr;
    }
    if(updatedGradient!=originalGradient){
        GradientSpec validated;
        if(!GradientSpec::parse(updatedGradient,validated)){
            entry->message->setText("Invalid mixer gradient settings. Nothing saved.");
            if(entry->applyButton)entry->applyButton->setEnabled(true);
            return false;
        }
        changes.append({[c,updatedGradient,originalGradient](QString &e){
                            return c&&c->setGradientSettings(updatedGradient,&e,&originalGradient);
                        },
                        [c,originalGradient]{
                            QString ignored;
                            if(c)c->setGradientSettings(originalGradient,&ignored);
                        }});
    }
    if(entry->textures&&entry->textures->dirty()){
        const auto previous=controller_->textureSettings();
        const auto next=entry->textures->settings();
        const auto expected=entry->textures->baseline();
        changes.append({[c,next,expected](QString &e){return c&&c->setTextureSettings(next,&e,&expected);},
                        [c,previous]{if(c)c->setTextureSettings(previous);}});
    }
    int applied=0;
    for(const auto &change:changes){
        if(!change.apply(error)){
            for(int i=applied-1;i>=0;--i)changes.at(i).undo();
            entry->message->setText("Not saved: "+(error.isEmpty()?
                QStringLiteral("A setting could not be applied."):error));
            return false;
        }
        ++applied;
    }
    // Current state is the new baseline for repeated Apply clicks.
    for(auto it=entry->flags.cbegin();it!=entry->flags.cend();++it)
        if(it.value())entry->baseline[it.key()]=it.value()->isChecked();
    if(entry->healthPlacement)entry->healthPlacementBaseline=entry->healthPlacement->currentData().toInt();
    if(entry->diskWarning)entry->diskWarningBaseline=entry->diskWarning->value();
    entry->columnsBaseline=controller_->propertyColumns();
    entry->columnWidthBaseline=controller_->propertyColumnWidth();
    entry->tooltipBaseline=controller_->tooltipWidth();
    if(entry->textures)entry->textures->acceptSaved(controller_->textureSettings());
    entry->gradientBaseline=controller_->gradientSettings();
    GradientSpec savedSpec;
    GradientSpec::parse(entry->gradientBaseline,savedSpec);
    entry->selectedKnobSources=savedSpec.knobSources;
    entry->knobSources->setText(savedSpec.knobSources.isEmpty()?"All sources":savedSpec.knobSources.join(", "));

    entry->listRowsBaseline=controller_->listRowSettings();
    entry->existingMode=mode==Qt::ElideMiddle?"middle":"end";
    entry->editPending=false;
    entry->message->setText(applied?"Aftermarket settings applied and saved.":
                                "No Aftermarket settings changed.");
    return true;
}
void ObsSettingsPage::detach(){
    for(const auto &entry:entries_){
        if(!entry||!entry->page||!entry->dialog)continue;
        // Only tear down our OWN additions; never destroy OBS pages.
        if(entry->navigation&&entry->inkDelegate){
            if(entry->navigation->itemDelegate()==entry->inkDelegate&&entry->originalDelegate)
                entry->navigation->setItemDelegate(entry->originalDelegate);
            delete entry->inkDelegate.data();
        }
        if(entry->navigation&&entry->pages){
            const int idx=entry->pages->indexOf(entry->page);
            if(idx>=0){
                if(entry->navigation->currentRow()==idx)
                    entry->navigation->setCurrentRow(0);
                if(idx<entry->navigation->count() &&
                   entry->navigation->item(idx)->data(Qt::UserRole).toString()=="aftermarket")
                    delete entry->navigation->takeItem(idx);
                entry->pages->removeWidget(entry->page);
            }
        }
        delete entry->page.data();
    }
    entries_.clear();
}
}
