#include <obs-module.h>
#include <obs-frontend-api.h>
#include <alsa/asoundlib.h>
#include <QApplication>
#include <QAction>
#include <QDialog>
#include <QComboBox>
#include <QCheckBox>
#include <QListWidget>
#include <QPushButton>
#include <QMainWindow>
#include <QTimer>
#include <QPointer>
#include <algorithm>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <atomic>
#include <cmath>
OBS_DECLARE_MODULE()
static snd_seq_t *seq=nullptr;
static int port=-1,hotkeyCalls=0;
static obs_hotkey_id hotkey=OBS_INVALID_HOTKEY_ID;
static obs_source_t *chip=nullptr;
static QMainWindow *mainWindow=nullptr;
static QPointer<QDialog> dialog;
static std::atomic<unsigned> frames{0};
static std::atomic<double> energy{0};
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"MIDICHECK %s=%d",name,ok);}
static void send(int type,int channel,int num,int value){
    if(!seq||port<0)return;
    snd_seq_event_t ev;snd_seq_ev_clear(&ev);snd_seq_ev_set_source(&ev,port);snd_seq_ev_set_subs(&ev);snd_seq_ev_set_direct(&ev);
    if(type==0)snd_seq_ev_set_controller(&ev,channel,num,value);
    else if(value)snd_seq_ev_set_noteon(&ev,channel,num,value);
    else snd_seq_ev_set_noteoff(&ev,channel,num,0);
    snd_seq_event_output_direct(seq,&ev);
}
static bool openController(){
    if(snd_seq_open(&seq,"default",SND_SEQ_OPEN_OUTPUT,SND_SEQ_NONBLOCK)<0){seq=nullptr;return false;}
    snd_seq_set_client_name(seq,"Aftermarket MIDI integration fixture");
    port=snd_seq_create_simple_port(seq,"Virtual keyboard",SND_SEQ_PORT_CAP_READ|SND_SEQ_PORT_CAP_SUBS_READ,SND_SEQ_PORT_TYPE_MIDI_GENERIC|SND_SEQ_PORT_TYPE_APPLICATION);
    return port>=0;
}
static void closeController(){if(seq)snd_seq_close(seq);seq=nullptr;port=-1;}
static void capture(void*,obs_source_t*,const audio_data *audio,bool){
    auto *x=reinterpret_cast<const float*>(audio->data[0]);if(!x)return;
    double sum=0;for(unsigned i=0;i<audio->frames;++i)sum+=x[i]*x[i];
    double old=energy.load();while(!energy.compare_exchange_weak(old,old+sum)){}
    frames.fetch_add(audio->frames);
}
static double rms(){return std::sqrt(energy.load()/std::max(1u,frames.load()));}
static bool choose(QComboBox *combo,const QString &label){
    if(!combo)return false;
    for(int i=0;i<combo->count();++i)if(combo->itemText(i).contains(label)){
        combo->setCurrentIndex(i);QMetaObject::invokeMethod(combo,"activated",Qt::DirectConnection,Q_ARG(int,i));return true;
    }
    return false;
}
static bool target(const QString &label){
    auto *c=dialog?dialog->findChild<QComboBox*>("midi-target"):nullptr;
    if(!choose(c,label))return false;
    auto *b=dialog->findChild<QPushButton*>("midi-learn");if(!b)return false;b->click();return true;
}
static void finish(){
    closeController();
    if(chip){obs_source_remove_audio_capture_callback(chip,capture,nullptr);obs_source_remove(chip);obs_source_release(chip);chip=nullptr;}
    if(hotkey!=OBS_INVALID_HOTKEY_ID)obs_hotkey_unregister(hotkey);
    if(dialog)dialog->close();
    if(mainWindow)mainWindow->close();
}
static void checkRenameAfterResume(){
    auto *action=mainWindow->findChild<QAction*>("aftermarket-tools-midi");
    if(action)action->trigger();
    dialog=mainWindow->findChild<QDialog*>("aftermarket-midi-control");
    auto *selector=dialog?dialog->findChild<QComboBox*>("midi-target"):nullptr;
    if(!choose(selector,"MIDI Fixture Chip · Mute toggle")){
        blog(LOG_ERROR,"MIDI rename fixture could not select Mute before renaming");
        check("target_survives_source_rename",false);
        finish();
        return;
    }
    const QString uuid=QString::fromUtf8(obs_source_get_uuid(chip));
    obs_source_set_name(chip,"Renamed MIDI Fixture Chip");
    QTimer::singleShot(1250,qApp,[uuid]{
        auto *selected=dialog?dialog->findChild<QComboBox*>("midi-target"):nullptr;
        const auto data=selected?selected->currentData().toStringList():QStringList{};
        check("target_survives_source_rename",data.size()==3&&data[0]=="2"&&data[1]==uuid&&
              selected->currentText()=="Renamed MIDI Fixture Chip · Mute toggle");
        finish();
    });
}
static void probe(){
    mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    bool controller=openController();check("virtual_controller",controller);
    auto *settings=obs_data_create();obs_data_set_int(settings,"engine",1);obs_data_set_double(settings,"gain",.5);
    chip=obs_source_create("hyperdsp_midi_instrument","MIDI Fixture Chip",settings,nullptr);obs_data_release(settings);
    auto *current=obs_frontend_get_current_scene();auto *scene=current?obs_scene_from_source(current):nullptr;
    check("real_chip",chip&&scene);
    if(!controller||!chip||!scene){if(current)obs_source_release(current);finish();return;}
    obs_scene_add(scene,chip);obs_source_release(current);
    obs_source_add_audio_capture_callback(chip,capture,nullptr);
    hotkey=obs_hotkey_register_frontend("aftermarket_midi_probe","MIDI fixture hotkey",[](void*,obs_hotkey_id,obs_hotkey_t*,bool pressed){if(pressed)++hotkeyCalls;},nullptr);
    auto *a=mainWindow->findChild<QAction*>("aftermarket-tools-midi");
    check("menu",a&&a->isEnabled());if(!a){finish();return;}a->trigger();
    dialog=mainWindow->findChild<QDialog*>("aftermarket-midi-control");
    check("dialog",dialog&&dialog->isVisible());if(!dialog){finish();return;}
    check("discover",choose(dialog->findChild<QComboBox*>("midi-device"),"Aftermarket MIDI integration fixture"));
    check("route_choice",choose(dialog->findChild<QComboBox*>("midi-instrument"),"MIDI Fixture Chip"));
    dialog->findChild<QCheckBox*>("midi-enabled")->setChecked(true);
    QTimer::singleShot(1250,qApp,[]{
        energy=0;frames=0;send(1,0,69,110);
        QTimer::singleShot(400,qApp,[]{
            check("real_chip_audio",frames>0&&rms()>.005);
            send(1,0,69,0);
            check("learn_volume",target("MIDI Fixture Chip · Volume"));send(0,0,7,15);
            QTimer::singleShot(200,qApp,[]{
                check("learn_no_mutation",std::abs(obs_source_get_volume(chip)-1.f)<.001);
                auto *l=dialog->findChild<QListWidget*>("midi-mappings");check("saved_mapping",l&&l->count()==1);
                send(0,0,7,50);
                QTimer::singleShot(200,qApp,[]{
                    float v=obs_source_get_volume(chip);check("native_volume",v>0&&v<.9);
                    check("learn_mute",target("MIDI Fixture Chip · Mute toggle"));send(1,0,40,100);
                    QTimer::singleShot(200,qApp,[]{
                        check("learn_mute_no_action",!obs_source_muted(chip));send(1,0,40,100);send(1,0,40,0);send(1,0,40,100);send(1,0,40,100);
                        QTimer::singleShot(200,qApp,[]{
                            check("native_mute_edge",obs_source_muted(chip));send(1,0,40,0);send(1,0,40,100);send(1,0,40,0);
                            QTimer::singleShot(200,qApp,[]{
                            check("unmuted",!obs_source_muted(chip));
                            check("learn_hotkey",target("MIDI fixture hotkey"));send(1,0,41,100);
                            QTimer::singleShot(200,qApp,[]{
                                check("learn_hotkey_no_action",hotkeyCalls==0);
                                send(1,0,41,0);send(1,0,41,100);send(1,0,41,100);send(1,0,41,0);
                                QTimer::singleShot(200,qApp,[]{
                                    check("native_hotkey",hotkeyCalls==1);obs_source_set_volume(chip,1);
                                    energy=0;frames=0;send(1,0,69,110);
                                    QTimer::singleShot(250,qApp,[]{
                                        check("held_before_unplug",rms()>.005);
                                        closeController();
                                        QTimer::singleShot(1400,qApp,[]{
                                            energy=0;frames=0;
                                            QTimer::singleShot(250,qApp,[]{
                                                check("disconnect_panic",frames>0&&rms()<.001);
                                                check("replug",openController());
                                                QTimer::singleShot(1400,qApp,[]{
                                                    energy=0;frames=0;send(1,0,72,100);
                                                    QTimer::singleShot(350,qApp,[]{
                                                        check("reconnect_audio",frames>0&&rms()>.005);
                                                        send(1,0,72,0);
                                                        auto *l=dialog->findChild<QListWidget*>("midi-mappings");check("three_mappings",l&&l->count()==3);
                                                        // Emergency restore must stop a held instrument
                                                        // and all OBS action dispatch, not just hide UI.
                                                        send(1,0,76,110);
                                                        QTimer::singleShot(200,qApp,[]{
                                                            auto *a=mainWindow->findChild<QAction*>("aftermarket-tools-emergency");
                                                            check("emergency_available",a&&a->isEnabled());
                                                            if(a)a->trigger();
                                                            QTimer::singleShot(500,qApp,[]{
                                                                energy=0;frames=0;send(1,0,41,110);send(1,0,77,110);
                                                                QTimer::singleShot(250,qApp,[]{
                                                                    check("safe_mode_panic",frames>0&&rms()<.001);
                                                                    check("safe_mode_no_hotkey",hotkeyCalls==1);
                                                                    auto *resume=mainWindow->findChild<QAction*>("aftermarket-tools-resume");
                                                                    check("resume_available",resume&&resume->isVisible()&&resume->isEnabled());
                                                                    if(resume)resume->trigger();
                                                                    QTimer::singleShot(1400,qApp,[]{
                                                                        energy=0;frames=0;send(1,0,78,100);
                                                                        QTimer::singleShot(350,qApp,[]{
                                                                            check("resume_audio",frames>0&&rms()>.005);
                                                                            send(1,0,78,0);
                                                                            checkRenameAfterResume();
                                                                        });
                                                                    });
                                                                });
                                                            });
                                                        });
                                                    });
                                                });
                                            });
                                        });
                                    });
                                });
                            });
                            });
                        });
                    });
                });
            });
        });
    });
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,probe);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);closeController();}
