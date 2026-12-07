#include "obs-audio.h"
#include <obs.h>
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
QString sourceName(const QWidget *widget) {
    // OBS 32.2's VolumeName holds the full, unelided QAbstractButton text.
    // Unlike VolumeControl::objectName, it is updated upon source rename.
    for(auto *w=widget;w;w=w->parentWidget()) {
        if(!w->inherits("VolumeControl"))continue;
        for(auto *button:w->findChildren<QAbstractButton*>())
            if(button->inherits("VolumeName"))return button->text();
        return {};
    }
    return {};
}
}
struct ObsAudio::State {
    std::map<QString,std::unique_ptr<Probe>> probes;
    std::map<QString,qint64> requests;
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
            if(now-it->second>1200){state->probes.erase(it->first);it=state->requests.erase(it);}
            else ++it;
        }
        int created=0;
        for(const auto &[name,requested]:state->requests){
            auto it=state->probes.find(name);
            auto *source=it==state->probes.end()?nullptr:obs_weak_source_get_source(it->second->weak);
            if(source&&(obs_source_removed(source)||QString::fromUtf8(obs_source_get_name(source))!=name)){
                obs_source_release(source);source=nullptr;
            }
            if(it!=state->probes.end()&&!source){state->probes.erase(it);it=state->probes.end();}
            if(it==state->probes.end()){
                // Bound new attachments in a single maintenance pass.
                if(created>=4)continue;
                ++created;
                source=obs_get_source_by_name(name.toUtf8().constData());
                if(!source)continue;
                if(!(obs_source_get_output_flags(source)&OBS_SOURCE_AUDIO)||obs_source_removed(source)){
                    obs_source_release(source);continue;
                }
                auto probe=std::make_unique<Probe>(source);
                if(!probe->meter||!probe->weak){obs_source_release(source);continue;}
                blog(LOG_INFO,"[aftermarket] audio envelope attached to %s",qPrintable(name));
                it=state->probes.emplace(name,std::move(probe)).first;
            }
            auto &probe=*it->second;
            if(probe.peakType!=type){obs_volmeter_set_peak_meter_type(probe.meter,type);probe.peakType=type;}
            probe.muted=obs_source_muted(source);
            probe.active=!obs_source_removed(source)&&obs_source_audio_active(source);
            obs_source_release(source);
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
    const auto name=sourceName(widget);
    if(name.isEmpty())return {};
    const auto now=milliseconds();
    state->requests[name]=now;
    if(!state->maintenance.isActive())state->maintenance.start();
    const auto it=state->probes.find(name);
    if(it==state->probes.end())return {};
    const auto &probe=*it->second;
    if(!probe.active||probe.muted||now-probe.updated.load(std::memory_order_acquire)>450)return MeterReading{-100.f,probe.muted,0.f};
    return MeterReading{probe.peakDb.load(std::memory_order_relaxed),false,probe.magnitude.load(std::memory_order_relaxed)};
}
}
