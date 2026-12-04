#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QAction>
#include <QDialog>
#include <QCheckBox>
#include <QTableWidget>
#include <QPushButton>
#include <QPointer>
#include <QTimer>
OBS_DECLARE_MODULE()
namespace {
obs_source_t *cache=nullptr,*tracker=nullptr;
int reads=0;
long long captures=120;
const char *name(void*){return "Diagnostics counter fixture";}
void *create(obs_data_t*,obs_source_t*s){
 proc_handler_add(obs_source_get_proc_handler(s),
     "void sight_tracking_capture_stats_v1(out int captures, out int growths)",
     [](void*,calldata_t*c){++reads;calldata_set_int(c,"captures",captures);calldata_set_int(c,"growths",4);},nullptr);
 return s;
}
void destroy(void*){}
void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"DIAGCHECK %s=%d",name,ok);}
QString cell(QTableWidget *table,const QString &instance,const QString &metric,int column){
 if(!table)return {};
 for(int r=0;r<table->rowCount();++r)
  if(table->item(r,1)&&table->item(r,2)&&table->item(r,1)->text()==instance&&table->item(r,2)->text()==metric&&table->item(r,column))
   return table->item(r,column)->text();
 return {};
}
void probe(){
 auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 cache=obs_source_create_private("renderloom_frame_reuse","Native cache",nullptr);
 tracker=obs_source_create_private("lll.sight.unified_tracking_filter","Counter fixture",nullptr);
 check("instances",cache&&tracker);
 auto *action=main->findChild<QAction*>("aftermarket-tools-diagnostics");
 check("action",action&&action->isEnabled());
 if(!action){main->close();return;}
 action->trigger();
 QTimer::singleShot(200,qApp,[main,action]{
  QPointer<QDialog> dialog=main->findChild<QDialog*>("aftermarket-diagnostics-dashboard");
  auto *table=dialog?dialog->findChild<QTableWidget*>("aftermarket-diagnostics-table"):nullptr;
  auto *live=dialog?dialog->findChild<QCheckBox*>("aftermarket-diagnostics-live"):nullptr;
  auto *refresh=dialog?dialog->findChild<QPushButton*>("aftermarket-diagnostics-refresh"):nullptr;
  check("modeless",dialog&&dialog->isVisible()&&!dialog->isModal());
  check("real_cache",cell(table,"Native cache","Hits",3)=="0");
  check("fixture",cell(table,"Counter fixture","Submitted captures",3)=="120"&&cell(table,"Counter fixture","Submitted captures",4)=="—");
  check("missing_group",cell(table,"Counter fixture","Shared captures",3)=="Unavailable");
  check("manual_default",live&&!live->isChecked()&&reads==1);
  if(!dialog||!table||!live||!refresh){main->close();return;}
  captures+=5;refresh->click();
  check("manual_delta",cell(table,"Counter fixture","Submitted captures",4)=="+5");
  action->trigger();
  QTimer::singleShot(100,qApp,[main,dialog,table,live]{
   check("singleton",dialog&&main->findChildren<QDialog*>("aftermarket-diagnostics-dashboard").size()==1);
   if(!dialog){main->close();return;}
   captures+=7;live->setChecked(true);
   QTimer::singleShot(1150,qApp,[main,dialog,table]{
    check("live_delta",dialog&&cell(table,"Counter fixture","Submitted captures",3)=="132"&&cell(table,"Counter fixture","Submitted captures",4)=="+7");
    if(dialog)dialog->grab().save(qEnvironmentVariable("DIAG_ROOT")+"/dashboard.png");
    if(dialog)dialog->close();
    const auto before=reads;
    QTimer::singleShot(1250,qApp,[main,dialog,before]{
     check("closed_and_stopped",!dialog&&reads==before);
     obs_source_release(tracker);tracker=nullptr;obs_source_release(cache);cache=nullptr;
     main->close();
    });
   });
  });
 });
}
void event(enum obs_frontend_event e,void*){
 if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,probe);
}
}
bool obs_module_load(void){
 obs_source_info info{};info.id="lll.sight.unified_tracking_filter";info.type=OBS_SOURCE_TYPE_FILTER;
 info.get_name=name;info.create=create;info.destroy=destroy;
 obs_register_source(&info);
 obs_frontend_add_event_callback(event,nullptr);return true;
}
void obs_module_unload(void){
 obs_frontend_remove_event_callback(event,nullptr);
 if(tracker)obs_source_release(tracker);
 if(cache)obs_source_release(cache);
}
