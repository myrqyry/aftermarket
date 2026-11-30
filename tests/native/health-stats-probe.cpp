#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QStatusBar>
#include <QMenuBar>
#include <QComboBox>
#include <QLineEdit>
#include <QToolButton>
#include <QTimer>
#include <QDialog>
#include <QAction>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QListWidget>
#include <QDir>
#include <QStorageInfo>
#include <QSpinBox>
#include <QSettings>
#include <util/config-file.h>
#include <util/bmem.h>
OBS_DECLARE_MODULE()
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"HEALTHCHECK %s=%d",key,ok);}
static void probe(){
 auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 main->resize(1450,820);qApp->processEvents();
 auto *button=main->findChild<QToolButton*>("aftermarket-health-stats");
 auto *field=main->findChild<QLineEdit*>("aftermarket-command-center");
 check("attached",button!=nullptr);
 check("default_command_placement",button&&field&&field->isVisible()&&button->parentWidget()==field);
 check("sampled",button&&button->toolTip().contains("OBS CPU:")&&button->toolTip().contains("Render frame budget:"));
 auto *path=obs_frontend_get_current_record_output_path();
 const QString directory=path?QString::fromUtf8(path):QString{};
 if(path)bfree(path);
 const QStorageInfo storage(directory);
 const QString expected=QString::number(double(storage.bytesAvailable())/(1024.*1024.*1024.),'f',1)+" GiB";
 check("recording_disk_sampled",directory==qEnvironmentVariable("PRESET_ROOT")&&storage.isValid()&&storage.isReady()&&button&&button->toolTip().contains("Recording disk free: "+expected));

 if(button)blog(LOG_INFO,"HEALTHDETAIL %s",qPrintable(button->toolTip().replace('\n'," | ")));
 // The host may actually be busy; never assume that an idle output
 // means healthy rendering or system usage. Deterministic unit tests
 // exercise the healthy and recovery cases independently.
 const bool normal=button&&button->toolTip().startsWith("Performance normal");
 check("visibility_matches_sample",button&&(normal?button->isHidden():button->isVisible()&&!button->text().isEmpty()));
 // This fixture configures a very high threshold on its own profile.
 // Check a REAL visible, themed warning, not just its dynamic property.
 bool colored=false;
 if(button&&field&&button->isVisible()){
  const auto img=button->grab().toImage();
  const auto bg=QColor(button->property("alertSeverity").toString()=="critical"?"#b3263b":"#efb64d");
  int pixels=0;
  for(int y=0;y<img.height();++y)for(int x=0;x<img.width();++x)
   if(img.pixelColor(x,y)==bg)++pixels;
  colored=pixels>10&&field->rect().contains(button->geometry())&&field->textMargins().right()>button->width();
 }
 check("colored_command_alert",colored);

 if(button&&button->isVisible())main->menuBar()->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/alert.png");
 auto *settings=main->findChild<QAction*>("action_Settings");
 if(!settings){check("settings",false);main->close();return;}
 QTimer::singleShot(700,qApp,[main,button]{
  QDialog *dialog=nullptr;
  for(auto *w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicSettings")&&w->isVisible())dialog=qobject_cast<QDialog*>(w);
  auto *toggle=dialog?dialog->findChild<QCheckBox*>("aftermarket-setting-health-stats"):nullptr;
  check("settings",toggle&&toggle->isChecked());
  auto*placement=dialog?dialog->findChild<QComboBox*>("aftermarket-setting-health-placement"):nullptr;
  auto *disk=dialog?dialog->findChild<QSpinBox*>("aftermarket-setting-disk-warning"):nullptr;
  auto*buttons=dialog?dialog->findChild<QDialogButtonBox*>():nullptr;
  auto apply=[&]{if(buttons&&buttons->button(QDialogButtonBox::Apply))buttons->button(QDialogButtonBox::Apply)->click();};
  check("disk_threshold_setting",disk&&disk->value()==1000);
  auto *mic=dialog?dialog->findChild<QCheckBox*>("aftermarket-setting-mic-warning"):nullptr;
  check("mic_reminder_setting",mic&&!mic->isChecked());
  if(mic){mic->setChecked(true);apply();qApp->processEvents();}
  QSettings stored(qEnvironmentVariable("PRESET_ROOT")+"/home/.config/obs-studio/plugin_config/aftermarket/health-stats.ini",QSettings::IniFormat);
  check("mic_reminder_persisted",stored.value("health/micWarnings",false).toBool());

  if(disk){disk->setValue(5);apply();qApp->processEvents();}
  if(placement&&button){
   placement->setCurrentIndex(placement->findData(0));apply();qApp->processEvents();
   check("bottom_placement",button->parentWidget()==main->statusBar());
   placement->setCurrentIndex(placement->findData(1));apply();qApp->processEvents();
   auto*host=main->menuBar()->findChild<QWidget*>("aftermarket-menu-settings-host");
   check("top_placement",host&&button->parentWidget()==host);
   auto*gear=host?host->findChild<QToolButton*>("aftermarket-menu-settings"):nullptr;
   check("gear_preserved",gear&&gear->defaultAction()==main->findChild<QAction*>("action_Settings"));
   main->menuBar()->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/menu-alert.png");
   placement->setCurrentIndex(placement->findData(2));apply();qApp->processEvents();
   auto*top=host?host->findChild<QToolButton*>("aftermarket-health-stats-menu"):nullptr;
   check("both_placement",top&&button->parentWidget()==main->statusBar()&&top->isHidden()==button->isHidden());
   placement->setCurrentIndex(placement->findData(3));apply();qApp->processEvents();
   auto *field=main->findChild<QLineEdit*>("aftermarket-command-center");
   check("command_placement",field&&field->isVisible()&&button->parentWidget()==field);
   check("command_no_overlap",field&&(button->isHidden()||field->rect().contains(button->geometry())));
   main->menuBar()->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/command-alert.png");
  }else{check("bottom_placement",false);check("top_placement",false);check("gear_preserved",false);check("both_placement",false);check("command_placement",false);check("command_no_overlap",false);}
  if(toggle){
   toggle->setChecked(false);
   if(buttons&&buttons->button(QDialogButtonBox::Apply))buttons->button(QDialogButtonBox::Apply)->click();
   check("disable",button&&button->isHidden()&&!toggle->isChecked()&&main->findChild<QToolButton*>("aftermarket-health-stats-menu")->isHidden());
  }else check("disable",false);
  if(dialog)dialog->reject();
  QTimer::singleShot(250,qApp,[main]{main->close();});
 });
 settings->trigger();
}
static void event(enum obs_frontend_event e,void*){
 if(e!=OBS_FRONTEND_EVENT_FINISHED_LOADING)return;
 // Isolated native fixture only: both native output modes use this directory.
 auto *cfg=obs_frontend_get_profile_config();
 const auto path=qEnvironmentVariable("PRESET_ROOT").toUtf8();
 if(cfg){
  config_set_string(cfg,"SimpleOutput","FilePath",path.constData());
  config_set_string(cfg,"AdvOut","RecFilePath",path.constData());
 }
 QTimer::singleShot(10000,qApp,probe);
}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
