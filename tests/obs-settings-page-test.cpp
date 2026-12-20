#include <QSpinBox>
#include <QTimer>
#include "obs-settings-page.h"
#include "augment.h"
#include "dock-title-icons.h"
#include <QApplication>
#include <QDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QListWidget>
#include <QStackedWidget>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QCheckBox>
#include <QSlider>
#include <QMainWindow>
#include <QDockWidget>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QJsonArray>
#include <QSettings>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QGroupBox>
#include <QScrollArea>
#include <QScrollBar>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>
#include <iostream>
#define REQUIRE(x) do{if(!(x)){std::cerr<<"FAILED line "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
static QDialog *openSettings(){
    auto *dlg=new QDialog;
    dlg->setObjectName("OBSBasicSettings");
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    auto *row=new QHBoxLayout(dlg);
    auto *list=new QListWidget(dlg);list->setObjectName("listWidget");
    list->setProperty("fixture-original-delegate",QVariant::fromValue(static_cast<QObject*>(list->itemDelegate())));
    auto *stack=new QStackedWidget(dlg);stack->setObjectName("settingsPages");
    for(auto name:{"General","Appearance","Stream","Output","Audio",
                   "Video","Hotkeys","Accessibility","Advanced"}){
        list->addItem(name);
        stack->addWidget(new QWidget(stack));
    }
    list->setCurrentRow(0);
    QObject::connect(list,&QListWidget::currentRowChanged,stack,&QStackedWidget::setCurrentIndex);
    auto *box=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel|
                                   QDialogButtonBox::Apply,dlg);
    box->setObjectName("buttonBox");
    box->button(QDialogButtonBox::Apply)->setEnabled(false); // native OBS starts with Apply disabled
    QObject::connect(box,&QDialogButtonBox::clicked,dlg,[dlg,box](QAbstractButton *button){
        if(box->buttonRole(button)==QDialogButtonBox::RejectRole)
            dlg->close();
        else if(box->buttonRole(button)==QDialogButtonBox::AcceptRole)
            dlg->close();
    });
    auto *column=new QVBoxLayout;
    column->addWidget(stack);
    column->addWidget(box);
    row->addWidget(list);
    row->addLayout(column);
    dlg->resize(930,670);
    dlg->show();
    QApplication::processEvents();
    return dlg;
}
int main(int argc,char **argv){
    QApplication app(argc,argv);
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    auto rules=dir.filePath("rules.json");
    QFile file(rules);
    REQUIRE(file.open(QIODevice::WriteOnly));
    REQUIRE(file.write("{\"enabled\":true,\"rules\":[]}")>0);
    file.close();
    augment::Controller controller(rules);
    QMainWindow main;
    main.setObjectName("OBSBasic");
    main.resize(900,500);
    main.show();
    augment::DockTitleIcons titles(&main,nullptr,dir.filePath("dock-title-settings.ini"));
    int mixerCalls=0,sectionUpdates=0,stripeUpdates=0,stripCalls=0;
    bool stripEnabled=false;
    augment::ObsSettingsPage::Services services;
    services.setMixer=[&](bool){++mixerCalls;return true;};
    services.setActionStrip=[&](bool b){stripEnabled=b;++stripCalls;return true;};
    services.actionStripEnabled=[&]{return stripEnabled;};
    services.editActionStrip=[&](QWidget*){stripEnabled=!stripEnabled;};
    services.setPropertySections=[&](bool){++sectionUpdates;};
    int columnUpdates=0,widthUpdates=0;
    services.setPropertyColumns=[&](int mode){columnUpdates=mode;};
    services.setPropertyColumnWidth=[&](int width){widthUpdates=width;};
    services.setRowStripes=[&](const QJsonObject &){++stripeUpdates;};
    bool embeddedPickerEnabled=true;
    int pickerUpdates=0;
    services.compactSourcePickerEnabled=[&]{return embeddedPickerEnabled;};
    services.setCompactSourcePicker=[&](bool value){
        embeddedPickerEnabled=value;++pickerUpdates;return true;
    };
    bool healthEnabled=true;int healthUpdates=0,healthPlacement=0;
    bool workspaceOpened=false;
    services.openWorkspace=[&]{workspaceOpened=true;};
    services.healthPlacement=[&]{return healthPlacement;};
    services.setHealthPlacement=[&](int value){healthPlacement=value;return true;};
    services.healthStatsEnabled=[&]{return healthEnabled;};
    services.setHealthStats=[&](bool value){healthEnabled=value;++healthUpdates;return true;};
    auto bridge=std::make_unique<augment::ObsSettingsPage>(controller,titles,services);

    {
        auto *dialog=openSettings();
        bridge->scan();
        auto *nav=dialog->findChild<QListWidget*>("listWidget");
        auto *pages=dialog->findChild<QStackedWidget*>("settingsPages");
        REQUIRE(nav&&pages&&nav->count()==10&&pages->count()==10);
        REQUIRE(nav->item(9)->text()=="Aftermarket"&&!nav->item(9)->icon().isNull());
        bridge->scan();
        REQUIRE(nav->count()==10&&pages->count()==10);
        // A late extension entry or native fixed-color icon must be
        // monochrome using the row's actual palette roles, without
        // mutating the QIcon supplied by the other plugin.
        QPixmap blue(16,16);blue.fill(Qt::transparent);
        {QPainter p(&blue);p.fillRect(3,3,10,10,QColor("#0000ff"));}
        nav->item(0)->setIcon(QIcon(blue));
        const auto iconKey=nav->item(0)->icon().cacheKey();
        auto navPalette=nav->palette();
        navPalette.setColor(QPalette::Text,QColor("#a52a72"));
        navPalette.setColor(QPalette::HighlightedText,QColor("#174a80"));
        nav->setPalette(navPalette);app.processEvents();
        auto paintedInk=[&](bool selected,const QColor& expected,bool hovered=false){
            QImage image(240,32,QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);
            QStyleOptionViewItem opt;opt.initFrom(nav);opt.rect=image.rect();
            opt.decorationSize=QSize(16,16);opt.state=QStyle::State_Enabled|QStyle::State_Active;
            if(selected)opt.state|=QStyle::State_Selected;
            if(hovered)opt.state|=QStyle::State_MouseOver;
            opt.palette=nav->palette();opt.widget=nav;
            QPainter p(&image);nav->itemDelegate()->paint(&p,opt,nav->model()->index(0,0));p.end();
            int ink=0,blueCount=0;
            for(int y=0;y<image.height();++y)for(int x=0;x<24;++x){
                const auto c=image.pixelColor(x,y);
                ink+=c==expected;blueCount+=c==QColor("#0000ff");
            }
            return ink>10&&blueCount==0;
        };
        REQUIRE(paintedInk(false,QColor("#a52a72")));
        REQUIRE(paintedInk(true,QColor("#174a80")));
        nav->setStyleSheet("QListWidget::item:hover {color:#16a370;} QListWidget::item:selected:hover {color:#db723c; selection-color:#db723c;}");
        app.processEvents();
        REQUIRE(paintedInk(false,QColor("#16a370"),true));
        REQUIRE(paintedInk(true,QColor("#db723c"),true));
        nav->setStyleSheet("QListWidget::item:hover {color:#975ba2;}");
        app.processEvents();
        REQUIRE(paintedInk(false,QColor("#975ba2"),true));
        nav->setStyleSheet({});app.processEvents();
        REQUIRE(nav->item(0)->icon().cacheKey()==iconKey);

        nav->setCurrentRow(9);
        REQUIRE(pages->currentWidget()->objectName()=="aftermarket-native-settings");
        auto *tabs=pages->currentWidget()->findChild<QTabWidget*>("aftermarket-settings-tabs");
        REQUIRE(tabs&&tabs->count()==6);
        auto originalSettings=controller.gradientSettings();
        int opened=0;
        REQUIRE(bridge->openCategory("Gradients",[&]{++opened;}));
        REQUIRE(opened==0&&nav->currentRow()==9&&tabs->tabText(tabs->currentIndex())=="Gradients");
        REQUIRE(!bridge->openCategory("Unknown",[&]{++opened;}));
        REQUIRE(opened==0&&controller.gradientSettings()==originalSettings);
        REQUIRE(bridge->openCategory("Appearance",[&]{++opened;}));

        for(int i=0;i<tabs->count();++i)REQUIRE(!tabs->tabIcon(i).isNull());
        tabs->setStyleSheet("QTabBar::tab {color:#975ba2;} QTabBar::tab:selected {color:#167aaa;}");
        auto hasInk=[](const QIcon& icon,const QColor& ink){
            const auto im=icon.pixmap(16,16).toImage();
            int count=0;for(int y=0;y<im.height();++y)for(int x=0;x<im.width();++x){
                const auto p=im.pixelColor(x,y);
                if(p.alpha()>200&&qAbs(p.red()-ink.red())<4&&qAbs(p.green()-ink.green())<4&&qAbs(p.blue()-ink.blue())<4)++count;
            }
            return count>1;
        };
        for(int selected:{1,0}){
            tabs->setCurrentIndex(selected);app.processEvents();app.processEvents();
            for(int i=0;i<tabs->count();++i)REQUIRE(hasInk(tabs->tabIcon(i),QColor(i==selected?"#167aaa":"#975ba2")));
        }
        tabs->setStyleSheet({});app.processEvents();

        const auto originalIcon=nav->item(9)->icon().pixmap(16,16).toImage();
        auto iconPalette=nav->palette();iconPalette.setColor(QPalette::Text,QColor("#d02777"));nav->setPalette(iconPalette);
        app.processEvents();REQUIRE(nav->item(9)->icon().pixmap(16,16).toImage()!=originalIcon);

        REQUIRE(tabs->tabText(2)=="Mixer"&&tabs->tabText(3)=="Gradients");
        auto *gradientPage=tabs->widget(3);
        auto *mixerPage=tabs->widget(2);
        auto *overflow=dialog->findChild<QCheckBox*>("aftermarket-setting-hover-overflow");
        REQUIRE(overflow&&!overflow->isChecked());
        overflow->setChecked(true);
        REQUIRE(!titles.hoverRevealOverflow());
        overflow->setChecked(false);
        auto *routing=mixerPage->findChild<QCheckBox*>("aftermarket-setting-mixer-back");
        REQUIRE(routing&&routing->text()=="AudioBus routing view (Audio Mixer)");
        REQUIRE(gradientPage->findChild<QCheckBox*>("aftermarket-setting-titlebar-fill"));
        REQUIRE(!mixerPage->findChild<QCheckBox*>("aftermarket-setting-titlebar-fill"));
        auto *summary=mixerPage->findChild<QLineEdit*>("aftermarket-setting-knob-sources");
        REQUIRE(summary&&summary->isReadOnly()&&mixerPage->findChild<QPushButton*>("aftermarket-select-knob-sources"));
        auto *preview=gradientPage->findChild<QWidget*>("aftermarket-settings-palette-preview");
        auto *colors=gradientPage->findChild<QLineEdit*>("aftermarket-setting-gradient-colors");
        auto *theme=gradientPage->findChild<QPushButton*>("aftermarket-settings-use-theme");
        REQUIRE(preview&&colors&&theme&&gradientPage->findChild<QPushButton*>("aftermarket-settings-add-color"));
        REQUIRE(gradientPage->findChildren<QGroupBox*>().size()>=2);
        tabs->setCurrentIndex(3);app.processEvents();
        const auto original=preview->grab().toImage();
        colors->setText("#ff0000, #0000ff");app.processEvents();
        REQUIRE(preview->grab().toImage()!=original);
        REQUIRE(preview->property("validPalette").toBool());
        colors->setText("invalid");app.processEvents();
        REQUIRE(!preview->property("validPalette").toBool());
        theme->click();app.processEvents();
        REQUIRE(colors->text().isEmpty()&&preview->property("validPalette").toBool());
        REQUIRE(controller.gradientSettings().isEmpty());
        // Keep the native Apply state check below independent of preview edits.
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->setEnabled(false);
        tabs->setCurrentIndex(0);
        for(int width:{930,780}){
            dialog->resize(width,670);
            for(int i=0;i<tabs->count();++i){
                tabs->setCurrentIndex(i);app.processEvents();
                auto *area=qobject_cast<QScrollArea*>(tabs->currentWidget());
                REQUIRE(area&&area->horizontalScrollBar()->maximum()==0);
            }
        }
        tabs->setCurrentIndex(0);app.processEvents();
        REQUIRE(tabs->tabText(0)=="Appearance");
        auto *ellipsis=pages->currentWidget()->findChild<QComboBox*>("augment-global-ellipsis");
        REQUIRE(ellipsis&&ellipsis->currentData().toString()=="end");
        auto *stripeStrength=dialog->findChild<QSlider*>("aftermarket-setting-stripe-strength");
        REQUIRE(stripeStrength&&stripeStrength->minimum()==0&&stripeStrength->maximum()==200);
        REQUIRE(stripeStrength->value()==100);
        auto *picker=dialog->findChild<QCheckBox*>("aftermarket-setting-source-picker");
        REQUIRE(picker&&picker->isChecked());
        auto*health=dialog->findChild<QCheckBox*>("aftermarket-setting-health-stats");
        REQUIRE(health&&health->isChecked());
        auto*placement=dialog->findChild<QComboBox*>("aftermarket-setting-health-placement");REQUIRE(placement&&placement->currentData().toInt()==0);
        REQUIRE(!dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->isEnabled());
        auto *tooltip=dialog->findChild<QComboBox*>("aftermarket-setting-tooltip-width");
        REQUIRE(tooltip&&tooltip->currentData().toInt()==360);
        tooltip->setCurrentIndex(tooltip->findData(240));
        REQUIRE(controller.tooltipWidth()==360);
        auto *columnWidth=dialog->findChild<QSpinBox*>("aftermarket-setting-property-column-width");
        REQUIRE(columnWidth&&columnWidth->value()==240);
        columnWidth->setValue(200);
        REQUIRE(controller.propertyColumnWidth()==240&&widthUpdates==0);

        auto *sourceTabs=dialog->findChild<QCheckBox*>("aftermarket-setting-source-editor-tabs");
        REQUIRE(sourceTabs&&!sourceTabs->isChecked());sourceTabs->setChecked(true);
        REQUIRE(!controller.unifiedSourceEditor());
        picker->setChecked(false);
        REQUIRE(embeddedPickerEnabled&&pickerUpdates==0);
        REQUIRE(dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->isEnabled());
        picker->setChecked(true); // OBS owns Apply; it need not disable on undo
        REQUIRE(embeddedPickerEnabled&&pickerUpdates==0);
        ellipsis->setCurrentIndex(ellipsis->findData("middle"));
        QApplication::processEvents();
        REQUIRE(dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->isEnabled());
        REQUIRE(titles.ellipsisMode()==Qt::ElideRight); // native Cancel must truly discard
        auto *mixer=pages->currentWidget()->findChild<QCheckBox*>("aftermarket-setting-mixer-back");
        REQUIRE(mixer);
        mixer->setChecked(true);
        REQUIRE(!controller.mixerBacksideEnabled()&&mixerCalls==0);
        dialog->findChild<QSlider*>("aftermarket-setting-stripe-strength")->setValue(35);
        QApplication::processEvents();
        REQUIRE(controller.listRowSettings().isEmpty());
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->click();
        QApplication::processEvents();
        REQUIRE(titles.ellipsisMode()==Qt::ElideRight);
        REQUIRE(!controller.mixerBacksideEnabled()&&mixerCalls==0);
        REQUIRE(!controller.unifiedSourceEditor());
        REQUIRE(controller.propertyColumns()==0&&columnUpdates==0&&controller.tooltipWidth()==360&&controller.propertyColumnWidth()==240&&widthUpdates==0);
    }
    {
        auto *dialog=openSettings();
        bridge->scan();
        auto *nav=dialog->findChild<QListWidget*>("listWidget");
        nav->setCurrentRow(9);
        auto *ellipsis=dialog->findChild<QComboBox*>("augment-global-ellipsis");
        auto *mixer=dialog->findChild<QCheckBox*>("aftermarket-setting-mixer-back");
        REQUIRE(ellipsis&&mixer&&ellipsis->currentData().toString()=="end");
        ellipsis->setCurrentIndex(ellipsis->findData("middle"));
        mixer->setChecked(true);
        dialog->findChild<QCheckBox*>("aftermarket-setting-hover-overflow")->setChecked(true);
        dialog->findChild<QCheckBox*>("aftermarket-setting-scene-stripes")->setChecked(true);
        dialog->findChild<QSlider*>("aftermarket-setting-stripe-strength")->setValue(175);
        dialog->findChild<QCheckBox*>("aftermarket-setting-sections")->setChecked(true);
        dialog->findChild<QCheckBox*>("aftermarket-setting-source-editor-tabs")->setChecked(true);
        auto *columns=dialog->findChild<QComboBox*>("aftermarket-setting-property-columns");
        REQUIRE(columns&&columns->currentData().toInt()==0);
        columns->setCurrentIndex(columns->findData(2));
        auto *tooltip=dialog->findChild<QComboBox*>("aftermarket-setting-tooltip-width");
        REQUIRE(tooltip&&tooltip->currentData().toInt()==360);
        tooltip->setCurrentIndex(tooltip->findData(240));
        dialog->findChild<QCheckBox*>("aftermarket-setting-source-picker")->setChecked(false);
        dialog->findChild<QCheckBox*>("aftermarket-setting-health-stats")->setChecked(false);
        dialog->findChild<QComboBox*>("aftermarket-setting-health-placement")->setCurrentIndex(1);REQUIRE(healthPlacement==0);
        dialog->findChild<QCheckBox*>("aftermarket-setting-action-strip")->setChecked(true);
        dialog->findChild<QCheckBox*>("aftermarket-setting-knobs")->setChecked(true);
        auto *selectSources=dialog->findChild<QPushButton*>("aftermarket-select-knob-sources");
        REQUIRE(selectSources&&selectSources->isEnabled());
        bool picked=false;
        QTimer::singleShot(0,dialog,[&]{
            auto *picker=qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if(!picker)return;
            auto *all=picker->findChild<QCheckBox*>("augment-knob-all");
            auto *name=picker->findChild<QLineEdit*>("augment-knob-add-name");
            auto *add=picker->findChild<QPushButton*>("augment-knob-add");
            auto *buttons=picker->findChild<QDialogButtonBox*>();
            auto *list=picker->findChild<QListWidget*>("augment-knob-source-list");
            if(!all||!name||!add||!buttons||!list){picker->reject();return;}
            all->setChecked(false);
            const bool emptyBlocked=!buttons->button(QDialogButtonBox::Ok)->isEnabled();
            name->setText("Mic, Music");add->click();
            name->setText("Desktop");add->click();
            picked=emptyBlocked&&list->count()==2&&buttons->button(QDialogButtonBox::Ok)->isEnabled();
            buttons->button(QDialogButtonBox::Ok)->click();
        });
        selectSources->click();
        REQUIRE(picked&&controller.gradientSettings().isEmpty());
        QTimer::singleShot(0,dialog,[&]{
            auto *picker=qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if(!picker)return;
            if(auto *all=picker->findChild<QCheckBox*>("augment-knob-all"))all->setChecked(true);
            picker->reject();
        });
        selectSources->click();
        REQUIRE(dialog->findChild<QLineEdit*>("aftermarket-setting-knob-sources")->text().contains("Mic, Music"));


        auto *titleGrad=dialog->findChild<QCheckBox*>("aftermarket-setting-title-gradients");
        auto *pattern=dialog->findChild<QComboBox*>("aftermarket-setting-gradient-pattern");
        REQUIRE(titleGrad&&pattern&&pattern->currentData().toString()=="flow");
        auto *headerFill=dialog->findChild<QCheckBox*>("aftermarket-setting-titlebar-fill");
        REQUIRE(headerFill&&!headerFill->isChecked());headerFill->setChecked(true);
        auto *dither=dialog->findChild<QCheckBox*>("aftermarket-setting-gradient-dither");
        REQUIRE(dither&&!dither->isChecked());dither->setChecked(true);
        auto *ds=dialog->findChild<QSpinBox*>("aftermarket-setting-dither-strength");
        auto *dp=dialog->findChild<QComboBox*>("aftermarket-setting-dither-pattern");
        REQUIRE(ds&&dp&&ds->value()==100&&dp->currentData().toString()=="bayer8");
        ds->setValue(65);dp->setCurrentIndex(dp->findData("bayer4"));
        auto *px=dialog->findChild<QSpinBox*>("aftermarket-setting-dither-pixel-size");REQUIRE(px&&px->value()==1&&px->minimum()==1&&px->maximum()==16);px->setValue(4);
        auto *step=dialog->findChild<QSpinBox*>("aftermarket-setting-dither-color-step");REQUIRE(step&&step->value()==8&&step->minimum()==1&&step->maximum()==32);step->setValue(16);

        titleGrad->setChecked(true);pattern->setCurrentIndex(pattern->findData("nebula"));
        REQUIRE(pattern->currentData().toString()=="nebula");
        auto *period=dialog->findChild<QSpinBox*>("aftermarket-setting-gradient-period");REQUIRE(period&&period->maximum()==60000);period->setValue(24000);
        auto *headerStrength=dialog->findChild<QSpinBox*>("aftermarket-setting-titlebar-strength");
        auto *accentStrength=dialog->findChild<QSpinBox*>("aftermarket-setting-accent-strength");
        REQUIRE(headerStrength&&accentStrength&&headerStrength->value()==100&&headerStrength->maximum()==300&&accentStrength->value()==100);
        headerStrength->setValue(170);accentStrength->setValue(40);
        auto *scale=dialog->findChild<QSpinBox*>("aftermarket-setting-gradient-scale");
        REQUIRE(scale&&scale->value()==100&&scale->minimum()==50&&scale->maximum()==400);scale->setValue(275);
        auto *columnWidth=dialog->findChild<QSpinBox*>("aftermarket-setting-property-column-width");
        REQUIRE(columnWidth&&columnWidth->value()==240);columnWidth->setValue(200);
        REQUIRE(!controller.mixerBacksideEnabled()&&titles.ellipsisMode()==Qt::ElideRight);
        REQUIRE(controller.listRowSettings().value("scenes").toBool()==false);
        REQUIRE(!controller.collapsiblePropertyGroups()&&!stripEnabled);
        QApplication::processEvents();
        REQUIRE(dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->isEnabled());
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->click();
        QApplication::processEvents();
        REQUIRE(controller.mixerBacksideEnabled()&&mixerCalls==1);
        REQUIRE(titles.hoverRevealOverflow()&&QSettings(dir.filePath("dock-title-settings.ini"),QSettings::IniFormat).value("title/hoverRevealOverflow",false).toBool());
        REQUIRE(controller.listRowSettings().value("scenes").toBool()&&stripeUpdates==1);
        REQUIRE(controller.listRowSettings().value("strength").toInt()==175);
        REQUIRE(!embeddedPickerEnabled&&pickerUpdates==1);
        REQUIRE(controller.collapsiblePropertyGroups()&&sectionUpdates==1);
        REQUIRE(controller.propertyColumns()==2&&columnUpdates==2&&controller.tooltipWidth()==240);
        REQUIRE(controller.unifiedSourceEditor());
        REQUIRE(controller.propertyColumnWidth()==200&&widthUpdates==200&&!controller.setPropertyColumnWidth(179));
        REQUIRE(!controller.setPropertyColumns(4));
        REQUIRE(stripEnabled&&stripCalls==1);REQUIRE(!healthEnabled&&healthUpdates==1&&healthPlacement==1);
        REQUIRE(controller.gradientSettings().value("knobs").toBool());
        REQUIRE(controller.gradientSettings().value("knobSources").toArray()==QJsonArray({"Desktop","Mic, Music"}));
        REQUIRE(controller.gradientSettings().value("titlebars").toBool());
        REQUIRE(controller.gradientSettings().value("titlebarFill").toBool());
        REQUIRE(controller.gradientSettings().value("dither").toBool());
        REQUIRE(controller.gradientSettings().value("ditherStrength").toInt()==65&&controller.gradientSettings().value("ditherPattern").toString()=="bayer4");
        REQUIRE(controller.gradientSettings().value("ditherPixelSize").toInt()==4);
        REQUIRE(controller.gradientSettings().value("ditherColorStep").toInt()==16);
        REQUIRE(controller.gradientSettings().value("titlebarStrength").toInt()==170&&controller.gradientSettings().value("accentStrength").toInt()==40);
        REQUIRE(controller.gradientSettings().value("pattern").toString()=="nebula"&&controller.gradientSettings().value("period").toInt()==24000&&controller.gradientSettings().value("scale").toInt()==275);
        REQUIRE(titles.ellipsisMode()==Qt::ElideMiddle);
        REQUIRE(QSettings(dir.filePath("dock-title-settings.ini"),QSettings::IniFormat)
                    .value("title/ellipsis").toString()=="middle");
        dialog->close();
        QApplication::processEvents();
    }
    {
        auto *dialog=openSettings();
        bridge->scan();
        auto *nav=dialog->findChild<QListWidget*>("listWidget");
        nav->setCurrentRow(9);
        REQUIRE(dialog->findChild<QComboBox*>("aftermarket-setting-health-placement")->currentData().toInt()==1);
        REQUIRE(dialog->findChild<QComboBox*>("aftermarket-setting-property-columns")->currentData().toInt()==2);
        REQUIRE(dialog->findChild<QComboBox*>("aftermarket-setting-tooltip-width")->currentData().toInt()==240);
        REQUIRE(dialog->findChild<QComboBox*>("augment-global-ellipsis")
                       ->currentData().toString()=="middle");
        REQUIRE(dialog->findChild<QCheckBox*>("aftermarket-setting-mixer-back")->isChecked());
        REQUIRE(dialog->findChild<QCheckBox*>("aftermarket-setting-hover-overflow")->isChecked());
        REQUIRE(dialog->findChild<QSlider*>("aftermarket-setting-stripe-strength")->value()==175);
        REQUIRE(dialog->findChild<QCheckBox*>("aftermarket-setting-knobs")->isChecked());
        REQUIRE(dialog->findChild<QCheckBox*>("aftermarket-setting-title-gradients")->isChecked());
        REQUIRE(dialog->findChild<QCheckBox*>("aftermarket-setting-gradient-dither")->isChecked());
        REQUIRE(dialog->findChild<QSpinBox*>("aftermarket-setting-dither-pixel-size")->value()==4);
        REQUIRE(dialog->findChild<QSpinBox*>("aftermarket-setting-dither-strength")->value()==65&&dialog->findChild<QComboBox*>("aftermarket-setting-dither-pattern")->currentData().toString()=="bayer4");
        REQUIRE(dialog->findChild<QComboBox*>("aftermarket-setting-gradient-pattern")->currentData().toString()=="nebula");
        REQUIRE(dialog->findChild<QSpinBox*>("aftermarket-setting-gradient-scale")->value()==275);
        REQUIRE(dialog->findChild<QCheckBox*>("aftermarket-setting-action-strip")->isChecked());
        auto *stripFlag=dialog->findChild<QCheckBox*>("aftermarket-setting-action-strip");
        auto *editStrip=dialog->findChild<QPushButton*>("aftermarket-action-strip-edit");
        REQUIRE(editStrip&&stripFlag&&stripFlag->isChecked());
        editStrip->click();REQUIRE(!stripEnabled&&!stripFlag->isChecked());
        stripFlag->setChecked(true);
        editStrip->click();REQUIRE(stripEnabled&&stripFlag->isChecked());
        const int callsBefore=stripCalls;
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->click();
        REQUIRE(stripEnabled&&stripCalls==callsBefore);
        // Do not shift / override the original OBS native settings categories.
        for(int i=0;i<9;++i)REQUIRE(nav->item(i)->text()!="Aftermarket");
        dialog->close();
    }
    // OK is handled by OBS's own slot before the extension receives its
    // clicked notification. It must still commit staged edits.
    {
        auto *dialog=openSettings();
        bridge->scan();
        dialog->findChild<QListWidget*>("listWidget")->setCurrentRow(9);
        auto *ellipsis=dialog->findChild<QComboBox*>("augment-global-ellipsis");
        REQUIRE(ellipsis&&ellipsis->currentData().toString()=="middle");
        ellipsis->setCurrentIndex(ellipsis->findData("end"));
        QApplication::processEvents();
        REQUIRE(dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->isEnabled());
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        QApplication::processEvents();
        REQUIRE(titles.ellipsisMode()==Qt::ElideRight);
        REQUIRE(QSettings(dir.filePath("dock-title-settings.ini"),QSettings::IniFormat)
                    .value("title/ellipsis").toString()=="end");
    }
    {
        auto *dialog=openSettings();
        bridge->scan();
        auto *nav=dialog->findChild<QListWidget*>("listWidget");
        nav->setCurrentRow(9);
        auto *colors=dialog->findChild<QLineEdit*>("aftermarket-setting-gradient-colors");
        REQUIRE(colors);
        colors->setText("not a valid color");
        REQUIRE(dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->isEnabled());
        const QJsonObject previousGradient=controller.gradientSettings();
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->click();
        QApplication::processEvents();
        REQUIRE(controller.gradientSettings()==previousGradient);
        REQUIRE(dialog->findChild<QLabel*>("aftermarket-settings-status")->text()
                    .contains("Invalid gradient color"));
        colors->setText("#80ff0000, #00ff00");
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->click();
        REQUIRE(controller.gradientSettings()==previousGradient);
        REQUIRE(!dialog->findChild<QWidget*>("aftermarket-settings-palette-preview")->property("validPalette").toBool());
        REQUIRE(dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply)->isEnabled());

        dialog->close();QApplication::processEvents();
    }
    {
        // Compatible theme roles and validated assets are opt-in.
        QDir().mkpath(dir.filePath("patterns"));
        QDir::setSearchPaths("theme",{dir.path()});
        QFile tile(dir.filePath("patterns/grid.svg"));REQUIRE(tile.open(QIODevice::WriteOnly));
        tile.write("<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'><path fill='#908caa' fill-opacity='0.12' d='M0 0h1v8H0z'/></svg>");tile.close();
        const QString native="QDialog {background-color:#202020; /* aftermarket-surface:settings */ background-image:none;} QPushButton {/* aftermarket-surface:buttons */ background-image:none;}";
        app.setStyleSheet(native);
        auto *dialog=openSettings();bridge->scan();
        dialog->findChild<QListWidget*>("listWidget")->setCurrentRow(9);
        auto *surface=dialog->findChild<QComboBox*>("aftermarket-texture-surface");
        auto *mode=dialog->findChild<QComboBox*>("aftermarket-texture-mode");
        auto *pattern=dialog->findChild<QComboBox*>("aftermarket-texture-pattern");
        auto *strength=dialog->findChild<QSpinBox*>("aftermarket-texture-strength");
        auto *add=dialog->findChild<QPushButton*>("aftermarket-texture-add");
        auto *ink=dialog->findChild<QLineEdit*>("aftermarket-texture-ink");
        REQUIRE(surface&&mode&&pattern&&strength&&add&&ink);
        REQUIRE(surface->count()==2&&mode->currentData().toString()=="inherit");
        surface->setCurrentIndex(surface->findData("settings"));
        mode->setCurrentIndex(mode->findData("custom"));
        REQUIRE(pattern->currentData().toString()=="grid.svg");
        strength->setValue(75);
        ink->setText("#aabbcc");
        add->click();strength->setValue(35);
        surface->setCurrentIndex(surface->findData("buttons"));
        mode->setCurrentIndex(mode->findData("none"));
        REQUIRE(controller.textureSettings().isEmpty()&&app.styleSheet()==native);
        auto *apply=dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply);
        REQUIRE(apply->isEnabled());apply->click();app.processEvents();
        const auto saved=controller.textureSettings();
        auto layers=saved.value("settings").toObject().value("layers").toArray();
        REQUIRE(layers.size()==2&&layers[0].toObject().value("strength").toInt()==75);
        REQUIRE(layers[1].toObject().value("strength").toInt()==35);
        REQUIRE(saved.value("buttons").toObject().value("mode").toString()=="none");
        REQUIRE(app.styleSheet()!=native);
        mode->setCurrentIndex(mode->findData("inherit"));
        dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->click();
        app.processEvents();REQUIRE(controller.textureSettings()==saved);
        dialog=openSettings();bridge->scan();
        surface=dialog->findChild<QComboBox*>("aftermarket-texture-surface");
        mode=dialog->findChild<QComboBox*>("aftermarket-texture-mode");
        REQUIRE(surface&&mode);
        surface->setCurrentIndex(surface->findData("buttons"));
        REQUIRE(mode->currentData().toString()=="none");
        dialog->close();app.processEvents();
        REQUIRE(controller.setTextureSettings({}));
        app.setStyleSheet({});
    }
    {
        QDialog *opened=nullptr;
        REQUIRE(bridge->openCategory("Panels",[&]{opened=openSettings();}));
        REQUIRE(opened);
        auto *tabs=opened->findChild<QTabWidget*>("aftermarket-settings-tabs");
        REQUIRE(tabs&&tabs->tabText(tabs->currentIndex())=="Panels");
        REQUIRE(opened->findChild<QListWidget*>("listWidget")->currentRow()==9);
        opened->close();app.processEvents();
    }
    {
        auto *dialog=openSettings();
        bridge->scan();
        dialog->findChild<QListWidget*>("listWidget")->setCurrentRow(9);
        auto *open=dialog->findChild<QPushButton*>("aftermarket-settings-open-workspace");
        REQUIRE(open&&open->isEnabled()&&open->text()=="Open Workspace…");
        open->click();QApplication::processEvents();
        REQUIRE(workspaceOpened&&!dialog->isVisible());
    }
    {
        auto *dialog=openSettings();
        bridge->scan();
        auto *nav=dialog->findChild<QListWidget*>("listWidget");
        auto *pages=dialog->findChild<QStackedWidget*>("settingsPages");
        REQUIRE(nav->count()==10&&pages->count()==10);
        nav->setCurrentRow(9);
        bridge.reset();QApplication::processEvents();
        REQUIRE(nav->itemDelegate()==nav->property("fixture-original-delegate").value<QObject*>());
        REQUIRE(nav->count()==9&&pages->count()==9);
        REQUIRE(nav->currentRow()==0);
        REQUIRE(!dialog->findChild<QWidget*>("aftermarket-native-settings"));
        dialog->close();QApplication::processEvents();
    }
    std::cout<<"OBS native Settings Apply/Cancel/OK, rollback and teardown passed\n";
    return 0;
}
