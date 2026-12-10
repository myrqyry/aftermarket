#include <QSpinBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QDialogButtonBox>
#include <QAction>
#include <QListWidget>
#include <QTabWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QGroupBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QTimer>
#include <QPointer>
#include <QImage>
#include <QSettings>
#include <QDockWidget>
#include <QToolButton>
#include <QCursor>
#include <QFile>
#include <QDir>
#include <QComboBox>
#include "button-shape-audit.h"
OBS_DECLARE_MODULE()
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"SETTINGSCHECK %s=%d",key,ok);}
static QMainWindow *mainWindow;
static QPointer<QDialog> dialog;
static QPointer<QTabWidget> tabs;
static QString root;
static int tab=0,widthPass=0;
static bool fitted=true,groups=true,controls=true;
static void next(){
 if(!dialog||!tabs)return;
 auto *area=qobject_cast<QScrollArea*>(tabs->currentWidget());
 const auto size=area?area->viewport()->size():QSize();
 bool fits=area&&area->horizontalScrollBar()->maximum()==0;
 bool grouped=area&&!area->findChildren<QGroupBox*>().isEmpty();
 fitted&=fits;groups&=grouped;
 if(area)for(auto *b:area->findChildren<QCheckBox*>()){
    const auto r=QRect(b->mapTo(area->widget(),QPoint()),b->size());
    controls&=area->widget()->rect().contains(r)&&b->width()>=b->minimumSizeHint().width();
 }
 blog(LOG_INFO,"SETTINGSDETAIL %s dialog=%dx%d viewport=%dx%d horizontal=%d vertical=%d",qPrintable(tabs->tabText(tab)),dialog->width(),dialog->height(),size.width(),size.height(),area?area->horizontalScrollBar()->maximum():-1,area?area->verticalScrollBar()->maximum():-1);
 if(widthPass==0)auditButtons(dialog,tabs->tabText(tab));
 if(widthPass==0)dialog->grab().save(root+"/"+tabs->tabText(tab).toLower().replace(' ','-')+".png");
 if(++tab<tabs->count()){tabs->setCurrentIndex(tab);QTimer::singleShot(150,qApp,next);return;}
 if(widthPass++==0){tab=0;dialog->resize(780,620);tabs->setCurrentIndex(tab);QTimer::singleShot(200,qApp,next);return;}
 tabs->setCurrentIndex(0);
 if(auto *mode=dialog->findChild<QComboBox*>("aftermarket-texture-mode")){
    mode->setCurrentIndex(mode->findData("custom"));QApplication::processEvents();
    bool fitsCaps=true;
    for(auto id:{"add","remove","up","down"}){
        auto *b=dialog->findChild<QPushButton*>(QString("aftermarket-texture-")+id);
        fitsCaps &= b&&b->isVisible()&&b->width()>=b->height();
    }
    check("texture_action_caps",fitsCaps);
    auditButtons(dialog,"texture-custom");dialog->grab().save(root+"/texture-custom.png");
    mode->setCurrentIndex(mode->findData("inherit"));QApplication::processEvents();
 }
 check("no_horizontal_overflow",fitted);
 check("native_groups_all_tabs",groups);
 check("controls_fit",controls);
 tabs->setCurrentIndex(4);
 auto *overflow=dialog->findChild<QCheckBox*>("aftermarket-setting-hover-overflow");
 check("hover_overflow_default",overflow&&overflow->isChecked());
 if(overflow)overflow->setChecked(false);
 auto *drawing=dialog->findChild<QCheckBox*>("aftermarket-setting-spatial-tools");
 check("drawing_collapsed_default",drawing&&!drawing->isChecked());
 if(drawing)drawing->setChecked(true);

 tabs->setCurrentIndex(2);
 auto *knobs=dialog->findChild<QCheckBox*>("aftermarket-setting-knobs");
 auto *select=dialog->findChild<QPushButton*>("aftermarket-select-knob-sources");
 auto *summary=dialog->findChild<QLineEdit*>("aftermarket-setting-knob-sources");
 bool picked=false;
 if(knobs&&select&&summary){
   knobs->setChecked(true);
   QTimer::singleShot(0,qApp,[&]{
     auto *picker=qobject_cast<QDialog*>(QApplication::activeModalWidget());
     if(!picker||picker==dialog)return;
     auto *all=picker->findChild<QCheckBox*>("augment-knob-all");
     auto *name=picker->findChild<QLineEdit*>("augment-knob-add-name");
     auto *add=picker->findChild<QPushButton*>("augment-knob-add");
     auto *buttons=picker->findChild<QDialogButtonBox*>();
     if(!all||!name||!add||!buttons){picker->reject();return;}
     all->setChecked(false);
     const bool blocked=!buttons->button(QDialogButtonBox::Ok)->isEnabled();
     name->setText("Fixture, offline");add->click();
     picked=blocked&&buttons->button(QDialogButtonBox::Ok)->isEnabled();
     buttons->button(QDialogButtonBox::Ok)->click();
   });
   select->click();
 }
 check("native_source_picker",picked&&summary&&summary->isReadOnly()&&summary->text()=="Fixture, offline");

 tabs->setCurrentIndex(3);
 auto *colors=dialog->findChild<QLineEdit*>("aftermarket-setting-gradient-colors");
 auto *preview=dialog->findChild<QWidget*>("aftermarket-settings-palette-preview");
 auto *theme=dialog->findChild<QPushButton*>("aftermarket-settings-use-theme");
 auto *apply=dialog->findChild<QDialogButtonBox*>("buttonBox")->button(QDialogButtonBox::Apply);
 if(!colors||!preview||!theme){check("preview",false);dialog->reject();mainWindow->close();return;}
 const auto before=preview->grab().toImage();
 colors->setText("#ff0000, #0000ff");QApplication::processEvents();
 check("live_draft_preview",preview->property("validPalette").toBool()&&preview->grab().toImage()!=before&&apply->isEnabled());
 theme->click();QApplication::processEvents();
 check("restore_theme",colors->text().isEmpty()&&preview->property("validPalette").toBool());
 auto *dither=dialog->findChild<QCheckBox*>("aftermarket-setting-gradient-dither");
 auto *ds=dialog->findChild<QSpinBox*>("aftermarket-setting-dither-strength");
 auto *dp=dialog->findChild<QComboBox*>("aftermarket-setting-dither-pattern");
 auto *px=dialog->findChild<QSpinBox*>("aftermarket-setting-dither-pixel-size");
 auto *step=dialog->findChild<QSpinBox*>("aftermarket-setting-dither-color-step");
 check("dither_controls",step&&step->value()==8&&!step->isEnabled()&&step->maximum()==32&&px&&px->value()==1&&!px->isEnabled()&&px->maximum()==16&&dither&&ds&&dp&&ds->value()==100&&!ds->isEnabled()&&!dp->isEnabled()&&dp->count()==4);
 if(!dither||!ds||!dp||!px||!step){dialog->reject();mainWindow->close();return;}
 colors->setText("#ff0000, #00ff00");QApplication::processEvents();
 auto plain=preview->grab().toImage();dither->setChecked(true);dp->setCurrentIndex(dp->findData("noise"));ds->setValue(65);QApplication::processEvents();
 auto noisy=preview->grab().toImage();px->setValue(4);QApplication::processEvents();
 check("dither_pixel_size_preview",px->isEnabled()&&preview->grab().toImage()!=noisy);
 auto coarse=preview->grab().toImage();step->setValue(24);QApplication::processEvents();
 check("dither_color_step_preview",step->isEnabled()&&preview->grab().toImage()!=coarse);
 ds->setValue(0);QApplication::processEvents();
 check("dither_preview",noisy!=plain&&preview->grab().toImage()==plain&&ds->isEnabled()&&dp->isEnabled());
 ds->setValue(65);
 apply->click();
 QTimer::singleShot(150,qApp,[]{
    QFile file(QDir::homePath()+"/.config/obs-studio/plugin_config/aftermarket/rules.json");
    file.open(QIODevice::ReadOnly);
    auto data=file.readAll();
    check("native_apply_persists",data.contains("#ff0000")&&data.contains("#00ff00"));
    const auto gradient=QJsonDocument::fromJson(data).object().value("gradient").toObject();
    QSettings titleSettings(QDir::homePath()+"/.config/obs-studio/plugin_config/aftermarket/dock-title-settings.ini",QSettings::IniFormat);
    QSettings drawingSettings(QDir::homePath()+"/.config/obs-studio/plugin_config/aftermarket/spatial-tools.ini",QSettings::IniFormat);
    auto *draw=mainWindow->findChild<QToolButton*>("aftermarket-spatial-draw");
    check("native_drawing_persists",drawingSettings.value("drawing/expanded",false).toBool()&&draw&&draw->isChecked());
    check("native_overflow_persists",titleSettings.contains("title/hoverRevealOverflow")&&!titleSettings.value("title/hoverRevealOverflow").toBool());
    check("native_source_identity_persists",gradient.value("knobSources").toArray()==QJsonArray{"Fixture, offline"});
    check("native_dither_persists",gradient.value("dither").toBool()&&gradient.value("ditherStrength").toInt()==65&&gradient.value("ditherPattern").toString()=="noise"&&gradient.value("ditherPixelSize").toInt()==4&&gradient.value("ditherColorStep").toInt()==24);
    dialog->reject();
    QTimer::singleShot(200,qApp,[]{
      auto *dock=mainWindow->findChild<QDockWidget*>("sourcesDock");
      auto *more=dock?dock->findChild<QToolButton*>("aftermarket-dock-more",Qt::FindDirectChildrenOnly):nullptr;
      if(!dock||!more||!dock->widget()){check("native_resting_overflow",false);mainWindow->close();return;}
      more->clearFocus();QCursor::setPos(dock->widget()->mapToGlobal(QPoint(10,20)));
      QTimer::singleShot(300,qApp,[dock,more]{
        const auto area=more->geometry();
        const auto resting=dock->grab(area).toImage();
        const bool visible=more->isVisible();
        more->hide();
        const auto background=dock->grab(area).toImage();
        more->show();
        check("native_resting_overflow",visible&&!resting.isNull()&&resting!=background);
        mainWindow->close();
      });
    });
 });
}
static void start(){
 mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 root=qEnvironmentVariable("PRESET_ROOT");
 auto *action=mainWindow->findChild<QAction*>("action_Settings");
 if(!action){check("native_action",false);mainWindow->close();return;}
 QTimer::singleShot(800,qApp,[]{
    for(auto *w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicSettings")&&w->isVisible())dialog=qobject_cast<QDialog*>(w);
    auto *nav=dialog?dialog->findChild<QListWidget*>("listWidget"):nullptr;
    tabs=dialog?dialog->findChild<QTabWidget*>("aftermarket-settings-tabs"):nullptr;
    auto items=nav?nav->findItems("Aftermarket",Qt::MatchExactly):QList<QListWidgetItem*>{};
    check("native_aftermarket_page",dialog&&tabs&&tabs->count()==6&&items.size()==1);
    if(!dialog||!tabs||items.size()!=1){if(dialog)dialog->reject();mainWindow->close();return;}
    nav->setCurrentItem(items.first());dialog->resize(1040,720);tabs->setCurrentIndex(0);
    QTimer::singleShot(200,qApp,next);
 });
 action->trigger();
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1100,qApp,start);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
