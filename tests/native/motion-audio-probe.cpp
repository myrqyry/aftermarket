#include "../../src/obs-audio.h"
#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QAbstractButton>
#include <QPointer>
#include <QTimer>
#include <memory>
OBS_DECLARE_MODULE()
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"MOTIONAUDIO %s=%d",name,ok);}
static const char *audioName(void*){return "Motion audio fixture";}
static void *audioCreate(obs_data_t*,obs_source_t *source){return source;}
static void audioDestroy(void*){}
static void probe(){
 auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *scene=obs_frontend_get_current_scene();auto *source=obs_source_create("am_motion_audio","Motion audio fixture",nullptr,nullptr);
 if(scene&&source)obs_scene_add(obs_scene_from_source(scene),source);
 if(scene)obs_source_release(scene);
 QTimer::singleShot(900,qApp,[main,source]{
  QPointer<QWidget> widget;for(auto *w:main->findChildren<QAbstractButton*>())if(w->inherits("VolumeName")&&w->text()=="Motion audio fixture"){widget=w;break;}
  check("fixture",source&&widget);
  if(!source||!widget){if(source)obs_source_release(source);main->close();return;}
  auto adapter=std::make_shared<augment::ObsAudio>();
  check("first_frame_deferred",!adapter->sample(widget).has_value());
  QTimer::singleShot(240,qApp,[main,source,widget,adapter]{
   auto reading=widget?adapter->sample(widget):std::optional<augment::MeterReading>{};
   check("cached_reading_ready",reading&&!reading->muted);
   obs_source_set_muted(source,true);
   reading=widget?adapter->sample(widget):std::optional<augment::MeterReading>{};
   check("frame_reads_cached_state",reading&&!reading->muted);
   QTimer::singleShot(240,qApp,[main,source,widget,adapter]{
    auto reading=widget?adapter->sample(widget):std::optional<augment::MeterReading>{};
    check("mute_reconciled",reading&&reading->muted);
    adapter->clear();check("clear_defers_new_probe",widget&&!adapter->sample(widget).has_value());adapter->clear();
    QWidget *channel=widget;
    while(channel&&!channel->inherits("VolControl")&&!channel->inherits("VolumeControl"))channel=channel->parentWidget();
    check("identity_fixture",channel!=nullptr);
    if(!channel){obs_source_remove(source);obs_source_release(source);main->close();return;}
    channel->setProperty("aftermarket-identity-managed",true);
    channel->setProperty("aftermarket-source-uuid",QString::fromUtf8(obs_source_get_uuid(source)));
    channel->setProperty("aftermarket-source-name",QString::fromUtf8(obs_source_get_name(source)));
    check("uuid_deferred",!adapter->sample(widget).has_value());
    QPointer<QWidget> safeChannel=channel;
    QTimer::singleShot(240,qApp,[main,source,widget,safeChannel,adapter]{
     auto reading=widget?adapter->sample(widget):std::optional<augment::MeterReading>{};
     check("uuid_reading",reading&&reading->muted);
     if(safeChannel)safeChannel->setProperty("aftermarket-source-name","stale title");
     check("stale_label_blocked",widget&&!adapter->sample(widget).has_value());
     if(safeChannel)safeChannel->setProperty("aftermarket-source-uuid",QString{});
     check("unresolved_no_fallback",widget&&!adapter->sample(widget).has_value());
     adapter->clear();obs_source_remove(source);obs_source_release(source);main->close();
    });
   });
  });
 });
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1500,qApp,probe);}
bool obs_module_load(){obs_source_info info{};info.id="am_motion_audio";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;info.get_name=audioName;info.create=audioCreate;info.destroy=audioDestroy;obs_register_source(&info);obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
