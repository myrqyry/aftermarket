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
obs_source_t *input=nullptr,*filter=nullptr;
obs_sceneitem_t *item=nullptr;
unsigned attempts=0;
bool moved=false;
QPointer<QDialog> dialog;
std::array<long long,3> counts(){
    std::array<long long,3> values{-1,-1,-1};
    calldata_t c{};const char* keys[]={"gpu_warps","cpu_warps","memory_denials"};
    if(filter&&proc_handler_call(obs_source_get_proc_handler(filter),"sight_longpipe_warp_stats_v1",&c))
        for(size_t i=0;i<values.size();++i)if(!calldata_get_int(&c,keys[i],&values[i]))values[i]=-1;
    calldata_free(&c);
    return values;
}
std::array<long long,3> admission(){
    std::array<long long,3> values{-1,-1,-1};
    calldata_t c{};const char* keys[]={"retries","recovered","busy_fallbacks"};
    if(filter&&proc_handler_call(obs_source_get_proc_handler(filter),"sight_longpipe_warp_admission_v1",&c))
        for(size_t i=0;i<values.size();++i)if(!calldata_get_int(&c,keys[i],&values[i]))values[i]=-1;
    calldata_free(&c);return values;
}
void check(const char*key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"WARPDIAG %s=%d",key,ok);}
void finish(){
    if(dialog)dialog->close();
    if(item)obs_sceneitem_remove(item);
    if(input&&filter)obs_source_filter_remove(input,filter);
    if(filter)obs_source_release(filter);
    if(input)obs_source_release(input);
    filter=input=nullptr;item=nullptr;
    static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();
}
QString cell(QTableWidget*table,const QString& metric,int column){
    if(!table)return {};
    for(int i=0;i<table->rowCount();++i)
        if(table->item(i,1)&&table->item(i,2)&&table->item(i,1)->text()=="Production Longpipe"&&
           table->item(i,2)->text()==metric&&table->item(i,column))
            return table->item(i,column)->text();
    return {};
}
void change(){
    moved=!moved;auto*d=obs_data_create();
    obs_data_set_string(d,"file",qgetenv(moved?"DIAG_MOVED":"DIAG_IMAGE").constData());
    obs_source_update(input,d);obs_data_release(d);
}
void verify(){
    const bool denied=qgetenv("DIAG_DENIED")=="1";
    const auto v=counts();
    const bool ready=denied?v[0]==0&&v[1]>0&&v[2]>0:v[0]>0&&v[1]==0&&v[2]==0;
    if(!ready&&++attempts<25){change();QTimer::singleShot(800,qApp,verify);return;}
    blog(LOG_INFO,"WARPCOUNTS gpu=%lld cpu=%lld denied=%lld",v[0],v[1],v[2]);
    check("producer",ready);
    if(!ready){finish();return;}
    auto*main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    auto*action=main->findChild<QAction*>("aftermarket-tools-diagnostics");
    check("action",action&&action->isEnabled());
    if(!action){finish();return;}
    action->trigger();
    QTimer::singleShot(200,qApp,[main,denied]{
        dialog=main->findChild<QDialog*>("aftermarket-diagnostics-dashboard");
        auto*table=dialog?dialog->findChild<QTableWidget*>("aftermarket-diagnostics-table"):nullptr;
        auto*refresh=dialog?dialog->findChild<QPushButton*>("aftermarket-diagnostics-refresh"):nullptr;
        check("dashboard",dialog&&table&&refresh);
        if(!dialog||!table||!refresh){finish();return;}
        // Let the stationary input settle before sampling the independent counters.
        refresh->click();
        const auto now=counts();
        const QString labels[]={"CUDA warps","CPU warps","Reported VRAM admission denials"};
        bool match=true;
        for(size_t i=0;i<now.size();++i)match=match&&cell(table,labels[i],3)==QString::number(now[i]);
        check("real_rows",match);
        if(qEnvironmentVariableIsSet("DIAG_EXPECT_ADMISSION")){
            const auto actual=admission();
            const bool retried=qgetenv("DIAG_EXPECT_ADMISSION")=="retry";
            const QString labels[]={"Warp lease retry attempts","Warps recovered by retry","Busy lease CPU fallbacks"};
            bool valid=retried?actual[0]>=1&&actual[0]<=8&&actual[1]==1&&actual[2]==0:
                               actual[0]==0&&actual[1]==0&&actual[2]==0;
            for(size_t i=0;i<actual.size();++i)valid=valid&&cell(table,labels[i],3)==QString::number(actual[i]);
            blog(LOG_INFO,"WARPADMISSION retries=%lld recovered=%lld busy=%lld",actual[0],actual[1],actual[2]);
            check("admission_rows",valid);
        }
        const auto before=now;
        change();
        QTimer::singleShot(1400,qApp,[table,refresh,before,denied]{
            if(!dialog){finish();return;}
            refresh->click();
            const auto after=counts();
            const QString labels[]={"CUDA warps","CPU warps","Reported VRAM admission denials"};
            const size_t k=denied?2:0;
            bool ok=false;
            const auto delta=cell(table,labels[k],4).toLongLong(&ok);
            check("delta",ok&&delta>0&&after[k]>before[k]&&delta==after[k]-before[k]);
            dialog->grab().save(qEnvironmentVariable("DIAG_ROOT")+"/dashboard.png");
            finish();
        });
    });
}
void prepare(){
    auto*sceneSource=obs_frontend_get_current_scene();
    auto*scene=sceneSource?obs_scene_from_source(sceneSource):nullptr;
    auto*opts=obs_data_create();
    obs_data_set_string(opts,"file",qgetenv("DIAG_IMAGE").constData());
    input=obs_source_create("image_source","Longpipe input",opts,nullptr);
    obs_data_release(opts);
    opts=obs_data_create();
    obs_data_set_string(opts,"model_path",qgetenv("DIAG_MODEL").constData());
    obs_data_set_string(opts,"cutout_flow_model",qgetenv("DIAG_FLOW").constData());
    obs_data_set_int(opts,"cutout_model_family",2);
    obs_data_set_int(opts,"cutout_device",2);
    obs_data_set_double(opts,"matte_retention",.6);
    filter=obs_source_create("lll.sight.u2net_filter","Production Longpipe",opts,nullptr);
    obs_data_release(opts);
    check("instances",scene&&input&&filter);
    if(scene&&input&&filter){obs_source_filter_add(input,filter);item=obs_scene_add(scene,input);}
    if(sceneSource)obs_source_release(sceneSource);
    if(!item){finish();return;}
    QTimer::singleShot(3500,qApp,verify);
}
void event(enum obs_frontend_event e,void*){
    if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,prepare);
}
}
bool obs_module_load(void){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(event,nullptr);}
