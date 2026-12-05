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
#include <filesystem>
#include <array>
OBS_DECLARE_MODULE()
namespace {
std::array<obs_source_t*,2> sources{},filters{};
obs_sceneitem_t* imageItem=nullptr;
QPointer<QDialog> dialog;
int attempts=0;
void check(const char*key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"INFERDIAG %s=%d",key,ok);}
void finish(){
 if(dialog)dialog->close();
 if(imageItem)obs_sceneitem_remove(imageItem);
 for(int i=0;i<2;++i){if(sources[i]&&filters[i])obs_source_filter_remove(sources[i],filters[i]);if(filters[i])obs_source_release(filters[i]);if(sources[i])obs_source_release(sources[i]);}
 filters={};sources={};imageItem=nullptr;
 static_cast<QWidget*>(obs_frontend_get_main_window())->close();
}
const char* audioName(void*){return "Recovery audio fixture";}
void* audioCreate(obs_data_t*,obs_source_t*s){return s;}
void audioDestroy(void*){}
bool recoverable(obs_source_t*s){calldata_t c{};calldata_set_bool(&c,"execute",false);calldata_set_int(&c,"revision",0);calldata_set_bool(&c,"confirm",false);bool ok=proc_handler_call(obs_source_get_proc_handler(s),"mqr_inference_recovery_v1",&c)&&calldata_bool(&c,"available");calldata_free(&c);return ok;}
int row(QTableWidget*t,const QString&name,const QString&metric){for(int i=0;t&&i<t->rowCount();++i)if(t->item(i,1)&&t->item(i,2)&&t->item(i,1)->text()==name&&t->item(i,2)->text()==metric)return i;return -1;}
QString cell(QTableWidget*t,int r,int c){return t&&r>=0&&t->item(r,c)?t->item(r,c)->text():QString{};}
void verifyRecovered(){
 if(!dialog){check("dialog_alive",false);finish();return;}
 auto*t=dialog->findChild<QTableWidget*>("aftermarket-diagnostics-table");auto*refresh=dialog->findChild<QPushButton*>("aftermarket-diagnostics-refresh");auto*retry=dialog->findChild<QPushButton*>("aftermarket-diagnostics-retry");
 if(!t||!refresh||!retry){check("controls",false);finish();return;}
 refresh->click();const auto tr=row(t,"Actual tracker","Model successes"),dr=row(t,"Actual DDSP","Processed hops");
 bool tracked=cell(t,tr,5).contains("MediaPipe CPU")&&cell(t,tr,3).toLongLong()>0;
 bool ready=cell(t,dr,5).startsWith("ready");
 if((!tracked||!ready)&&++attempts<80){QTimer::singleShot(200,qApp,verifyRecovered);return;}
 check("actual_tracking_recovered",tracked);check("actual_ddsp_ready",ready);
 t->selectRow(dr);check("healthy_retry_disabled",!retry->isEnabled());
 dialog->grab().save(qEnvironmentVariable("DIAG_ROOT")+"/inference-recovery-dashboard.png");
 finish();
}
void waitFailed(){
 if((!recoverable(filters[0])||!recoverable(filters[1]))&&++attempts<60){QTimer::singleShot(100,qApp,waitFailed);return;}
 bool failed=recoverable(filters[0])&&recoverable(filters[1]);check("real_failed_producers",failed);
 auto*main=static_cast<QMainWindow*>(obs_frontend_get_main_window());auto*act=main->findChild<QAction*>("aftermarket-tools-diagnostics");
 if(!failed||!act){check("dashboard_action",false);finish();return;}act->trigger();
 QTimer::singleShot(200,qApp,[main]{
  dialog=main->findChild<QDialog*>("aftermarket-diagnostics-dashboard");auto*t=dialog?dialog->findChild<QTableWidget*>("aftermarket-diagnostics-table"):nullptr;
  auto*retry=dialog?dialog->findChild<QPushButton*>("aftermarket-diagnostics-retry"):nullptr;auto*refresh=dialog?dialog->findChild<QPushButton*>("aftermarket-diagnostics-refresh"):nullptr;
  const int tr=row(t,"Actual tracker","Model successes"),dr=row(t,"Actual DDSP","Processed hops");
  bool visible=retry&&refresh&&tr>=0&&dr>=0&&cell(t,tr,5).contains("failed")&&cell(t,dr,5).startsWith("error");check("actual_failed_rows",visible);
  if(!visible){finish();return;}
  std::error_code ec;auto root=std::filesystem::path(qgetenv("DIAG_ROOT").constData());
  std::filesystem::create_symlink(qgetenv("DIAG_FACE_MODEL").constData(),root/"face.task",ec);bool repaired=!ec;
  ec.clear();std::filesystem::create_directory_symlink(qgetenv("DIAG_DDSP_MODELS").constData(),root/"ddsp-models",ec);repaired=repaired&&!ec;check("fixture_repaired",repaired);
  if(!repaired){finish();return;}
  t->selectRow(tr);bool trackButton=retry->isEnabled();if(trackButton)retry->click();check("tracker_retry_button",trackButton);
  refresh->click();const int current=row(t,"Actual DDSP","Processed hops");t->selectRow(current);bool audioButton=retry->isEnabled();if(audioButton)retry->click();check("ddsp_retry_button",audioButton);
  attempts=0;QTimer::singleShot(200,qApp,verifyRecovered);
 });
}
void prepare(){
 auto* sceneSource=obs_frontend_get_current_scene();auto* scene=sceneSource?obs_scene_from_source(sceneSource):nullptr;
 auto*opts=obs_data_create();obs_data_set_string(opts,"file",qgetenv("DIAG_FACE").constData());sources[0]=obs_source_create("image_source","Recovery image",opts,nullptr);obs_data_release(opts);
 opts=obs_data_create();obs_data_set_string(opts,"tracking_mode","face");obs_data_set_string(opts,"face_model_path",qPrintable(qEnvironmentVariable("DIAG_ROOT")+"/face.task"));obs_data_set_string(opts,"face_mediapipe_runtime",qgetenv("DIAG_MP_RUNTIME").constData());obs_data_set_bool(opts,"face_draw_overlay",true);filters[0]=obs_source_create("lll.sight.unified_tracking_filter","Actual tracker",opts,nullptr);obs_data_release(opts);
 sources[1]=obs_source_create("inference_recovery_audio_fixture","Recovery audio",nullptr,nullptr);opts=obs_data_create();obs_data_set_string(opts,"runtime",qgetenv("DIAG_DDSP_LIBRARY").constData());obs_data_set_string(opts,"models",qPrintable(qEnvironmentVariable("DIAG_ROOT")+"/ddsp-models"));filters[1]=obs_source_create("lll.sound.ddsp_filter","Actual DDSP",opts,nullptr);obs_data_release(opts);
 bool ok=scene&&sources[0]&&sources[1]&&filters[0]&&filters[1];check("real_instances",ok);
 if(ok){for(int i=0;i<2;++i)obs_source_filter_add(sources[i],filters[i]);imageItem=obs_scene_add(scene,sources[0]);}
 if(sceneSource)obs_source_release(sceneSource);if(!ok){finish();return;}attempts=0;waitFailed();
}
void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,prepare);}
}
bool obs_module_load(void){obs_source_info i{};i.id="inference_recovery_audio_fixture";i.type=OBS_SOURCE_TYPE_INPUT;i.output_flags=OBS_SOURCE_AUDIO;i.get_name=audioName;i.create=audioCreate;i.destroy=audioDestroy;obs_register_source(&i);obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(event,nullptr);}
