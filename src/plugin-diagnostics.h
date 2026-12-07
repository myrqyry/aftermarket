#pragma once
#include <QMap>
#include <obs.hpp>
#include <QStringList>
#include <QList>
#include <optional>
#include <vector>
#include <cstring>
#include <initializer_list>
#include <utility>
#include <cmath>
namespace augment {
struct CacheDiagnostic {
    QString name,state,reason;
    bool enabled=false,available=false;
    uint64_t hits=0,captures=0,bypasses=0,bytes=0;
    OBSWeakSource identity;
};
struct RenderloomDiagnostics {
    struct Budget {uint64_t reserved,limit;std::optional<uint64_t> priorityLimit={};};
    QList<CacheDiagnostic> rows;
    std::optional<Budget> budget;
    bool truncated=false;
    QString text()const{
        auto size=[](uint64_t n){
            if(n<1024)return QString::number(n)+" B";
            if(n<1024*1024)return QString::number(double(n)/1024.,'f',1)+" KiB";
            return QString::number(double(n)/(1024.*1024.),'f',1)+" MiB";
        };
        QStringList lines{"Renderloom — last reported cache telemetry",
            budget?"Shared logical cache budget: "+size(budget->reserved)+" / "+size(budget->limit):
                   QStringLiteral("Shared logical cache budget: unavailable"),
            "Cache bytes exclude driver overhead and other GPU allocations."};
        if(budget&&budget->priorityLimit)lines<<"Current cache allowance: "+size(*budget->priorityLimit);
        if(rows.isEmpty())lines<<"No Renderloom filters found.";
        for(const auto &row:rows){
            lines<<""<<row.name+(row.enabled?"":" (disabled)");
            if(!row.available){lines<<"Telemetry unavailable";continue;}
            lines<<row.state+" — "+row.reason
                 <<"Logical texture: "+size(row.bytes)
                 <<QString("Lifetime hits: %1 · captures: %2 · bypasses: %3")
                       .arg(row.hits).arg(row.captures).arg(row.bypasses);
        }
        if(truncated)lines<<"List limited to 128 instances.";
        lines<<""<<"Last completed render decisions; inactive filters may have older values.";
        return lines.join('\n');
    }
};
// Only query the known read-only versioned procedures. Collect refs under
// enumeration, then invoke foreign code outside OBS's enumeration lock.
inline RenderloomDiagnostics renderloomDiagnostics(){
    struct Selection {std::vector<OBSSourceAutoRelease> refs;bool truncated=false;} selected;
    obs_enum_all_sources([](void *p,obs_source_t *s){
        auto &sel=*static_cast<Selection*>(p);
        const char *id=obs_source_get_unversioned_id(s);
        if(!id||std::strcmp(id,"renderloom_frame_reuse")||
           obs_source_get_type(s)!=OBS_SOURCE_TYPE_FILTER||obs_source_removed(s))return true;
        if(sel.refs.size()>=128){sel.truncated=true;return false;}
        if(auto *ref=obs_source_get_ref(s))sel.refs.emplace_back(ref);
        return true;
    },&selected);
    RenderloomDiagnostics result;result.truncated=selected.truncated;
    for(const auto &s:selected.refs){
        if(obs_source_removed(s))continue;
        CacheDiagnostic row;
        row.identity=OBSGetWeakRef(s);
        row.name=QString::fromUtf8(obs_source_get_name(s)).left(120).replace('\n',' ').replace('\r',' ');
        row.enabled=obs_source_enabled(s);
        auto *handler=obs_source_get_proc_handler(s);
        calldata_t call;calldata_init(&call);
        bool available=false;
        const char *state=nullptr,*reason=nullptr;
        long long hits=0,captures=0,bypasses=0,bytes=0;
        row.available=handler&&proc_handler_call(handler,"renderloom_cache_status_v2",&call)&&
            calldata_get_bool(&call,"available",&available)&&available&&
            calldata_get_string(&call,"state",&state)&&state&&
            calldata_get_string(&call,"reason",&reason)&&reason&&
            calldata_get_int(&call,"hits",&hits)&&hits>=0&&
            calldata_get_int(&call,"captures",&captures)&&captures>=0&&
            calldata_get_int(&call,"bypasses",&bypasses)&&bypasses>=0&&
            calldata_get_int(&call,"surface_bytes",&bytes)&&bytes>=0;
        if(row.available){
            row.state=QString::fromUtf8(state).left(120);
            row.reason=QString::fromUtf8(reason).left(180);
            row.hits=hits;row.captures=captures;row.bypasses=bypasses;row.bytes=bytes;
        }
        calldata_free(&call);
        // This budget is shared by the entire module, not summed per filter.
        if(handler&&!result.budget){
            calldata_init(&call);long long used=0,limit=0;
            if(proc_handler_call(handler,"renderloom_cache_budget_v1",&call)&&
               calldata_get_int(&call,"reserved_bytes",&used)&&
               calldata_get_int(&call,"limit_bytes",&limit)&&
               used>=0&&limit>0&&used<=limit)
                result.budget=RenderloomDiagnostics::Budget{uint64_t(used),uint64_t(limit)};
            calldata_free(&call);
        }
        if(handler&&result.budget&&!result.budget->priorityLimit){
            calldata_init(&call);long long allowance=-1;bool peer=false;
            if(proc_handler_call(handler,"renderloom_cache_priority_v1",&call)&&
               calldata_get_bool(&call,"peer_available",&peer)&&peer&&
               calldata_get_int(&call,"effective_limit_bytes",&allowance)&&
               allowance>=0&&uint64_t(allowance)<=result.budget->limit)
                result.budget->priorityLimit=uint64_t(allowance);
            calldata_free(&call);
        }
        result.rows.append(row);
    }
    return result;
}

// The contracts below expose independent cumulative counters. A snapshot
// can overlap a render; do not derive exact ratios from different calls.
enum class CounterPlugin {None, Sight, SightCutout, SightInference, SightGenerator, SightLiveDiffusion, SoundDac, SoundDac44, SoundDdsp, SoundRvc, SoundRvcStreaming, HyperShader, EmuLens};
inline CounterPlugin counterPlugin(obs_source_t *s){
    const char *id=obs_source_get_unversioned_id(s);
    if(!id)return CounterPlugin::None;
    const auto type=obs_source_get_type(s);
    if(type==OBS_SOURCE_TYPE_FILTER){
        if(!std::strcmp(id,"lll.sight.unified_tracking_filter"))return CounterPlugin::Sight;
        if(!std::strcmp(id,"lll.sight.u2net_filter"))return CounterPlugin::SightCutout;
        for(const auto *known:{"lll.sight.neural_enhance_filter","lll.sight.depth_filter","lll.sight.face_motion_filter","lll.sight.body_motion_filter","lll.sight.hand_motion_filter","lll.sight.holistic_motion_filter","lll.sight.object_tracking_filter","lll.sight.rtmw_tracking_filter"})
            if(!std::strcmp(id,known))return CounterPlugin::SightInference;
        if(!std::strcmp(id,"lll.sight.native_sd_live_filter"))return CounterPlugin::SightLiveDiffusion;
        if(!std::strcmp(id,"lll.sound.dac_filter"))return CounterPlugin::SoundDac;
        if(!std::strcmp(id,"lll.sound.dac44_filter"))return CounterPlugin::SoundDac44;
        if(!std::strcmp(id,"lll.sound.ddsp_filter"))return CounterPlugin::SoundDdsp;
        if(!std::strcmp(id,"lll.sound.stts_rvc_filter"))return CounterPlugin::SoundRvc;
        if(!std::strcmp(id,"lll.sound.stts_rvc_streaming_filter"))return CounterPlugin::SoundRvcStreaming;
        if(!std::strcmp(id,"emulens"))return CounterPlugin::EmuLens;
        if(!std::strcmp(id,"hypershader_filter"))return CounterPlugin::HyperShader;
    }
    if(type==OBS_SOURCE_TYPE_INPUT&&!std::strcmp(id,"lll.sight.generator"))return CounterPlugin::SightGenerator;
    if((type==OBS_SOURCE_TYPE_INPUT&&!std::strcmp(id,"hypershader_source"))||
       (type==OBS_SOURCE_TYPE_TRANSITION&&!std::strcmp(id,"hypershader_transition")))
        return CounterPlugin::HyperShader;
    return CounterPlugin::None;
}
struct DiagnosticMetric {
    QString label;
    std::optional<uint64_t> value;
    bool bytes=false;
};
struct DiagnosticRecovery {bool available=false,clearRequired=false;long long revision=0;};
struct DiagnosticInstance {
    OBSWeakSource identity;
    QString plugin,name;
    bool enabled=false;
    QList<DiagnosticMetric> metrics;
    QString status;
    DiagnosticRecovery recovery;
};
struct DiagnosticSnapshot {
    QList<DiagnosticInstance> instances;
    std::optional<RenderloomDiagnostics::Budget> budget;
    std::optional<uint64_t> shaderGraphReserved;
    bool truncated=false;
    QString details;
};
inline QStringList counterLines(proc_handler_t *handler,const char *procedure,
        const QString &heading,std::initializer_list<std::pair<const char*,const char*>> fields,
        QList<DiagnosticMetric> *metrics=nullptr){
    calldata_t call;calldata_init(&call);
    QStringList values;
    QList<DiagnosticMetric> collected;
    bool valid=handler&&proc_handler_call(handler,procedure,&call);
    if(valid)for(const auto &field:fields){
        long long value=-1;
        if(!calldata_get_int(&call,field.first,&value)||value<0){valid=false;break;}
        values<<QString::fromUtf8(field.second)+": "+QString::number(value);
        collected.append({QString::fromUtf8(field.second),uint64_t(value),false});
    }
    calldata_free(&call);
    if(!valid){
        if(metrics)for(const auto &field:fields)metrics->append({QString::fromUtf8(field.second),std::nullopt,false});
        return {heading+": unavailable"};
    }
    if(metrics)metrics->append(collected);
    values.prepend(heading);
    return values;
}
// The shared optional contract counts actual owned color texture payload,
// not driver usage. A negative or absent value is unavailable.
inline QString ownedTextureLine(proc_handler_t *handler,QList<DiagnosticMetric> &metrics){
    calldata_t c;calldata_init(&c);
    long long bytes=-1;
    const bool available=handler&&proc_handler_call(handler,"mqr_texture_memory_v1",&c)&&
        calldata_get_int(&c,"owned_color_bytes",&bytes)&&bytes>=0;
    calldata_free(&c);
    metrics.append({"Owned color textures",available?std::optional<uint64_t>(bytes):std::nullopt,true});
    return available?"Owned color textures: "+QString::number(bytes)+" B":
                     QStringLiteral("Owned color textures: unavailable");
}
// Logical planned graph payload, not measured VRAM. Module total is
// reported once, not summed across instances. Independent gauge reads.
inline QString graphReservationLine(proc_handler_t *handler,QList<DiagnosticMetric> &metrics,
                                    std::optional<uint64_t> &moduleTotal){
    calldata_t c;calldata_init(&c);
    long long bytes=-1,total=-1;
    const bool called=handler&&proc_handler_call(handler,"hypershader_graph_budget_v1",&c);
    const bool available=called&&calldata_get_int(&c,"reserved_bytes",&bytes)&&bytes>=0;
    if(!moduleTotal&&called&&calldata_get_int(&c,"module_reserved_bytes",&total)&&total>=0)
        moduleTotal=uint64_t(total);
    calldata_free(&c);
    metrics.append({"Logical graph reservation",available?std::optional<uint64_t>(bytes):std::nullopt,true});
    return available?"Logical graph reservation: "+QString::number(bytes)+" B":
                     QStringLiteral("Logical graph reservation: unavailable");
}
inline QString safeStatus(const char*value,int limit=240){
    return QString::fromUtf8(value?value:"").left(limit).replace('\n',' ').replace('\r',' ');
}
inline QString sightInference(proc_handler_t*h,DiagnosticInstance&item){
    calldata_t c;calldata_init(&c);const char *phase=nullptr,*backend=nullptr,*health=nullptr,*error=nullptr;
    long long successes=-1,failures=-1;double ms=-1;
    bool ok=h&&proc_handler_call(h,"sight_inference_status_v1",&c)&&
        calldata_get_string(&c,"phase",&phase)&&phase&&calldata_get_string(&c,"backend",&backend)&&backend&&
        calldata_get_string(&c,"health",&health)&&health&&calldata_get_string(&c,"error",&error)&&error&&
        calldata_get_int(&c,"successes",&successes)&&successes>=0&&calldata_get_int(&c,"failures",&failures)&&failures>=0&&
        calldata_get_float(&c,"last_ms",&ms)&&std::isfinite(ms)&&ms>=0;
    if(ok){
        item.status=safeStatus(phase)+" · "+safeStatus(backend)+" · "+safeStatus(health);
        if(successes||failures)item.status+=" · "+QString::number(ms,'f',1)+" ms";
        if(*error)item.status+=" — "+safeStatus(error,768);
    }else item.status="Inference telemetry unavailable";
    item.metrics.append({"Model successes",ok?std::optional<uint64_t>(successes):std::nullopt,false});
    item.metrics.append({"Model failures",ok?std::optional<uint64_t>(failures):std::nullopt,false});
    calldata_free(&c);return item.status;
}
inline QString rvcPipelineLabel(const QString& key){
    static const QMap<QString,QString> labels{{"input_overflow","Input overflow"},{"wet_underrun","Wet underrun"},{"wet_overflow","Wet overflow"},{"timestamp_gap","Timestamp discontinuity"},{"pipeline_fault","Audio transport fault"}};
    return labels.value(key);
}
inline QString rvcPipelineHistory(proc_handler_t*h,const char*proc="sound_rvc_pipeline_faults_v1"){
    calldata_t c{};const char*code=nullptr;
    long long in=-1,under=-1,out=-1,gaps=-1;
    const bool ok=h&&proc_handler_call(h,proc,&c)&&calldata_get_string(&c,"last_fault",&code)&&code&&
        calldata_get_int(&c,"input_overflows",&in)&&in>=0&&calldata_get_int(&c,"wet_underruns",&under)&&under>=0&&calldata_get_int(&c,"wet_overflows",&out)&&out>=0&&calldata_get_int(&c,"timestamp_gaps",&gaps)&&gaps>=0;
    QString result="Pipeline history unavailable";
    if(ok){
        const auto key=safeStatus(code);const auto label=rvcPipelineLabel(key);
        if(key=="none"&&!in&&!under&&!out&&!gaps)result="No recorded pipeline fault";
        else if(!label.isEmpty())result="Last pipeline fault: "+label;
    }
    calldata_free(&c);return result;
}
inline QString soundInference(proc_handler_t*h,DiagnosticInstance&item,const char*proc,const char*latency,const char*recovery=nullptr,const char*faultProc=nullptr){
    calldata_t c;calldata_init(&c);const char*status=nullptr;long long hops=-1,delay=-1;double ms=-1;
    bool ok=h&&proc_handler_call(h,proc,&c)&&calldata_get_string(&c,"status",&status)&&status&&
        calldata_get_int(&c,"hops",&hops)&&hops>=0&&calldata_get_int(&c,"delay_ms",&delay)&&delay>=0&&
        calldata_get_float(&c,latency,&ms)&&std::isfinite(ms)&&ms>=0;
    if(ok){item.status=safeStatus(status)=="waiting_gpu"?QStringLiteral("Waiting for GPU admission"):safeStatus(status);
        if(hops)item.status+=" · "+QString::number(ms,'f',1)+" ms processing";
        item.status+=" · "+QString::number(delay)+" ms configured delay";
    }else item.status="Inference telemetry unavailable";
    item.metrics.append({"Processed hops",ok?std::optional<uint64_t>(hops):std::nullopt,false});
    calldata_free(&c);
    if(recovery)counterLines(h,recovery,"Recovery",{{"automatic_retries","Automatic retries"}},&item.metrics);
    if(ok&&faultProc&&item.status.startsWith("error")){
        calldata_t fault;calldata_init(&fault);const char* code=nullptr;
        if(h&&proc_handler_call(h,faultProc,&fault)&&calldata_get_string(&fault,"code",&code)&&code){
            const QString key=QString::fromLatin1(code);
            const QMap<QString,QString> labels{{"gpu_headroom","Insufficient CUDA memory headroom"},{"cuda_runtime","CUDA runtime unavailable or query failed"},{"model_initialization","Worker model initialization failed"},{"inference","Worker inference failed"},{"startup_deadline","Startup deadline exceeded"},{"inference_deadline","Inference deadline exceeded"},{"spawn_failed","Could not launch native worker"},{"worker_exit","Worker exited (cause unspecified)"},{"worker_signal","Worker terminated by signal"},{"transport_failed","Worker transport failed"},{"worker_rejected","Worker rejected request"},{"invalid_reply","Invalid worker reply"},{"gpu_admission_unavailable","Shared GPU admission unavailable"},{"configuration","Invalid or legacy model configuration"},{"unknown","Unclassified worker failure"}};
            const auto label=labels.value(key,rvcPipelineLabel(key));
            if(!label.isEmpty())item.status+=" — "+label;
        }
        calldata_free(&fault);
    }
    return item.status;
}
// A retained failure is historical, not necessarily the current fault.
inline QString dac44TransportHistory(proc_handler_t*h){
    calldata_t c{};
    const char *reason=nullptr,*stage=nullptr;
    long long seq=-1,bytes=-1,err=-1,rev=-1;double ms=-1;bool warm=false;
    const bool ok=h&&proc_handler_call(h,"sound_dac44_transport_failure_v1",&c)&&
        calldata_get_string(&c,"reason",&reason)&&reason&&calldata_get_string(&c,"stage",&stage)&&stage&&
        calldata_get_int(&c,"sequence",&seq)&&seq>=0&&calldata_get_int(&c,"bytes",&bytes)&&bytes>=0&&
        calldata_get_int(&c,"errno_value",&err)&&err>=0&&calldata_get_int(&c,"revision",&rev)&&rev>=0&&
        calldata_get_float(&c,"elapsed_ms",&ms)&&std::isfinite(ms)&&ms>=0&&calldata_get_bool(&c,"warm",&warm);
    QString result="Transport history unavailable";
    if(ok){
        const QMap<QString,QString> reasons{{"deadline","Deadline exceeded"},{"peer_closed","Peer closed"},{"io_error","System I/O failure"},{"pipeline_failed","Audio pipeline interrupted transfer"},{"reply_magic","Invalid reply magic"},{"reply_sequence","Invalid reply sequence"},{"reply_status","Worker rejected request"},{"reply_frames","Invalid reply frame count"},{"invalid_pcm","Invalid PCM"}};
        const QMap<QString,QString> stages{{"request_header","request header"},{"request_pcm","request PCM"},{"reply_header","reply header"},{"reply_pcm","reply PCM"}};
        const auto r=safeStatus(reason),t=safeStatus(stage);
        if(r.isEmpty()&&t.isEmpty()&&seq==0&&rev==0)result="No recorded transport failure";
        else if(seq>0&&rev>0&&reasons.contains(r)&&stages.contains(t))
            result=QString("Last transport failure: %1 · %2 · %3 ms · seq %4 · %5 B · errno %6 · %7 · revision %8")
                .arg(reasons.value(r),stages.value(t),QString::number(ms,'f',1)).arg(seq).arg(bytes).arg(err).arg(warm?"warmup":"live").arg(rev);
    }
    calldata_free(&c);return result;
}
inline QString generatorInference(proc_handler_t*h,DiagnosticInstance&item){
    calldata_t c;calldata_init(&c);const char*status=nullptr;long long frames=-1;bool running=false,loaded=false;
    bool ok=h&&proc_handler_call(h,"sight_generator_stats_v1",&c)&&calldata_get_string(&c,"status",&status)&&status&&
        calldata_get_int(&c,"frames",&frames)&&frames>=0&&calldata_get_bool(&c,"running",&running)&&calldata_get_bool(&c,"loaded",&loaded);
    item.status=ok?(safeStatus(status,768)+(loaded?" · context loaded":" · context unloaded")+(running?" · running":"")):QStringLiteral("Inference telemetry unavailable");
    item.metrics.append({"Generated frames",ok?std::optional<uint64_t>(frames):std::nullopt,false});
    calldata_free(&c);return item.status;
}
inline QString liveDiffusionInference(proc_handler_t*h,DiagnosticInstance&item){
    calldata_t c;calldata_init(&c);const char *phase=nullptr,*error=nullptr,*backend=nullptr;bool loaded=false;long long seq=-1;
    bool ok=h&&proc_handler_call(h,"sight_native_sd_live_status_v1",&c)&&calldata_get_string(&c,"status",&phase)&&phase&&calldata_get_string(&c,"error",&error)&&error&&calldata_get_string(&c,"backend",&backend)&&backend&&calldata_get_bool(&c,"loaded",&loaded)&&calldata_get_int(&c,"sequence",&seq)&&seq>=0;
    item.status=ok?safeStatus(phase)+" · "+safeStatus(backend)+(loaded?" · context loaded":" · context unloaded"):QStringLiteral("Inference telemetry unavailable");
    if(ok&&*error)item.status+=" — "+safeStatus(error,768);
    item.metrics.append({"Displayed sequence",ok?std::optional<uint64_t>(seq):std::nullopt,false});calldata_free(&c);return item.status;
}
inline bool recoverySupported(obs_source_t*s){
    const auto kind=counterPlugin(s);
    return kind==CounterPlugin::Sight||kind==CounterPlugin::SightInference||kind==CounterPlugin::SightGenerator||kind==CounterPlugin::SightLiveDiffusion||kind==CounterPlugin::SoundDac||kind==CounterPlugin::SoundDac44||kind==CounterPlugin::SoundDdsp||kind==CounterPlugin::SoundRvc||kind==CounterPlugin::SoundRvcStreaming;
}
inline DiagnosticRecovery readRecovery(obs_source_t*s){
    DiagnosticRecovery r;
    if(!s||obs_source_removed(s)||!obs_source_enabled(s)||!recoverySupported(s))return r;
    auto*h=obs_source_get_proc_handler(s);calldata_t c;calldata_init(&c);
    calldata_set_bool(&c,"execute",false);calldata_set_int(&c,"revision",0);calldata_set_bool(&c,"confirm",false);
    if(!(h&&proc_handler_call(h,"mqr_inference_recovery_v1",&c)&&calldata_get_bool(&c,"available",&r.available)&&calldata_get_bool(&c,"clear_required",&r.clearRequired)&&calldata_get_int(&c,"current_revision",&r.revision)&&r.revision>=0))r={};
    calldata_free(&c);return r;
}
inline bool requestRecovery(const DiagnosticInstance&item,bool confirmed){
    if(!item.identity||!item.recovery.available||!item.enabled)return false;
    OBSSourceAutoRelease source(obs_weak_source_get_source(item.identity));
    const auto current=readRecovery(source);
    if(!current.available||current.revision!=item.recovery.revision||current.clearRequired!=item.recovery.clearRequired||(current.clearRequired&&!confirmed))return false;
    calldata_t c;calldata_init(&c);calldata_set_bool(&c,"execute",true);calldata_set_int(&c,"revision",current.revision);calldata_set_bool(&c,"confirm",confirmed);
    auto*h=obs_source_get_proc_handler(source);bool accepted=false;
    const bool ok=h&&proc_handler_call(h,"mqr_inference_recovery_v1",&c)&&calldata_get_bool(&c,"accepted",&accepted)&&accepted;
    calldata_free(&c);return ok;
}
inline DiagnosticSnapshot pluginDiagnosticsSnapshot(){
    const auto cache=renderloomDiagnostics();
    DiagnosticSnapshot result;
    result.budget=cache.budget;result.truncated=cache.truncated;
    for(const auto &r:cache.rows){
        DiagnosticInstance item{r.identity,"Renderloom",r.name,r.enabled,{},r.available?r.state+" — "+r.reason:QStringLiteral("Telemetry unavailable")};
        item.metrics={{"Hits",r.available?std::optional<uint64_t>(r.hits):std::nullopt,false},
                      {"Captures",r.available?std::optional<uint64_t>(r.captures):std::nullopt,false},
                      {"Bypasses",r.available?std::optional<uint64_t>(r.bypasses):std::nullopt,false},
                      {"Logical texture",r.available?std::optional<uint64_t>(r.bytes):std::nullopt,true}};
        result.instances.append(item);
    }
    QStringList lines{cache.text(),"","Other plugin lifetime counters",
                      "Counts are work events, not memory use or measured frame-time savings."};
    struct Selection {std::vector<OBSSourceAutoRelease> refs;bool truncated=false;} selected;
    obs_enum_all_sources([](void *p,obs_source_t *s){
        auto &sel=*static_cast<Selection*>(p);
        if(obs_source_removed(s)||counterPlugin(s)==CounterPlugin::None)return true;
        if(sel.refs.size()>=128){sel.truncated=true;return false;}
        if(auto *ref=obs_source_get_ref(s))sel.refs.emplace_back(ref);
        return true;
    },&selected);
    if(selected.refs.empty())lines<<"No supported inference, tracking or optics instances found.";
    for(const auto &s:selected.refs){
        if(obs_source_removed(s))continue;
        const auto kind=counterPlugin(s);
        const auto name=QString::fromUtf8(obs_source_get_name(s)).left(120).replace('\n',' ').replace('\r',' ');
        const auto label=name+(obs_source_enabled(s)?"":" (disabled)");
        auto *handler=obs_source_get_proc_handler(s);
        DiagnosticInstance item{OBSGetWeakRef(s),{},name,obs_source_enabled(s),{},{}};
        switch(kind){
        case CounterPlugin::Sight:
            item.plugin="Sight";
            lines<<""<<"Sight — "+label;
            lines.append(counterLines(handler,"sight_tracking_capture_stats_v1","Tracking buffers",
                {{"captures","Submitted captures"},{"growths","Buffer growths"}},&item.metrics));
            lines.append(counterLines(handler,"sight_tracking_shared_capture_stats_v1","Shared image capture",
                {{"direct","Direct captures"},{"shared","Shared captures"},{"scaled","Resampled captures"},{"full","Full-resolution renders"}},&item.metrics));
            lines<<sightInference(handler,item);
            break;
        case CounterPlugin::SightCutout:
            item.plugin="Sight Cutout";
            lines<<""<<"Sight Cutout — "+label;
            lines.append(counterLines(handler,"sight_longpipe_warp_stats_v1","Longpipe warp",
                {{"gpu_warps","CUDA warps"},{"cpu_warps","CPU warps"},{"memory_denials","Reported VRAM admission denials"}},&item.metrics));
            lines.append(counterLines(handler,"sight_longpipe_audio_pressure_v1","Audio pressure",
                {{"skips","Audio pressure skips"}},&item.metrics));
            lines.append(counterLines(handler,"sight_longpipe_warp_admission_v1","Longpipe admission",
                {{"retries","Warp lease retry attempts"},{"recovered","Warps recovered by retry"},
                 {"busy_fallbacks","Busy lease CPU fallbacks"}},&item.metrics));
            lines<<sightInference(handler,item);
            break;
        case CounterPlugin::SightInference:
            item.plugin="Sight";lines<<""<<"Sight — "+label<<sightInference(handler,item);break;
        case CounterPlugin::SightGenerator:
            item.plugin="Sight Generator";lines<<""<<item.plugin+" — "+label<<generatorInference(handler,item);break;
        case CounterPlugin::SightLiveDiffusion:
            item.plugin="Sight Live Diffusion";lines<<""<<item.plugin+" — "+label<<liveDiffusionInference(handler,item);break;
        case CounterPlugin::SoundDac:
            item.plugin="Sound DAC";lines<<""<<item.plugin+" — "+label<<soundInference(handler,item,"sound_dac_native_v1","processing_ms");break;
        case CounterPlugin::SoundDac44:
            item.plugin="Sound DAC44";lines<<""<<item.plugin+" — "+label<<soundInference(handler,item,"sound_dac44_native_v1","processing_ms");
            lines.append(counterLines(handler,"sound_dac44_pipeline_faults_v1","DAC44 pipeline faults",
                {{"input_overflows","Input overflows"},{"wet_underruns","Wet underruns"},{"wet_overflows","Wet overflows"},{"timestamp_gaps","Timestamp gaps"}},&item.metrics));
            {const auto history=dac44TransportHistory(handler);lines<<history;item.status+=" · "+history;}
            break;
        case CounterPlugin::SoundDdsp:
            item.plugin="Sound DDSP";lines<<""<<item.plugin+" — "+label<<soundInference(handler,item,"sound_ddsp_status_v1","inference_ms","sound_ddsp_recovery_v1");break;
        case CounterPlugin::SoundRvc:
        case CounterPlugin::SoundRvcStreaming:{
            const bool stream=kind==CounterPlugin::SoundRvcStreaming;
            const char* pipeline=stream?"sound_rvc_streaming_pipeline_faults_v1":"sound_rvc_pipeline_faults_v1";
            item.plugin=stream?"Sound RVC Streaming":"Sound RVC";
            lines<<""<<item.plugin+" — "+label<<soundInference(handler,item,stream?"sound_rvc_streaming_v1":"sound_rvc_native_v1","processing_ms",stream?"sound_rvc_streaming_recovery_v1":"sound_rvc_recovery_v1",stream?"sound_rvc_streaming_fault_v1":"sound_rvc_fault_v1");
            lines.append(counterLines(handler,pipeline,"RVC pipeline faults",
                {{"input_overflows","Input overflows"},{"wet_underruns","Wet underruns"},{"wet_overflows","Wet overflows"},{"timestamp_gaps","Timestamp gaps"}},&item.metrics));
            const auto history=rvcPipelineHistory(handler,pipeline);lines<<history;item.status+=" · "+history;
            break;
        }
        case CounterPlugin::HyperShader:
            item.plugin="HyperShaderFX";
            lines<<""<<"HyperShaderFX — "+label;
            lines.append(counterLines(handler,"hypershader_mp_capture_stats_v1","Native tracking capture",
                {{"busy_skips","Busy capture skips"},{"staged","Staging requests"},{"submitted","Submitted captures"}},&item.metrics));
            lines<<graphReservationLine(handler,item.metrics,result.shaderGraphReserved);
            break;
        case CounterPlugin::EmuLens:
            item.plugin="EmuLensFX";
            lines<<""<<"EmuLensFX — "+label;
            lines.append(counterLines(handler,"emulens_resource_stats_v1","Optical mode switches",
                {{"reused_targets","Retained common targets"}},&item.metrics));
            lines<<ownedTextureLine(handler,item.metrics);
            break;
        default:break;
        }
        item.recovery=readRecovery(s);
        if(!item.plugin.isEmpty())result.instances.append(item);
    }
    result.truncated=result.truncated||selected.truncated;
    if(selected.truncated)lines<<"Inference/tracking/optics list limited to 128 instances.";
    result.details=lines.join('\n');
    return result;
}
inline QString pluginDiagnosticsText(){return pluginDiagnosticsSnapshot().details;}
}
