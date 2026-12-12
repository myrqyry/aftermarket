#include "obs-routing.h"
#include <obs.h>
#include <obs.hpp>
#include <obs-frontend-api.h>
#include <util/config-file.h>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <limits>
#include <atomic>
#include <QSet>
#include <algorithm>
#include <cstring>
#include <cmath>

namespace augment {
namespace {
bool isAudioSource(obs_source_t *source) {
    return source && (obs_source_get_output_flags(source)&OBS_SOURCE_AUDIO) &&
           obs_source_get_type(source)!=OBS_SOURCE_TYPE_FILTER;
}
obs_source_t *sourceById(const QString &id) {
    if(id.isEmpty())return nullptr;
    const auto bytes=id.toUtf8();
    return obs_get_source_by_uuid(bytes.constData()); // owned ref
}
std::atomic<quint64> routeGeneration{1};
bool watchingRoutes=false; // GUI thread only
QSet<obs_weak_source_t*> watchedRoutes;
constexpr const char *globalRouteSignals[]={"source_create","source_destroy","source_remove","source_rename","source_audio_activate","source_audio_deactivate","source_filter_add","source_filter_remove"};
constexpr const char *localRouteSignals[]={"audio_mixers","audio_monitoring","audio_balance","audio_sync","mute","enable","update","audio_activate","audio_deactivate","filter_add","filter_remove"};
void routeChanged(void*,calldata_t*){routeGeneration.fetch_add(1,std::memory_order_relaxed);}
void disconnectRoute(obs_weak_source_t *weak){
    if(auto *source=obs_weak_source_get_source(weak)){
        for(const auto *signal:localRouteSignals)signal_handler_disconnect(obs_source_get_signal_handler(source),signal,routeChanged,nullptr);
        obs_source_release(source);
    }
    obs_weak_source_release(weak);
}
void syncRouteWatch(const QList<OBSSource> &sources){
    if(!watchingRoutes)return;
    QSet<obs_weak_source_t*> next;
    for(const auto &source:sources){
        auto *weak=obs_source_get_weak_source(source);
        if(!weak)continue;
        if(next.contains(weak)){obs_weak_source_release(weak);continue;}
        next.insert(weak);
        if(!watchedRoutes.contains(weak)){
            for(const auto *signal:localRouteSignals)signal_handler_connect(obs_source_get_signal_handler(source),signal,routeChanged,nullptr);
        }else obs_weak_source_release(weak); // reuse existing owned weak ref
    }
    for(auto *weak:watchedRoutes)if(!next.contains(weak))disconnectRoute(weak);
    watchedRoutes=std::move(next);
}
bool historyEnabled=false; // GUI thread, activated only after frontend loading
QString collection(){
    if(!historyEnabled)return {};
    auto *cfg=obs_frontend_get_user_config();
    auto *token=cfg?config_get_string(cfg,"Basic","SceneCollectionFile"):nullptr;
    return token?QString::fromUtf8(token):QString{};
}
enum class RouteKind { TrackMask, Monitor };
bool validSource(obs_source_t *source){
    return isAudioSource(source)&&!obs_source_removed(source)&&!obs_obj_is_private(source);
}
uint32_t routeValue(obs_source_t *source,RouteKind kind){
    if(kind==RouteKind::TrackMask)return obs_source_get_audio_mixers(source);
#if LIBOBS_API_MAJOR_VER >= 33
    return obs_source_get_monitoring_enabled(source)?2:0;
#else
    return static_cast<uint32_t>(obs_source_get_monitoring_type(source));
#endif
}
bool validValue(RouteKind kind,uint32_t value){
    return kind==RouteKind::TrackMask||(value<=2&&(value!=1||ObsRouting::monitorOnlyAvailable()));
}
bool writeRoute(obs_source_t *source,RouteKind kind,uint32_t expected,uint32_t desired){
    if(!validSource(source)||!validValue(kind,desired)||routeValue(source,kind)!=expected)return false;
    if(expected==desired)return true;
    if(kind==RouteKind::TrackMask)obs_source_set_audio_mixers(source,desired);
    else{
#if LIBOBS_API_MAJOR_VER >= 33
        obs_source_set_monitoring_enabled(source,desired!=0);
#else
        obs_source_set_monitoring_type(source,static_cast<obs_monitoring_type>(desired));
#endif
    }
    return routeValue(source,kind)==desired;
}
bool maskValue(const QJsonValue &value,uint32_t &out){
    const auto n=value.toDouble(-1);
    if(!value.isDouble()||!std::isfinite(n)||n<0||n>std::numeric_limits<uint32_t>::max()||std::floor(n)!=n)return false;
    out=static_cast<uint32_t>(n);return true;
}
void replayRoute(const char *data){
    const auto payload=QJsonDocument::fromJson(QByteArray(data?data:"")).object();
    const auto scope=payload.value("collection").toString(),kindName=payload.value("kind").toString();
    uint32_t expected=0,desired=0;
    bool ok=!scope.isEmpty()&&scope==collection()&&(kindName=="track_mask"||kindName=="monitor_mode")&&
        maskValue(payload.value("expected"),expected)&&maskValue(payload.value("desired"),desired);
    if(ok){
        auto *source=sourceById(payload.value("uuid").toString());
        ok=source&&writeRoute(source,kindName=="track_mask"?RouteKind::TrackMask:RouteKind::Monitor,expected,desired);
        if(source)obs_source_release(source);
    }
    if(ok)obs_frontend_save();
    else blog(LOG_WARNING,"[aftermarket] routing history skipped: collection, source or value changed");
}
bool changeRoute(obs_source_t *source,RouteKind kind,uint32_t expected,uint32_t desired){
    const auto scope=collection();
    if(historyEnabled&&scope.isEmpty())return false;
    if(!writeRoute(source,kind,expected,desired))return false;
    if(!historyEnabled||expected==desired)return true;
    const auto id=QString::fromUtf8(obs_source_get_uuid(source));
    auto payload=[&](uint32_t from,uint32_t to){
        return QJsonDocument(QJsonObject{{"collection",scope},{"uuid",id},
            {"kind",kind==RouteKind::TrackMask?"track_mask":"monitor_mode"},
            {"expected",double(from)},{"desired",double(to)}}).toJson(QJsonDocument::Compact);
    };
    const auto undo=payload(desired,expected),redo=payload(expected,desired);
    const auto label=(QString(kind==RouteKind::TrackMask?"AudioBus tracks: ":"AudioBus monitoring: ")+QString::fromUtf8(obs_source_get_name(source))).toUtf8();
    obs_frontend_add_undo_redo_action(label.constData(),replayRoute,replayRoute,undo.constData(),redo.constData(),false);
    obs_frontend_save();
    return true;
}
bool isMonitorFilter(obs_source_t *filter){
    const char *id=obs_source_get_unversioned_id(filter);
    return id&&std::strcmp(id,"audio_monitor")==0;
}
constexpr auto ownedKey="aftermarket_device_send";
constexpr auto muteKey="aftermarket_send_muted";
constexpr auto savedGainKey="aftermarket_send_gain";
bool manuallyMuted(obs_data_t *settings){
    return obs_data_get_bool(settings,ownedKey)&&obs_data_get_bool(settings,muteKey)&&
           obs_data_get_double(settings,"volume")==0;
}
double sendGain(obs_data_t *settings){
    return manuallyMuted(settings)?obs_data_get_double(settings,savedGainKey):obs_data_get_double(settings,"volume");
}
// Parameter history captures complete user settings, including the presence
// or absence of the saved-gain and mute metadata. Never restore a partial
// approximation of a muted send.
constexpr qsizetype sendSnapshotLimit=1024*1024;
bool independentSend(obs_data_t *settings,const QString &device){
    return settings&&obs_data_get_bool(settings,ownedKey)&&
        !obs_data_get_bool(settings,"linked")&&obs_data_get_int(settings,"mute")!=2&&
        QString::fromUtf8(obs_data_get_string(settings,"device"))==device;
}
QJsonObject sendSnapshot(obs_data_t *settings){
    if(!settings)return {};
    const QByteArray bytes=obs_data_get_json(settings);
    if(bytes.size()>sendSnapshotLimit)return {};
    return QJsonDocument::fromJson(bytes).object();
}
struct SendMatch {
    QString device;
    obs_source_t *filter=nullptr;
    int count=0;
    ~SendMatch(){if(filter)obs_source_release(filter);}
};
void findIndependentSend(obs_source_t *source,SendMatch &match){
    obs_source_enum_filters(source,[](obs_source_t*,obs_source_t *filter,void *opaque){
        auto &m=*static_cast<SendMatch*>(opaque);
        if(!isMonitorFilter(filter))return;
        auto *settings=obs_source_get_settings(filter);
        if(settings&&QString::fromUtf8(obs_data_get_string(settings,"device"))==m.device){
            ++m.count;
            if(independentSend(settings,m.device)&&!m.filter)m.filter=obs_source_get_ref(filter);
        }
        if(settings)obs_data_release(settings);
    },&match);
}
QString sourceUuid(obs_source_t *source){return source?QString::fromUtf8(obs_source_get_uuid(source)):QString{};}
QJsonArray sendChain(obs_source_t *source){
    QJsonArray rows;
    obs_source_enum_filters(source,[](obs_source_t*,obs_source_t *filter,void *opaque){
        static_cast<QJsonArray*>(opaque)->append(QJsonObject{{"id",sourceUuid(filter)},{"enabled",obs_source_enabled(filter)}});
    },&rows);
    return rows;
}
QJsonObject savedSend(obs_source_t *filter){
    if(!filter||obs_source_removed(filter))return {};
    OBSDataAutoRelease data=obs_save_source(filter);
    return sendSnapshot(data);
}
bool safeDestination(obs_source_t *source,const QString &device){
    const auto devices=ObsRouting::deviceDestinations();
    if(std::none_of(devices.begin(),devices.end(),[&](const auto &d){return d.id==device;}))return false;
    const QString type=QString::fromUtf8(obs_source_get_unversioned_id(source));
    OBSDataAutoRelease settings=obs_source_get_settings(source);
    const QString captured=settings?QString::fromUtf8(obs_data_get_string(settings,"device_id")):QString{};
    return !type.contains("output_capture")||(!captured.isEmpty()&&captured!=device&&captured!=device+".monitor"&&captured!="default");
}
bool restoreSend(obs_source_t *source,const QString &device,const QJsonObject &saved,const QJsonArray &desired){
    const auto bytes=QJsonDocument(saved).toJson(QJsonDocument::Compact);
    const auto id=saved.value("uuid").toString(),name=saved.value("name").toString();
    if(id.isEmpty()||name.isEmpty()||!saved.value("enabled").isBool()||bytes.size()>sendSnapshotLimit||
       desired.size()>256||!safeDestination(source,device))return false;
    int index=-1;
    for(int i=0;i<desired.size();++i)if(desired[i].toObject().value("id").toString()==id){index=i;break;}
    if(index<0)return false;
    OBSSourceAutoRelease collision=obs_get_source_by_uuid(id.toUtf8().constData());
    if(collision)return false;
    struct NameCheck{QString name;bool used=false;};
    NameCheck check{name};
    obs_source_enum_filters(source,[](obs_source_t*,obs_source_t*f,void*opaque){
        auto &n=*static_cast<NameCheck*>(opaque);if(QString::fromUtf8(obs_source_get_name(f))==n.name)n.used=true;
    },&check);
    if(check.used)return false;
    OBSDataAutoRelease data=obs_data_create_from_json(bytes.constData());
    OBSDataAutoRelease settings=data?obs_data_get_obj(data,"settings"):nullptr;
    if(!independentSend(settings,device)||saved.value("id").toString()!="audio_monitor")return false;
    OBSSourceAutoRelease filter=obs_load_private_source(data);
    if(!filter||!isMonitorFilter(filter)||sourceUuid(filter)!=id||obs_source_get_type(filter)!=OBS_SOURCE_TYPE_FILTER)return false;
    const bool enabled=saved.value("enabled").toBool();
    obs_source_set_enabled(filter,enabled);
    obs_source_filter_add(source,filter);
    if(obs_filter_get_parent(filter)!=source)return false;
    // libobs enumerates in reverse internal index order.
    obs_source_filter_set_index(source,filter,size_t(desired.size()-1-index));
    obs_source_load(filter);
    // libobs load/attachment may reset bypass. Restore the saved state
    // explicitly and verify the whole snapshot and chain before accepting.
    obs_source_set_enabled(filter,enabled);
    if(sendChain(source)==desired&&savedSend(filter)==saved)return true;
    obs_source_filter_remove(source,filter);
    return false;
}
bool applyMembership(const QJsonObject &payload){
    const auto scope=payload.value("collection").toString(),device=payload.value("device").toString();
    if(scope.isEmpty()||scope!=collection()||device.isEmpty()||!ObsRouting::deviceMonitoringAvailable())return false;
    OBSSourceAutoRelease source=sourceById(payload.value("uuid").toString());
    if(!validSource(source))return false;
    const auto expected=payload.value("expected").toObject(),desired=payload.value("desired").toObject();
    const auto from=payload.value("chainExpected").toArray(),to=payload.value("chainDesired").toArray();
    if(from.size()>256||to.size()>256||sendChain(source)!=from)return false;
    SendMatch match{device};findIndependentSend(source,match);
    if(expected.isEmpty()){
        if(match.count!=0||desired.isEmpty()||to.size()!=from.size()+1)return false;
        return restoreSend(source,device,desired,to);
    }
    if(match.count!=1||!match.filter||savedSend(match.filter)!=expected)return false;
    if(desired.isEmpty()){
        if(to.size()!=from.size()-1)return false;
        obs_source_filter_remove(source,match.filter);
        return sendChain(source)==to;
    }
    // Existing disabled send enable/disable history changes only bypass state.
    auto a=expected,b=desired;
    a.remove("enabled");b.remove("enabled");
    if(a!=b||!desired.value("enabled").isBool()||to.size()!=from.size()||
       (desired.value("enabled").toBool()&&!safeDestination(source,device)))return false;
    const bool previous=obs_source_enabled(match.filter);
    obs_source_set_enabled(match.filter,desired.value("enabled").toBool());
    if(sendChain(source)==to&&savedSend(match.filter)==desired)return true;
    obs_source_set_enabled(match.filter,previous);return false;
}
void replayMembership(const char *data){
    const auto payload=QJsonDocument::fromJson(QByteArray(data?data:"")).object();
    if(applyMembership(payload))obs_frontend_save();
    else blog(LOG_WARNING,"[aftermarket] device send membership history skipped or failed: collection, filter, chain or destination changed");
}
void recordMembership(obs_source_t *source,const QString &device,const QString &scope,const QJsonObject &before,
                      const QJsonObject &after,const QJsonArray &chainBefore,const QJsonArray &chainAfter){
    if(!historyEnabled||(before==after&&chainBefore==chainAfter))return;
    auto payload=[&](const QJsonObject &expected,const QJsonObject &desired,const QJsonArray &from,const QJsonArray &to){
        return QJsonDocument(QJsonObject{{"collection",scope},{"uuid",sourceUuid(source)},{"device",device},
          {"expected",expected},{"desired",desired},{"chainExpected",from},{"chainDesired",to}}).toJson(QJsonDocument::Compact);
    };
    const auto undo=payload(after,before,chainAfter,chainBefore),redo=payload(before,after,chainBefore,chainAfter);
    const auto label=(QString(before.isEmpty()?"AudioBus connect send: ":after.isEmpty()?"AudioBus remove send: ":"AudioBus enable send: ")+QString::fromUtf8(obs_source_get_name(source))).toUtf8();
    obs_frontend_add_undo_redo_action(label.constData(),replayMembership,replayMembership,undo.constData(),redo.constData(),false);
}
void replaySendParameter(const char *data){
    const auto payload=QJsonDocument::fromJson(QByteArray(data?data:"")).object();
    const auto scope=payload.value("collection").toString(),device=payload.value("device").toString();
    const auto expected=payload.value("expected").toObject(),desired=payload.value("desired").toObject();
    bool ok=false;
    if(!scope.isEmpty()&&scope==collection()&&!device.isEmpty()&&!expected.isEmpty()&&!desired.isEmpty()){
        auto *source=sourceById(payload.value("uuid").toString());
        if(validSource(source)){
            SendMatch match{device};findIndependentSend(source,match);
            if(match.count==1&&match.filter&&QString::fromUtf8(obs_source_get_uuid(match.filter))==payload.value("filter").toString()&&
               obs_source_enabled(match.filter)==payload.value("enabled").toBool()){
                auto *live=obs_source_get_settings(match.filter);
                const auto bytes=QJsonDocument(desired).toJson(QJsonDocument::Compact);
                auto *next=bytes.size()<=sendSnapshotLimit?obs_data_create_from_json(bytes.constData()):nullptr;
                if(independentSend(live,device)&&sendSnapshot(live)==expected&&independentSend(next,device)){
                    obs_source_reset_settings(match.filter,next);
                    auto *actual=obs_source_get_settings(match.filter);
                    ok=sendSnapshot(actual)==desired;
                    if(actual)obs_data_release(actual);
                }
                if(next)obs_data_release(next);
                if(live)obs_data_release(live);
            }
        }
        if(source)obs_source_release(source);
    }
    if(ok)obs_frontend_save();
    else blog(LOG_WARNING,"[aftermarket] device send history skipped or failed: collection, filter or settings changed");
}
void recordSendParameter(obs_source_t *source,obs_source_t *filter,const QString &device,const QString &scope,
                         const QJsonObject &before,const QJsonObject &after,DeviceParameter parameter){
    if(!historyEnabled||before.isEmpty()||after.isEmpty()||before==after)return;
    auto payload=[&](const QJsonObject &expected,const QJsonObject &desired){
        return QJsonDocument(QJsonObject{{"collection",scope},{"uuid",QString::fromUtf8(obs_source_get_uuid(source))},
          {"filter",QString::fromUtf8(obs_source_get_uuid(filter))},{"device",device},{"enabled",obs_source_enabled(filter)},
          {"expected",expected},{"desired",desired}}).toJson(QJsonDocument::Compact);
    };
    const auto undo=payload(after,before),redo=payload(before,after);
    const char *kind=parameter==DeviceParameter::Gain?"gain":parameter==DeviceParameter::Pan?"pan":parameter==DeviceParameter::Delay?"delay":"mute";
    const auto label=(QString("AudioBus send %1: ").arg(QString::fromUtf8(kind))+QString::fromUtf8(obs_source_get_name(source))).toUtf8();
    obs_frontend_add_undo_redo_action(label.constData(),replaySendParameter,replaySendParameter,undo.constData(),redo.constData(),false);
}
QVector<DeviceSend> sends(obs_source_t *source){
    QVector<DeviceSend> result;
    obs_source_enum_filters(source,[](obs_source_t *,obs_source_t *filter,void *opaque){
        if(!isMonitorFilter(filter))return;
        auto *settings=obs_source_get_settings(filter);
        if(!settings)return;
        const QString device=QString::fromUtf8(obs_data_get_string(settings,"device"));
        if(!device.isEmpty()){
            static_cast<QVector<DeviceSend>*>(opaque)->append({
                device,obs_data_get_bool(settings,ownedKey),obs_source_enabled(filter),
                sendGain(settings),obs_data_get_double(settings,"balance"),
                int(obs_data_get_int(settings,"delay")),manuallyMuted(settings)});
        }
        obs_data_release(settings);
    },&result);
    return result;
}
}
void ObsRouting::setWatchEnabled(bool enabled){
    if(watchingRoutes==enabled)return;
    watchingRoutes=enabled;
    if(enabled)for(const auto *signal:globalRouteSignals)signal_handler_connect(obs_get_signal_handler(),signal,routeChanged,nullptr);
    else{
        for(const auto *signal:globalRouteSignals)signal_handler_disconnect(obs_get_signal_handler(),signal,routeChanged,nullptr);
        for(auto *weak:watchedRoutes)disconnectRoute(weak);
        watchedRoutes.clear();
    }
    routeChanged(nullptr,nullptr);
}
quint64 ObsRouting::generation(){return routeGeneration.load(std::memory_order_relaxed);}
void ObsRouting::syncWatch(const QList<obs_source*> &sources){
    if(!watchingRoutes)return;
    QList<OBSSource> all;
    for(auto *source:sources){
        if(!validSource(source))continue;
        all.append(OBSSource(source));
        obs_source_enum_filters(source,[](obs_source_t*,obs_source_t *filter,void *opaque){
            static_cast<QList<OBSSource>*>(opaque)->append(OBSSource(filter));
        },&all);
    }
    syncRouteWatch(all);
}
void ObsRouting::setHistoryEnabled(bool enabled){historyEnabled=enabled;}
bool ObsRouting::deviceMonitoringAvailable(){
    const char *id=nullptr;
    for(size_t i=0;obs_enum_filter_types(i,&id);++i)
        if(id&&std::strcmp(id,"audio_monitor")==0)return true;
    return false;
}
QVector<DeviceDestination> ObsRouting::deviceDestinations(){
    QVector<DeviceDestination> result;
    if(!deviceMonitoringAvailable()||!obs_get_audio())return result;
    obs_enum_audio_monitoring_devices([](void *opaque,const char *name,const char *id){
        if(!id||!*id||!name||!*name||std::strcmp(id,"default")==0)return true;
        auto &list=*static_cast<QVector<DeviceDestination>*>(opaque);
        const QString key=QString::fromUtf8(id);
        if(std::none_of(list.begin(),list.end(),[&](const auto &d){return d.id==key;}))
            list.append({key,QString::fromUtf8(name)});
        return true;
    },&result);
    return result;
}
bool ObsRouting::setDeviceSend(const QString &uuid,const QString &device,bool connected){
    if(device.isEmpty()||!deviceMonitoringAvailable())return false;
    OBSSourceAutoRelease source=sourceById(uuid);
    if(!validSource(source))return false;
    const auto scope=collection();
    if(historyEnabled&&scope.isEmpty())return false;
    SendMatch match{device};findIndependentSend(source,match);
    // Ambiguous, external and linked sends are not owned independent routes.
    if(match.count>1||(match.count==1&&!match.filter))return false;
    const auto beforeChain=historyEnabled?sendChain(source):QJsonArray{};
    if(historyEnabled&&beforeChain.size()>256)return false;
    if(match.filter){
        if(connected&&obs_source_enabled(match.filter))return true;
        const auto before=historyEnabled?savedSend(match.filter):QJsonObject{};
        if(historyEnabled&&before.isEmpty())return false;
        if(connected){
            if(!safeDestination(source,device))return false;
            obs_source_set_enabled(match.filter,true);
            if(!obs_source_enabled(match.filter))return false;
            const auto after=historyEnabled?savedSend(match.filter):QJsonObject{};
            if(historyEnabled&&after.isEmpty()){obs_source_set_enabled(match.filter,false);return false;}
            if(historyEnabled)recordMembership(source,device,scope,before,after,beforeChain,sendChain(source));
            return true;
        }
        obs_source_filter_remove(source,match.filter);
        if(obs_filter_get_parent(match.filter)==source)return false;
        if(historyEnabled)recordMembership(source,device,scope,before,{},beforeChain,sendChain(source));
        return true;
    }
    if(!connected)return true;
    if(historyEnabled&&beforeChain.size()>=256)return false;
    if(!safeDestination(source,device))return false;
    const auto devices=deviceDestinations();
    const auto found=std::find_if(devices.begin(),devices.end(),[&](const auto &d){return d.id==device;});
    if(found==devices.end())return false;
    OBSDataAutoRelease settings=obs_data_create();
    obs_data_set_string(settings,"device",device.toUtf8().constData());
    obs_data_set_string(settings,"deviceName",found->name.toUtf8().constData());
    obs_data_set_double(settings,"volume",50.0);
    obs_data_set_int(settings,"mute",1);
    obs_data_set_bool(settings,"linked",false);
    obs_data_set_bool(settings,ownedKey,true);
    const auto title=(QString("Aftermarket send: ")+found->name).toUtf8();
    OBSSourceAutoRelease filter=obs_source_create_private("audio_monitor",title.constData(),settings);
    if(!filter)return false;
    obs_source_filter_add(source,filter);
    if(obs_filter_get_parent(filter)!=source)return false;
    if(historyEnabled){
        const auto after=savedSend(filter);const auto afterChain=sendChain(source);
        if(after.isEmpty()||afterChain.size()!=beforeChain.size()+1){obs_source_filter_remove(source,filter);return false;}
        recordMembership(source,device,scope,{},after,beforeChain,afterChain);
    }
    return true;
}
bool ObsRouting::setDeviceParameter(const QString &uuid,const QString &device,DeviceParameter parameter,double value){
    if(device.isEmpty()||!std::isfinite(value)||!deviceMonitoringAvailable())return false;
    const char *key=nullptr;
    switch(parameter){
    case DeviceParameter::Gain:if(value<0||value>100)return false;key="volume";break;
    case DeviceParameter::Pan:if(value< -1||value>1)return false;key="balance";break;
    case DeviceParameter::Delay:if(value<0||value>10000||std::floor(value)!=value)return false;key="delay";break;
    case DeviceParameter::Muted:if(value!=0&&value!=1)return false;break;
    }
    if(!key&&parameter!=DeviceParameter::Muted)return false;
    auto *source=sourceById(uuid);
    if(!validSource(source)){
        if(source)obs_source_release(source);return false;
    }
    const auto scope=collection();
    if(historyEnabled&&scope.isEmpty()){obs_source_release(source);return false;}
    SendMatch match{device};findIndependentSend(source,match);
    bool ok=false;
    if(match.count==1&&match.filter){
        auto *before=obs_source_get_settings(match.filter);
        if(!before){obs_source_release(source);return false;}
        const auto snapshot=historyEnabled?sendSnapshot(before):QJsonObject{};
        if(historyEnabled&&snapshot.isEmpty()){obs_data_release(before);obs_source_release(source);return false;}
        const double old=parameter==DeviceParameter::Muted?double(manuallyMuted(before)):
            parameter==DeviceParameter::Gain?sendGain(before):obs_data_get_double(before,key);
        if(std::abs(old-value)<.000001){obs_data_release(before);obs_source_release(source);return true;}
        auto *settings=obs_data_create();
        if(parameter==DeviceParameter::Muted){
            const bool muted=value!=0;
            const double gain=sendGain(before);
            obs_data_set_bool(settings,muteKey,muted);
            obs_data_set_double(settings,savedGainKey,gain);
            obs_data_set_double(settings,"volume",muted?0:gain);
        }else if(parameter==DeviceParameter::Gain&&manuallyMuted(before)){
            obs_data_set_double(settings,savedGainKey,value);
        }else if(parameter==DeviceParameter::Delay)obs_data_set_int(settings,key,int(value));
        else obs_data_set_double(settings,key,value);
        obs_data_release(before);
        obs_source_update(match.filter,settings);
        obs_data_release(settings);
        auto *current=obs_source_get_settings(match.filter);
        if(current){
            if(parameter==DeviceParameter::Muted)ok=manuallyMuted(current)==(value!=0);
            else if(parameter==DeviceParameter::Gain)ok=std::abs(sendGain(current)-value)<.001;
            else ok=std::abs(obs_data_get_double(current,key)-value)<.001;
            if(ok&&historyEnabled){
                const auto after=sendSnapshot(current);
                if(after.isEmpty())blog(LOG_WARNING,"[aftermarket] device send changed but history snapshot unavailable");
                else recordSendParameter(source,match.filter,device,scope,snapshot,after,parameter);
            }
            obs_data_release(current);
        }
    }
    obs_source_release(source);
    return ok;
}
bool ObsRouting::monitorOnlyAvailable(){
    return (obs_get_version() >> 24) < 33;
}
QVector<RouteSource> ObsRouting::list(){
    QVector<RouteSource> result;
    struct Scan{QVector<RouteSource> &routes;QList<OBSSource> sources;};
    Scan scan{result,{}};
    obs_enum_sources([](void *data,obs_source_t *source) {
        if(!isAudioSource(source))return true;
        const char *uuid=obs_source_get_uuid(source),*name=obs_source_get_name(source);
        if(!uuid||!*uuid||!name)return true;
        auto &scan=*static_cast<Scan*>(data);
        auto *routes=&scan.routes;
        if(watchingRoutes){
            scan.sources.append(OBSSource(source));
            obs_source_enum_filters(source,[](obs_source_t*,obs_source_t *filter,void *opaque){
                static_cast<QList<OBSSource>*>(opaque)->append(OBSSource(filter));
            },&scan.sources);
        }
        routes->append({QString::fromUtf8(uuid),QString::fromUtf8(name),
            obs_source_get_audio_mixers(source),
#if LIBOBS_API_MAJOR_VER >= 33
            obs_source_get_monitoring_enabled(source)?2:0,
#else
            static_cast<int>(obs_source_get_monitoring_type(source)),
#endif
            obs_source_muted(source),
            obs_source_enabled(source),
            obs_source_audio_active(source),
            obs_source_get_unversioned_id(source)
                ?QString::fromUtf8(obs_source_get_unversioned_id(source)):QString{}});
        routes->last().deviceSends=sends(source);
        return true;
    },&scan);
    syncRouteWatch(scan.sources);
    std::sort(result.begin(),result.end(),[](const RouteSource &a,const RouteSource &b){
        const int byName=QString::localeAwareCompare(a.name,b.name);
        return byName==0?a.id<b.id:byName<0;
    });
    return result;
}
bool ObsRouting::toggleTrack(const QString &uuid,int track){
    if(track<1||track>6)return false;
    auto *source=sourceById(uuid);
    if(!validSource(source)){if(source)obs_source_release(source);return false;}
    const auto mask=routeValue(source,RouteKind::TrackMask);
    const bool applied=changeRoute(source,RouteKind::TrackMask,mask,mask^(1u<<(track-1)));
    obs_source_release(source);
    return applied;
}
bool ObsRouting::setTrack(const QString &uuid,int track,bool connected){
    if(track<1||track>6)return false;
    auto *source=sourceById(uuid);
    if(!validSource(source)){if(source)obs_source_release(source);return false;}
    const auto mask=routeValue(source,RouteKind::TrackMask);
    const auto bit=1u<<(track-1);
    const bool applied=changeRoute(source,RouteKind::TrackMask,mask,connected?(mask|bit):(mask&~bit));
    obs_source_release(source);
    return applied;
}
bool ObsRouting::setMonitoring(const QString &uuid,int mode){
    if(mode<0||mode>2||(mode==1&&!monitorOnlyAvailable()))return false;
    auto *source=sourceById(uuid);
    if(!validSource(source)){if(source)obs_source_release(source);return false;}
    const bool applied=changeRoute(source,RouteKind::Monitor,routeValue(source,RouteKind::Monitor),uint32_t(mode));
    obs_source_release(source);
    return applied;
}
}
