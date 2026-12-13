#include <obs-module.h>
#include <obs-frontend-api.h>
#include <alsa/asoundlib.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QComboBox>
#include <QCheckBox>
#include <QAction>
#include <QTimer>
#include <QTest>
#include <QFile>
#include <QDockWidget>
#include <QPushButton>
#include <QMenu>
#include <QKeyEvent>
#include <atomic>
#include <cmath>
OBS_DECLARE_MODULE()
namespace {
std::atomic<float> peak{0};
std::atomic<unsigned> audible{0};
int failures=0;
void check(const char* name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"PAD_MIDI_ROUTE %s=%d",name,int(ok));if(!ok)++failures;}
void capture(void*,obs_source_t*,const audio_data* a,bool){
 if(auto* p=reinterpret_cast<const float*>(a->data[0]))for(unsigned i=0;i<a->frames;++i){const float v=std::abs(p[i]);if(v>.05f)++audible;if(v>peak.load())peak=v;}
}
bool choose(QComboBox* combo,const QString& label){
 if(!combo)return false;
 for(int i=0;i<combo->count();++i)if(combo->itemText(i).contains(label)){combo->setCurrentIndex(i);QMetaObject::invokeMethod(combo,"activated",Qt::DirectConnection,Q_ARG(int,i));return true;}
 return false;
}
void run(){
 auto* main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 const QString root=QString::fromLocal8Bit(qgetenv("SOURCE_PANEL_EVIDENCE"));
 snd_seq_t* seq=nullptr;int port=-1;
 if(snd_seq_open(&seq,"default",SND_SEQ_OPEN_OUTPUT,SND_SEQ_NONBLOCK)>=0){
  snd_seq_set_client_name(seq,"HyperDSP Sound Pad virtual fixture");
  port=snd_seq_create_simple_port(seq,"Test notes",SND_SEQ_PORT_CAP_READ|SND_SEQ_PORT_CAP_SUBS_READ,SND_SEQ_PORT_TYPE_MIDI_GENERIC|SND_SEQ_PORT_TYPE_APPLICATION);
 }
 auto* settings=obs_data_create();obs_data_set_string(settings,"pad_0",(root+"/fixture.wav").toUtf8().constData());
 auto* pad=obs_source_create("hyperdsp_sound_pad","MIDI Pad fixture",settings,nullptr);obs_data_release(settings);
 auto* scene=obs_frontend_get_current_scene();
 auto finish=[&]{
  if(seq)snd_seq_close(seq);
  if(pad){obs_source_remove(pad);obs_source_release(pad);}
  if(scene)obs_source_release(scene);
  QFile file(root+"/receipt");if(file.open(QIODevice::WriteOnly))file.write(failures?"FAIL\n":"PASS\n");main->close();
 };
 check("fixture",port>=0&&pad&&scene);
 if(port<0||!pad||!scene){finish();return;}
 obs_scene_add(obs_scene_from_source(scene),pad);
 auto* action=main->findChild<QAction*>("aftermarket-tools-midi");
 if(action)action->trigger();
 auto* dialog=main->findChild<QDialog*>("aftermarket-midi-control");
 check("dialog",dialog&&dialog->isVisible());
 if(!dialog){finish();return;}
 check("device",choose(dialog->findChild<QComboBox*>("midi-device"),"HyperDSP Sound Pad virtual fixture"));
 bool routed=choose(dialog->findChild<QComboBox*>("midi-instrument"),"MIDI Pad fixture");check("route_choice",routed);
 if(!routed){finish();return;}
 auto* enabled=dialog->findChild<QCheckBox*>("midi-enabled");enabled->setChecked(true);
 QTest::qWait(1400);
 auto send=[&](int ch,int note,int v){snd_seq_event_t e;snd_seq_ev_clear(&e);snd_seq_ev_set_source(&e,port);snd_seq_ev_set_subs(&e);snd_seq_ev_set_direct(&e);if(v)snd_seq_ev_set_noteon(&e,ch,note,v);else snd_seq_ev_set_noteoff(&e,ch,note,0);return snd_seq_event_output_direct(seq,&e)>=0;};
 obs_source_add_audio_capture_callback(pad,capture,nullptr);
 bool sent=send(9,36,64);QTest::qWait(250);
 check("velocity_audio",sent&&audible>=4700&&std::abs(peak.load()-.25f*64/127)<.001f);
 auto before=audible.load();
 auto openPanel=[&]{calldata_t d;calldata_init(&d);calldata_set_string(&d,"id","open_panel");bool ok=proc_handler_call(obs_source_get_proc_handler(pad),"mqr_source_action_v1",&d)&&calldata_bool(&d,"accepted");calldata_free(&d);return ok;};
 bool opened=openPanel();QTest::qWait(150);
 auto* panel=main->findChild<QDockWidget*>(QString("hyperdsp.sound_pad.")+QString::fromUtf8(obs_source_get_uuid(pad)));
 check("pad_dock",opened&&panel&&panel->isVisible());
 auto learnMenu=[&]{
  auto* b=panel?panel->findChild<QPushButton*>("hyperdspPad0"):nullptr;if(!b)return false;
  bool invoked=false;
  QTimer::singleShot(100,qApp,[&]{if(auto* menu=qobject_cast<QMenu*>(QApplication::activePopupWidget())){for(auto* a:menu->actions())if(a->text().contains("Learn MIDI note")){menu->setActiveAction(a);QKeyEvent key(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(menu,&key);invoked=true;return;}menu->close();}});
  QMetaObject::invokeMethod(b,"customContextMenuRequested",Qt::DirectConnection,Q_ARG(QPoint,QPoint(5,5)));return invoked;
 };
 auto learning=[&]{calldata_t d;calldata_init(&d);bool ok=proc_handler_call(obs_source_get_proc_handler(pad),"hyperdsp_pad_learning_v1",&d);auto index=calldata_int(&d,"pad");calldata_free(&d);return ok?index:int64_t(-2);};
 bool armedByMenu=learnMenu();check("learn_menu",armedByMenu&&learning()==0);
 if(panel)panel->hide();QTest::qWait(150);check("hide_cancels_learn",learning()==-1);
 openPanel();QTest::qWait(150);
 bool armed=learnMenu()&&learning()==0;
 send(2,61,110);QTest::qWait(250);
 auto* saved=obs_source_get_settings(pad);
 check("learn_persisted",armed&&obs_data_get_int(saved,"midi_note_0")==61&&obs_data_get_int(saved,"midi_channel_0")==3&&audible==before);obs_data_release(saved);
 auto* b=panel?panel->findChild<QPushButton*>("hyperdspPad0"):nullptr;
 check("learned_label",b&&b->text().contains("61")&&b->text().contains("Ch 3"));
 send(1,61,127);send(0,36,127);QTest::qWait(200);check("old_mapping_rejected",audible==before);
 peak=0;send(2,61,127);QTest::qWait(250);check("learned_note_audio",audible>before&&std::abs(peak.load()-.25f)<.001f);
 auto mode=[&](int m){auto* d=obs_data_create();obs_data_set_int(d,"pad_mode_0",m);obs_source_update(pad,d);obs_data_release(d);};
 mode(1);before=audible.load();send(2,61,127);QTest::qWait(40);
 auto* bank=panel?panel->findChild<QComboBox*>("hyperdspPadBank"):nullptr;
 if(bank)bank->setCurrentIndex(1);
 send(2,61,0);QTest::qWait(200);
 auto gateFrames=audible.load()-before;
 check("gate_release_other_bank",bank&&gateFrames>0&&gateFrames<4800);
 if(bank)bank->setCurrentIndex(0);
 mode(3);before=audible.load();send(2,61,127);QTest::qWait(250);
 check("loop_continues",audible.load()-before>=9600);
 enabled->setChecked(false);QTest::qWait(80);before=audible.load();QTest::qWait(150);check("disable_stops_loop",audible.load()==before);
  enabled->setChecked(false);before=audible.load();send(2,61,127);QTest::qWait(200);check("disable_stops_route",audible==before);
 obs_source_remove_audio_capture_callback(pad,capture,nullptr);
 finish();
}
void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,run);}
}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
