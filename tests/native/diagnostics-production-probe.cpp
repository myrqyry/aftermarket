#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QAction>
#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QTimer>
#include <QPointer>
#include <array>
OBS_DECLARE_MODULE()
namespace {
std::array<obs_source_t*,4> inputs{},filters{};
std::array<obs_sceneitem_t*,4> items{};
int attempts=0;
void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"PRODDIAG %s=%d",key,ok);}
long long counter(obs_source_t *source,const char *proc,const char *key){
 if(!source)return -1;
 calldata_t c{};long long value=-1;
 if(proc_handler_call(obs_source_get_proc_handler(source),proc,&c))
     calldata_get_int(&c,key,&value);
 calldata_free(&c);return value;
}
void finish(){
 for(size_t i=0;i<4;++i){
  if(items[i])obs_sceneitem_remove(items[i]);
  if(inputs[i]&&filters[i])obs_source_filter_remove(inputs[i],filters[i]);
  if(filters[i])obs_source_release(filters[i]);
  if(inputs[i])obs_source_release(inputs[i]);
 }
 inputs={};filters={};items={};
 static_cast<QWidget*>(obs_frontend_get_main_window())->close();
}
QString cell(QTableWidget *table,const QString &instance,const QString &metric,int column){
 if(!table)return {};
 for(int r=0;r<table->rowCount();++r)
  if(table->item(r,1)&&table->item(r,2)&&table->item(r,1)->text()==instance&&table->item(r,2)->text()==metric&&table->item(r,column))
   return table->item(r,column)->text();
 return {};
}
void waitReady(){
 const auto hits=counter(filters[0],"renderloom_cache_status_v2","hits");
 const auto captures=counter(filters[1],"sight_tracking_capture_stats_v1","captures");
 const auto shared=counter(filters[1],"sight_tracking_shared_capture_stats_v1","shared");
 const auto submitted=counter(filters[2],"hypershader_mp_capture_stats_v1","submitted");
 const auto reused=counter(filters[3],"emulens_resource_stats_v1","reused_targets");
 if((hits<2||captures<3||shared<1||submitted<3||reused<2)&&++attempts<60){
  QTimer::singleShot(200,qApp,waitReady);return;
 }
 blog(LOG_INFO,"PRODCOUNTS hits=%lld captures=%lld shared=%lld submitted=%lld reused=%lld",hits,captures,shared,submitted,reused);
 check("renderloom_work",hits>=2);
 check("sight_work",captures>=3&&shared>=1);
 check("hypershader_work",submitted>=3);
 check("emulens_work",reused>=2);
 auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *action=main->findChild<QAction*>("aftermarket-tools-diagnostics");
 check("action",action&&action->isEnabled());
 if(!action){finish();return;}
 action->trigger();
 QTimer::singleShot(250,qApp,[main]{
  QPointer<QDialog> dialog=main->findChild<QDialog*>("aftermarket-diagnostics-dashboard");
  auto *table=dialog?dialog->findChild<QTableWidget*>("aftermarket-diagnostics-table"):nullptr;
  auto *refresh=dialog?dialog->findChild<QPushButton*>("aftermarket-diagnostics-refresh"):nullptr;
  check("dashboard",dialog&&table&&refresh);
  if(!dialog||!table||!refresh){finish();return;}
  auto read=[table](const char *instance,const char *metric,int column){
   bool ok=false;const auto n=cell(table,instance,metric,column).toLongLong(&ok);return ok?n:-1;
  };
  check("real_rows",read("Production cache","Hits",3)>=2&&
    read("Production tracker","Submitted captures",3)>=3&&
    read("Production tracker","Shared captures",3)>=1&&
    read("Production shader","Submitted captures",3)>=3&&
    read("Production optics","Retained common targets",3)>=2);
  const auto bytes=counter(filters[3],"mqr_texture_memory_v1","owned_color_bytes");
  const auto shown=cell(table,"Production optics","Owned color textures",3);
  const auto expected=QString::number(double(bytes)/(1024.*1024.),'f',1)+" MiB";
  blog(LOG_INFO,"PRODTEXTURE optical_bytes=%lld displayed=%s",bytes,qPrintable(shown));
  check("real_optical_memory",bytes==2162688&&shown==expected&&
        cell(table,"Production optics","Owned color textures",4)=="—");
  QTimer::singleShot(1500,qApp,[dialog,table,refresh]{
   if(!dialog){finish();return;}
   refresh->click();
   auto delta=[table](const char *instance,const char *metric){
    bool ok=false;const auto n=cell(table,instance,metric,4).toLongLong(&ok);return ok?n:-1;
   };
   const auto cacheDelta=delta("Production cache","Hits");
   const auto sightDelta=delta("Production tracker","Submitted captures");
   const auto shaderDelta=delta("Production shader","Submitted captures");
   const auto opticsDelta=delta("Production optics","Retained common targets");
   blog(LOG_INFO,"PRODDELTAS cache=%lld sight=%lld shader=%lld optics=%lld",cacheDelta,sightDelta,shaderDelta,opticsDelta);
   check("actual_deltas",cacheDelta>0&&sightDelta>0&&shaderDelta>0&&opticsDelta==0);
   dialog->grab().save(qEnvironmentVariable("DIAG_ROOT")+"/production-dashboard.png");
   dialog->close();
   QTimer::singleShot(100,qApp,[dialog]{check("closed",!dialog);finish();});
  });
 });
}
void prepare(){
 auto *sceneSource=obs_frontend_get_current_scene();
 auto *scene=sceneSource?obs_scene_from_source(sceneSource):nullptr;
 const char *ids[]={"renderloom_frame_reuse","lll.sight.unified_tracking_filter","hypershader_filter","emulens"};
 const char *names[]={"Production cache","Production tracker","Production shader","Production optics"};
 bool ok=scene;
 for(int i=0;i<4;++i){
  auto *sourceSettings=obs_data_create();
  obs_data_set_string(sourceSettings,"file",qgetenv("DIAG_FACE").constData());
  inputs[i]=obs_source_create("image_source",qPrintable(QString("Face input %1").arg(i)),sourceSettings,nullptr);
  obs_data_release(sourceSettings);
  auto *opts=obs_data_create();
  if(i==0){obs_data_set_bool(opts,"opaque_opt_in",true);obs_data_set_int(opts,"cadence",2);}
  if(i==1){
   obs_data_set_string(opts,"tracking_mode","face");
   obs_data_set_string(opts,"face_model_path",qgetenv("DIAG_FACE_MODEL").constData());
   obs_data_set_string(opts,"face_mediapipe_runtime",qgetenv("DIAG_MP_RUNTIME").constData());
   obs_data_set_int(opts,"face_inference_edge",256);
   obs_data_set_bool(opts,"face_draw_overlay",true);
  }
  if(i==2){
   obs_data_set_string(opts,"shader_file",qgetenv("DIAG_SHADER").constData());
   obs_data_set_int(opts,"mp_controlnet_model",2);
  }
  if(i==3){obs_data_set_int(opts,"mode",17);obs_data_set_double(opts,"diff_strength",0);}
  filters[i]=obs_source_create(ids[i],names[i],opts,nullptr);
  obs_data_release(opts);
  if(!inputs[i]||!filters[i]||!scene){ok=false;continue;}
  obs_source_filter_add(inputs[i],filters[i]);
  items[i]=obs_scene_add(scene,inputs[i]);
  vec2 pos;vec2_set(&pos,float((i%2)*520),float((i/2)*520));
  obs_sceneitem_set_pos(items[i],&pos);
 }
 if(sceneSource)obs_source_release(sceneSource);
 check("instances",ok);
 if(!ok){finish();return;}
 QTimer::singleShot(1800,qApp,[]{
  auto *opts=obs_source_get_settings(filters[3]);
  obs_data_set_int(opts,"mode",18);
  obs_data_set_double(opts,"dio_strength",0);
  obs_source_update(filters[3],opts);obs_data_release(opts);
  waitReady();
 });
}
void event(enum obs_frontend_event e,void*){
 if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,prepare);
}
}
bool obs_module_load(void){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(event,nullptr);}
