#include "obs-audio.h"
#include <obs.h>
#include <obs.hpp>
#include <QLabel>
#include <QSet>
#include <QMap>
#include <obs-frontend-api.h>
#include <util/config-file.h>
#include <obs-audio-controls.h>
#include <QAbstractButton>
#include <QTimer>
#include <QWidget>
#include <atomic>
#include <chrono>
#include <map>
#include <limits>
namespace augment {
namespace {
qint64 milliseconds() {
    using namespace std::chrono;
    return duration_cast<std::chrono::milliseconds>(steady_clock::now().time_since_epoch()).count();
}
struct Probe {
    obs_weak_source_t *weak=nullptr;
    obs_volmeter_t *meter=nullptr;
    std::atomic<float> magnitude{0},peakDb{-100};
    obs_peak_meter_type peakType=SAMPLE_PEAK_METER;
    std::atomic<qint64> updated{0};
    bool active=false,muted=false;
    static void callback(void *data,const float db[MAX_AUDIO_CHANNELS],
                        const float peaks[MAX_AUDIO_CHANNELS],const float[MAX_AUDIO_CHANNELS]) {
        auto *p=static_cast<Probe*>(data);
        float level=0;
        for(size_t i=0;i<MAX_AUDIO_CHANNELS;++i)level=std::max(level,audioLevelFromDb(db[i]));
        float peak=-100.f;
        for(size_t i=0;i<MAX_AUDIO_CHANNELS;++i)
            if(std::isfinite(peaks[i]))peak=std::max(peak,peaks[i]);
        p->peakDb.store(peak,std::memory_order_relaxed);
        p->magnitude.store(level,std::memory_order_relaxed);
        p->updated.store(milliseconds(),std::memory_order_release);
    }
    explicit Probe(obs_source_t *source) {
        weak=obs_source_get_weak_source(source);
        meter=obs_volmeter_create(OBS_FADER_LOG);
        if(meter) {
            if(obs_volmeter_attach_source(meter,source))
                obs_volmeter_add_callback(meter,callback,this);
            else {obs_volmeter_destroy(meter);meter=nullptr;}
        }
    }
    ~Probe() {
        if(meter) {
            obs_volmeter_remove_callback(meter,callback,this);
            obs_volmeter_destroy(meter);
        }
        if(weak)obs_weak_source_release(weak);
    }
};
const QWidget *channelWidget(const QWidget *widget){
    for(auto *w=widget;w;w=w->parentWidget())
        if(w->inherits("VolControl")||w->inherits("VolumeControl")||
           w->objectName()=="VolControl"||w->objectName()=="VolumeControl")return w;
    return nullptr;
}
QString sourceName(const QWidget *channel){
    if(!channel)return {};
    for(auto *button:channel->findChildren<QAbstractButton*>())
        if(button->inherits("VolumeName")||button->objectName()=="VolumeName")return button->text();
    for(auto *label:channel->findChildren<QLabel*>())
        if(label->inherits("OBSSourceLabel")||label->objectName()=="OBSSourceLabel")return label->text();
    return {};
}
bool audioSource(obs_source_t *source){
    return source&&!obs_source_removed(source)&&!obs_obj_is_private(source)&&
        obs_source_get_type(source)!=OBS_SOURCE_TYPE_FILTER&&
        (obs_source_get_output_flags(source)&OBS_SOURCE_AUDIO);
}

}
struct ObsAudio::State {
    std::map<QString,std::unique_ptr<Probe>> probes;
    struct Request {qint64 updated;QString name;};
    std::map<QString,Request> requests;
    QTimer maintenance;
};
ObsAudio::ObsAudio():state(new State) {
    // The 30 Hz visual clock only reads the envelope and cached metadata.
    // OBS lookup, refcount, meter attach/detach and config access are kept
    // out of the frame path, on a lower-rate GUI maintenance clock.
    state->maintenance.setInterval(100);
    state->maintenance.setObjectName("aftermarket-audio-maintenance");
    connect(&state->maintenance,&QTimer::timeout,this,[this]{
        const auto now=milliseconds();
        auto *config=obs_frontend_get_profile_config();
        const auto type=config&&config_get_uint(config,"Audio","PeakMeterType")==1?TRUE_PEAK_METER:SAMPLE_PEAK_METER;
        for(auto it=state->requests.begin();it!=state->requests.end();){
            if(now-it->second.updated>1200){state->probes.erase(it->first);it=state->requests.erase(it);}
            else ++it;
        }
        // Legacy unmanaged widgets may use an exact, unique name. Resolve
        // those requests once per maintenance pass, never per animation frame.
        struct LegacyNames{
            QSet<QString> requested,ambiguous;
            QMap<QString,OBSSource> unique;
        } legacy;
        for(const auto &[key,request]:state->requests)
            if(key.startsWith("name:"))legacy.requested.insert(request.name);
        if(!legacy.requested.isEmpty())obs_enum_sources([](void *opaque,obs_source_t *source){
            auto &names=*static_cast<LegacyNames*>(opaque);
            if(!audioSource(source))return true;
            const auto name=QString::fromUtf8(obs_source_get_name(source));
            if(!names.requested.contains(name)||names.ambiguous.contains(name))return true;
            if(names.unique.contains(name)){
                names.unique.remove(name);names.ambiguous.insert(name);
            }else names.unique.insert(name,OBSSource(source));
            return true;
        },&legacy);
        int created=0;
        for(const auto &entry:state->requests){
            const auto &key=entry.first;
            const auto &request=entry.second;
            const bool byUuid=key.startsWith("uuid:");
            const auto id=key.mid(5);
            auto it=state->probes.find(key);
            OBSSourceAutoRelease source=it==state->probes.end()?nullptr:obs_weak_source_get_source(it->second->weak);
            const auto valid=[&](obs_source_t *candidate){
                return audioSource(candidate)&&QString::fromUtf8(obs_source_get_name(candidate))==request.name&&
                    (byUuid?QString::fromUtf8(obs_source_get_uuid(candidate))==id:
                     candidate==static_cast<obs_source_t*>(legacy.unique.value(request.name)));
            };
            if(it!=state->probes.end()&&!valid(source)){state->probes.erase(it);it=state->probes.end();source=nullptr;}
            if(it==state->probes.end()){
                if(created>=4)continue;
                ++created;
                source=byUuid?obs_get_source_by_uuid(id.toUtf8().constData()):
                    obs_source_get_ref(legacy.unique.value(request.name));
                if(!valid(source))continue;
                auto probe=std::make_unique<Probe>(source);
                if(!probe->meter||!probe->weak)continue;
                blog(LOG_INFO,"[aftermarket] audio envelope attached to %s",qPrintable(request.name));
                it=state->probes.emplace(key,std::move(probe)).first;
            }
            auto &probe=*it->second;
            if(probe.peakType!=type){obs_volmeter_set_peak_meter_type(probe.meter,type);probe.peakType=type;}
            probe.muted=obs_source_muted(source);
            probe.active=!obs_source_removed(source)&&obs_source_audio_active(source);
        }
        if(state->requests.empty())state->maintenance.stop();
    });
}
ObsAudio::~ObsAudio(){clear();}
void ObsAudio::clear(){state->maintenance.stop();state->requests.clear();state->probes.clear();}
std::optional<float> ObsAudio::level(const QWidget *widget) {
    const auto r=sample(widget);
    if(!r)return {};
    return r->magnitude;
}
std::optional<MeterReading> ObsAudio::sample(const QWidget *widget) {
    const auto *channel=channelWidget(widget);
    const auto name=sourceName(channel);
    if(name.isEmpty())return {};
    QString key="name:"+name;
    if(channel->property("aftermarket-identity-managed").toBool()){
        const auto id=channel->property("aftermarket-source-uuid").toString();
        if(id.isEmpty()||channel->property("aftermarket-source-name").toString()!=name)return {};
        key="uuid:"+id;
    }
    const auto now=milliseconds();
    state->requests[key]={now,name};
    if(!state->maintenance.isActive())state->maintenance.start();
    const auto it=state->probes.find(key);
    if(it==state->probes.end())return {};
    const auto &probe=*it->second;
    if(!probe.active||probe.muted||now-probe.updated.load(std::memory_order_acquire)>450)return MeterReading{-100.f,probe.muted,0.f};
    return MeterReading{probe.peakDb.load(std::memory_order_relaxed),false,probe.magnitude.load(std::memory_order_relaxed)};
}
}
