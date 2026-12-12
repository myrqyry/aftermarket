#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/config-file.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QLineEdit>
#include <QTreeWidget>
#include <QListWidget>
#include <QInputDialog>
#include <QLabel>
#include <QAction>
#include <QTimer>
#include <QEventLoop>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <cmath>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"CUECHECK %s=%d",n,ok);}
static void wait(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
static const char*name(void*){return "Cue fixture audio";}
static void*create(obs_data_t*,obs_source_t*s){return s;}
static void destroy(void*){}
static QString uid(obs_source_t*s){return QString::fromUtf8(obs_source_get_uuid(s));}
static bool current(obs_source_t*s,bool preview=false){auto*c=preview?obs_frontend_get_current_preview_scene():obs_frontend_get_current_scene();bool ok=c==s;if(c)obs_source_release(c);return ok;}
static void probe(){
 auto*main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*first=obs_frontend_get_current_scene();
 auto*second=obs_scene_create("Cue target scene");
 auto*mic=obs_source_create("am_cue_audio","Cue fixture mic",nullptr,nullptr);
 auto*other=obs_source_create("am_cue_audio","Cue fixture group member",nullptr,nullptr);
 auto finish=[&]{if(first)obs_frontend_set_current_scene(first);if(mic)obs_source_release(mic);if(other)obs_source_release(other);if(second)obs_scene_release(second);if(first)obs_source_release(first);if(main)main->close();};
 if(!main||!first||!second||!mic||!other){check("setup",false);finish();return;}
 auto*target=obs_scene_get_source(second);
 for(auto*s:{mic,other}){obs_scene_add(obs_scene_from_source(first),s);obs_scene_add(second,s);obs_source_set_volume(s,.25f);}
 obs_source_set_muted(mic,true);
 const auto scope=QString::fromUtf8(config_get_string(obs_frontend_get_user_config(),"Basic","SceneCollectionFile"));
 const auto folder=qEnvironmentVariable("PRESET_ROOT")+"/home/.config/obs-studio/plugin_config/aftermarket/";
 QFile groups(folder+"mixer-groups.json");
 const QJsonObject group{{"id","fixture"},{"name","Cue fixture group"},{"members",QJsonArray{uid(mic),uid(other)}}};
 const auto bytes=QJsonDocument(QJsonObject{{"version",1},{"collections",QJsonObject{{scope,QJsonArray{group}}}}}).toJson();
 const bool saved=groups.open(QIODevice::WriteOnly)&&groups.write(bytes)==bytes.size();groups.close();
 wait(400);
 auto*action=main->findChild<QAction*>("aftermarket-tools-cue-deck");if(action&&action->isEnabled())action->trigger();
 wait(250);
 auto*manager=main->findChild<QWidget*>("aftermarket-cue-deck-manager");
 QPushButton*newCue=nullptr;if(manager)for(auto*b:manager->findChildren<QPushButton*>())if(b->text()=="New cue")newCue=b;
 check("setup",saved&&!scope.isEmpty()&&newCue);
 if(!saved||!newCue){finish();return;}
 QStringList choices{"Switch to Cue target scene","Wait","Unmute Cue fixture mic","Raise gain 3 dB · Cue fixture group"};
 int index=0,stage=0;bool pickerOk=true;
 QTimer driver;driver.setInterval(20);
 QObject::connect(&driver,&QTimer::timeout,qApp,[&]{
  auto*d=qobject_cast<QDialog*>(QApplication::activeModalWidget());if(!d)return;
  if(stage==0){
   auto*n=d->findChild<QLineEdit*>("aftermarket-cue-name");if(!n)return;
   n->setText("Native show cue");
   if(index==choices.size()){
    auto*steps=d->findChild<QListWidget*>("aftermarket-cue-steps");
    pickerOk=pickerOk&&steps&&steps->count()==4;
    driver.stop();auto*box=d->findChild<QDialogButtonBox*>();
    if(pickerOk&&box)box->button(QDialogButtonBox::Save)->click();else d->reject();
    return;
   }
   QPushButton*b=nullptr;
   if(choices[index]=="Wait"){for(auto*w:d->findChildren<QPushButton*>())if(w->text()=="+ Wait")b=w;}
   else b=d->findChild<QPushButton*>("aftermarket-cue-native");
   if(!b){pickerOk=false;driver.stop();d->reject();return;}
   stage=1;QTimer::singleShot(0,b,[b]{b->click();});return;
  }
  if(choices[index]=="Wait"){
   if(auto*input=qobject_cast<QInputDialog*>(d)){input->setIntValue(500);++index;stage=0;input->accept();}return;
  }
  auto*tree=d->findChild<QTreeWidget*>("aftermarket-choice-tree");if(!tree)return;
  QTreeWidgetItem*match=nullptr;
  for(int i=0;i<tree->topLevelItemCount();++i){auto*g=tree->topLevelItem(i);for(int j=0;j<g->childCount();++j)if(g->child(j)->text(0)==choices[index])match=g->child(j);}
  ++index;stage=0;
  auto*box=d->findChild<QDialogButtonBox*>();
  if(match&&box){tree->setCurrentItem(match);box->button(QDialogButtonBox::Ok)->click();}
  else{pickerOk=false;d->reject();}
 });
 QTimer watchdog;watchdog.setSingleShot(true);QObject::connect(&watchdog,&QTimer::timeout,qApp,[&]{pickerOk=false;driver.stop();for(auto*w:QApplication::topLevelWidgets())if(auto*d=qobject_cast<QDialog*>(w);d&&d->isModal())d->reject();});
 watchdog.start(8000);driver.start();newCue->click();driver.stop();watchdog.stop();
 auto*list=manager->findChild<QListWidget*>("aftermarket-cue-list");
 auto*run=manager->findChild<QPushButton*>("aftermarket-cue-run");
 auto*status=manager->findChild<QLabel*>("aftermarket-cue-status");
 check("picker_saved",pickerOk&&list&&list->count()==1&&run&&status);
 check("authoring_inert",current(first)&&obs_source_muted(mic)&&std::abs(obs_source_get_volume(mic)-.25f)<.001);
 if(!pickerOk||!list||list->count()!=1||!run||!status){finish();return;}
 run->click();wait(150);
 check("scene_before_wait",current(target)&&obs_source_muted(mic)&&std::abs(obs_source_get_volume(mic)-.25f)<.001);
 wait(650);
 check("native_sequence",!obs_source_muted(mic)&&std::abs(obs_source_get_volume(mic)-.25*std::pow(10.,3./20.))<.001&&std::abs(obs_source_get_volume(other)-.25*std::pow(10.,3./20.))<.001&&status->text().contains("Completed"));
 obs_frontend_set_current_scene(first);wait(400);
 // Explicit Studio Mode behavior is preview-only, not a program cut.
 obs_frontend_set_preview_program_mode(true);wait(400);
 obs_frontend_set_current_preview_scene(first);wait(150);
 run->click();wait(150);
 check("studio_preview_only",current(first)&&current(target,true));
 wait(650);obs_frontend_set_preview_program_mode(false);obs_frontend_set_current_scene(first);wait(350);
 // Removing a group member must prevent the very first scene action.
 obs_source_remove(other);wait(250);run->click();wait(250);
 check("group_preflight_blocks_scene",current(first)&&status->text().contains("preflight")&&status->text().contains("Mixer group"));
 obs_source_remove(mic);wait(250);run->click();wait(250);
 check("source_preflight_blocks_scene",current(first)&&status->text().contains("Missing audio source"));
 finish();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(4000,qApp,probe);}
bool obs_module_load(){
 const auto root=qEnvironmentVariable("PRESET_ROOT");
 if(!root.startsWith("/tmp/am-cue-deck.")||qEnvironmentVariable("HOME")!=root+"/home"||qEnvironmentVariable("XDG_CONFIG_HOME")!=root+"/home/.config")return false;
 obs_source_info info{};info.id="am_cue_audio";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;info.get_name=name;info.create=create;info.destroy=destroy;obs_register_source(&info);
 obs_frontend_add_event_callback(event,nullptr);return true;
}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
