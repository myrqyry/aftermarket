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
#include <atomic>
#include <thread>
#include <chrono>
OBS_DECLARE_MODULE()
namespace {
using namespace std::chrono_literals;
obs_source_t *source=nullptr,*filter=nullptr;
obs_sceneitem_t* item=nullptr;
QPointer<QDialog> dialog;
std::atomic<bool> stop{false},gap{false};
std::thread audio;
int attempts=0;
long long baseline=0;
bool streaming(){return qEnvironmentVariableIsSet("DIAG_RVC_STREAMING");}
const char* statusProc(){return streaming()?"sound_rvc_streaming_v1":"sound_rvc_native_v1";}
const char* pipelineProc(){return streaming()?"sound_rvc_streaming_pipeline_faults_v1":"sound_rvc_pipeline_faults_v1";}
const char* recoveryProc(){return streaming()?"sound_rvc_streaming_recovery_v1":"sound_rvc_recovery_v1";}
void check(const char*k,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"RVCDIAG %s=%d",k,ok);}
QString status(){calldata_t c{};proc_handler_call(obs_source_get_proc_handler(filter),statusProc(),&c);auto v=QString::fromUtf8(calldata_string(&c,"status"));calldata_free(&c);return v;}
long long number(const char*proc,const char*field){calldata_t c{};long long n=-1;if(proc_handler_call(obs_source_get_proc_handler(filter),proc,&c))calldata_get_int(&c,field,&n);calldata_free(&c);return n;}
long long gaps(){return number(pipelineProc(),"timestamp_gaps");}
long long hops(){return number(statusProc(),"hops");}
void finish(){stop=true;if(audio.joinable())audio.join();if(dialog)dialog->close();if(source)obs_source_set_audio_active(source,false);if(item)obs_sceneitem_remove(item);if(source&&filter)obs_source_filter_remove(source,filter);if(filter)obs_source_release(filter);if(source)obs_source_release(source);source=filter=nullptr;item=nullptr;obs_wait_for_destroy_queue();static_cast<QWidget*>(obs_frontend_get_main_window())->close();}
QTableWidget* table(){return dialog?dialog->findChild<QTableWidget*>("aftermarket-diagnostics-table"):nullptr;}
int row(const QString& metric){auto*t=table();for(int r=0;t&&r<t->rowCount();++r)if(t->item(r,1)&&t->item(r,2)&&t->item(r,1)->text()=="Actual RVC"&&t->item(r,2)->text()==metric)return r;return -1;}
QString cell(const QString& metric,int col){auto*t=table();auto r=row(metric);return t&&r>=0&&t->item(r,col)?t->item(r,col)->text():QString{};}
bool refresh(){auto*b=dialog?dialog->findChild<QPushButton*>("aftermarket-diagnostics-refresh"):nullptr;if(!b)return false;b->click();return true;}
void stream(){uint64_t sent=0,start=os_gettime_ns();auto wall=std::chrono::steady_clock::now();while(!stop){if(gap.exchange(false)){std::this_thread::sleep_for(200ms);wall+=200ms;start+=200000000;}std::array<float,480>l{},r{};for(size_t i=0;i<480;++i){l[i]=.15f*std::sin(6.28318530718*220*(sent+i)/48000.);r[i]=l[i]*.5f;}obs_source_audio a{};a.data[0]=reinterpret_cast<uint8_t*>(l.data());a.data[1]=reinterpret_cast<uint8_t*>(r.data());a.frames=480;a.speakers=SPEAKERS_STEREO;a.format=AUDIO_FORMAT_FLOAT_PLANAR;a.samples_per_sec=48000;a.timestamp=start+sent*1000000000/48000;obs_source_output_audio(source,&a);sent+=480;std::this_thread::sleep_until(wall+std::chrono::nanoseconds(sent*1000000000/48000));}}
void recovered(){bool ready=status()=="ready"&&gaps()==1&&hops()>baseline+5&&number(recoveryProc(),"automatic_retries")==1;if(!ready&&++attempts<150){QTimer::singleShot(100,qApp,recovered);return;}check("producer_recovered",ready);bool refreshed=refresh();check("history_ready",refreshed&&cell("Processed hops",5).startsWith("ready")&&cell("Processed hops",5).contains("Last pipeline fault: Timestamp discontinuity"));check("counter_delta",cell("Timestamp gaps",3)=="1"&&cell("Timestamp gaps",4)=="+1");check("no_queue_faults",cell("Wet underruns",3)=="0"&&cell("Input overflows",3)=="0"&&cell("Wet overflows",3)=="0");auto*b=dialog?dialog->findChild<QPushButton*>("aftermarket-diagnostics-retry"):nullptr;if(table()&&row("Processed hops")>=0)table()->selectRow(row("Processed hops"));check("healthy_retry_disabled",b&&!b->isEnabled());if(dialog)dialog->grab().save(qEnvironmentVariable("DIAG_ROOT")+"/dashboard.png");finish();}
void openDashboard(){auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());auto*a=m->findChild<QAction*>("aftermarket-tools-diagnostics");check("action",a&&a->isEnabled());if(!a){finish();return;}a->trigger();QTimer::singleShot(200,qApp,[m]{dialog=m->findChild<QDialog*>("aftermarket-diagnostics-dashboard");bool ok=dialog&&table()&&refresh();check("dashboard",ok);if(!ok){finish();return;}check("initial_history",cell("Timestamp gaps",3)=="0"&&cell("Processed hops",5).contains("No recorded pipeline fault")&&cell("Processed hops",5).contains(streaming()?"450 ms configured delay":"1500 ms configured delay"));baseline=hops();gap=true;attempts=0;QTimer::singleShot(200,qApp,recovered);});}
void waitLive(){bool ready=status()=="ready"&&hops()>5;if(!ready&&++attempts<150){QTimer::singleShot(100,qApp,waitLive);return;}check("producer_live",ready);if(!ready){finish();return;}openDashboard();}
const char*name(void*){return "RVC diagnostics audio fixture";}void*create(obs_data_t*,obs_source_t*s){return s;}void destroy(void*){}
void prepare(){auto*ss=obs_frontend_get_current_scene();auto*scene=ss?obs_scene_from_source(ss):nullptr;source=obs_source_create("rvc_diagnostics_audio_fixture","RVC fixture",nullptr,nullptr);auto*d=obs_data_create();obs_data_set_string(d,"helper",qgetenv("DIAG_RVC_HELPER").constData());obs_data_set_string(d,"library",qgetenv("DIAG_RVC_LIBRARY").constData());obs_data_set_string(d,"model",qgetenv("DIAG_RVC_MODEL").constData());filter=obs_source_create(streaming()?"lll.sound.stts_rvc_streaming_filter":"lll.sound.stts_rvc_filter","Actual RVC",d,nullptr);obs_data_release(d);bool ok=scene&&source&&filter;check("instances",ok);if(ok){obs_source_filter_add(source,filter);item=obs_scene_add(scene,source);obs_source_set_audio_mixers(source,1);obs_source_set_audio_active(source,true);}if(ss)obs_source_release(ss);if(!ok){finish();return;}audio=std::thread(stream);attempts=0;waitLive();}
void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,prepare);}
}
bool obs_module_load(void){obs_source_info i{};i.id="rvc_diagnostics_audio_fixture";i.type=OBS_SOURCE_TYPE_INPUT;i.output_flags=OBS_SOURCE_AUDIO;i.get_name=name;i.create=create;i.destroy=destroy;obs_register_source(&i);obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(event,nullptr);stop=true;if(audio.joinable())audio.join();}
