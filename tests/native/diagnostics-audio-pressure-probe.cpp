#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/platform.h>
#include <QApplication>
#include <QMainWindow>
#include <QAction>
#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QTimer>
#include <QPointer>
#include <array>
#include <cmath>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/syscall.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>
OBS_DECLARE_MODULE()
namespace {
obs_source_t *image=nullptr,*cutout=nullptr,*audio=nullptr,*codec=nullptr;
obs_sceneitem_t *imageItem=nullptr,*audioItem=nullptr;
QPointer<QDialog> dialog;
int pressureFd=-1,attempts=0;
long long baseline=-1,held=-1,completed=-1;
uint64_t sent=0,start=0;
void check(const char*k,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"PRESSDIAG %s=%d",k,ok);}
long long number(obs_source_t*s,const char*proc,const char*field){
    calldata_t c{};long long n=-1;
    if(s&&proc_handler_call(obs_source_get_proc_handler(s),proc,&c))calldata_get_int(&c,field,&n);
    calldata_free(&c);return n;
}
QString string(obs_source_t*s,const char*proc,const char*field){
    calldata_t c{};const char*value=nullptr;
    if(s&&proc_handler_call(obs_source_get_proc_handler(s),proc,&c))calldata_get_string(&c,field,&value);
    auto result=QString::fromUtf8(value?value:"");calldata_free(&c);return result;
}
long long skips(){return number(cutout,"sight_longpipe_audio_pressure_v1","skips");}
long long successes(){return number(cutout,"sight_inference_status_v1","successes");}
QString codecStatus(){return string(codec,"sound_dac44_native_v1","status");}
QString fault(){return string(codec,"sound_dac44_transport_failure_v1","reason");}
QString cell(QTableWidget*t,const QString&name,const QString&metric,int col){
    for(int r=0;t&&r<t->rowCount();++r)
        if(t->item(r,1)&&t->item(r,2)&&t->item(r,col)&&t->item(r,1)->text()==name&&t->item(r,2)->text()==metric)
            return t->item(r,col)->text();
    return {};
}
QTableWidget* table(){return dialog?dialog->findChild<QTableWidget*>("aftermarket-diagnostics-table"):nullptr;}
bool refresh(){auto*b=dialog?dialog->findChild<QPushButton*>("aftermarket-diagnostics-refresh"):nullptr;if(!b)return false;b->click();return true;}
void finish(){
    if(pressureFd>=0){close(pressureFd);pressureFd=-1;}
    if(dialog)dialog->close();
    if(imageItem)obs_sceneitem_remove(imageItem);
    if(audioItem)obs_sceneitem_remove(audioItem);
    if(image&&cutout)obs_source_filter_remove(image,cutout);
    if(audio&&codec)obs_source_filter_remove(audio,codec);
    for(auto*s:{cutout,codec,image,audio})if(s)obs_source_release(s);
    cutout=codec=image=audio=nullptr;imageItem=audioItem=nullptr;
    static_cast<QWidget*>(obs_frontend_get_main_window())->close();
}
void verifyReleased(){
    const bool resumed=successes()>completed&&skips()==held;
    check("cadence_resumed",resumed);
    check("stable_skip_delta",refresh()&&cell(table(),"Actual Longpipe","Audio pressure skips",4)=="0");
    if(dialog)dialog->grab().save(qEnvironmentVariable("DIAG_ROOT")+"/dashboard.png");
    finish();
}
void verifyHeld(){
    held=skips();completed=successes();
    const auto expected=held-baseline;
    // Producer may still be advancing; take two independent bounded samples.
    const bool refreshed=refresh();
    bool countOk=false,deltaOk=false;
    auto count=cell(table(),"Actual Longpipe","Audio pressure skips",3).toLongLong(&countOk);
    auto delta=cell(table(),"Actual Longpipe","Audio pressure skips",4).toLongLong(&deltaOk);
    check("actual_pressure_events",expected>0&&completed>0);
    check("pressure_rows",refreshed&&countOk&&deltaOk&&delta>0&&count>=held&&count<=skips()&&delta==count-baseline);
    close(pressureFd);pressureFd=-1;
    // An in-progress observation may already have committed one skip.
    QTimer::singleShot(350,qApp,[]{held=skips();completed=successes();refresh();QTimer::singleShot(1200,qApp,verifyReleased);});
}
void openDashboard(){
    auto*main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    auto*act=main->findChild<QAction*>("aftermarket-tools-diagnostics");
    check("action",act&&act->isEnabled());
    if(!act){finish();return;}act->trigger();
    QTimer::singleShot(200,qApp,[main]{
        dialog=main->findChild<QDialog*>("aftermarket-diagnostics-dashboard");
        check("dashboard",dialog&&table()&&refresh());
        if(!dialog||!table()){finish();return;}
        const auto status=cell(table(),"Actual DAC44","Processed hops",5);
        const bool faultRows=status.startsWith("error")&&status.contains("Last transport failure: Peer closed")&&status.contains("request header")&&status.contains("revision");
        check("real_transport_history",faultRows);
        bool counters=true;
        const char*keys[]={"input_overflows","wet_underruns","wet_overflows","timestamp_gaps"};
        const char*labels[]={"Input overflows","Wet underruns","Wet overflows","Timestamp gaps"};
        for(int i=0;i<4;++i){const auto n=number(codec,"sound_dac44_pipeline_faults_v1",keys[i]);counters=counters&&n>=0&&cell(table(),"Actual DAC44",labels[i],3)==QString::number(n);}
        check("real_pipeline_rows",counters);
        baseline=skips();
        pressureFd=open(qPrintable(qEnvironmentVariable("LLL_GPU_INIT_LOCK_DIR")+"/lll-gpu-audio-pressure-v1.lock"),O_CREAT|O_RDWR|O_CLOEXEC,0600);
        bool heldOk=pressureFd>=0&&flock(pressureFd,LOCK_EX|LOCK_NB)==0&&baseline>=0;
        check("pressure_fixture",heldOk);
        if(!heldOk){finish();return;}
        QTimer::singleShot(2400,qApp,verifyHeld);
    });
}
void feed(){
    // Feed only after confirmed child exit: no GPU inference deadline race.
    std::array<float,480> l{},r{};
    for(size_t i=0;i<l.size();++i)l[i]=r[i]=.1f*std::sin(6.28318530718*220*(sent+i)/48000.);
    obs_source_audio a{};a.data[0]=reinterpret_cast<uint8_t*>(l.data());a.data[1]=reinterpret_cast<uint8_t*>(r.data());a.frames=480;
    a.speakers=SPEAKERS_STEREO;a.format=AUDIO_FORMAT_FLOAT_PLANAR;a.samples_per_sec=48000;
    a.timestamp=start+sent*1000000000/48000;sent+=480;obs_source_output_audio(audio,&a);
    if(codecStatus()=="error"&&fault()=="peer_closed"){
        check("actual_peer_fault",true);openDashboard();return;
    }
    if(sent>=48000){check("actual_peer_fault",false);finish();return;}
    QTimer::singleShot(10,qApp,feed);
}
void waitReady(){
    const bool ready=codecStatus()=="ready"&&successes()>0;
    if(!ready&&codecStatus()!="error"&&++attempts<150){QTimer::singleShot(150,qApp,waitReady);return;}
    check("actual_models_ready",ready);
    if(!ready){finish();return;}
    const auto pid=number(codec,"sound_dac44_worker_v1","pid");
    int fd=-1;
#ifdef SYS_pidfd_open
    if(pid>0)fd=int(syscall(SYS_pidfd_open,pid,0));
#endif
    bool exited=fd>=0&&kill(pid,SIGKILL)==0;
    if(fd>=0){pollfd p{fd,POLLIN,0};exited=exited&&poll(&p,1,1000)==1&&(p.revents&POLLIN);close(fd);}
    check("confirmed_child_exit",exited);
    if(!exited){finish();return;}
    start=os_gettime_ns();feed();
}
const char* audioName(void*){return "DAC44 diagnostic audio fixture";}
void* audioCreate(obs_data_t*,obs_source_t*s){return s;}
void audioDestroy(void*){}
void prepare(){
    auto*sceneSource=obs_frontend_get_current_scene();auto*scene=sceneSource?obs_scene_from_source(sceneSource):nullptr;
    auto*d=obs_data_create();obs_data_set_string(d,"file",qgetenv("DIAG_IMAGE").constData());image=obs_source_create("image_source","Pressure image",d,nullptr);obs_data_release(d);
    d=obs_data_create();obs_data_set_string(d,"model_path",qgetenv("DIAG_MODEL").constData());obs_data_set_string(d,"cutout_flow_model",qgetenv("DIAG_FLOW").constData());obs_data_set_int(d,"cutout_model_family",2);obs_data_set_int(d,"cutout_device",2);obs_data_set_double(d,"matte_retention",.6);
    cutout=obs_source_create("lll.sight.u2net_filter","Actual Longpipe",d,nullptr);obs_data_release(d);
    audio=obs_source_create("pressure_audio_fixture","Pressure audio",nullptr,nullptr);
    d=obs_data_create();obs_data_set_string(d,"helper",qgetenv("DIAG_DAC_HELPER").constData());obs_data_set_string(d,"model",qgetenv("DIAG_DAC_MODELS").constData());obs_data_set_int(d,"idle_seconds",0);
    codec=obs_source_create("lll.sound.dac44_filter","Actual DAC44",d,nullptr);obs_data_release(d);
    bool ok=scene&&image&&cutout&&audio&&codec;
    check("instances",ok);
    if(ok){obs_source_filter_add(image,cutout);obs_source_filter_add(audio,codec);imageItem=obs_scene_add(scene,image);audioItem=obs_scene_add(scene,audio);}
    if(sceneSource)obs_source_release(sceneSource);
    if(!ok){finish();return;}waitReady();
}
void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,prepare);}
}
bool obs_module_load(void){
    obs_source_info i{};i.id="pressure_audio_fixture";i.type=OBS_SOURCE_TYPE_INPUT;i.output_flags=OBS_SOURCE_AUDIO;i.get_name=audioName;i.create=audioCreate;i.destroy=audioDestroy;obs_register_source(&i);
    obs_frontend_add_event_callback(event,nullptr);return true;
}
void obs_module_unload(void){obs_frontend_remove_event_callback(event,nullptr);}
