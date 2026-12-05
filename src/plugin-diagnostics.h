#pragma once
#include <obs.hpp>
#include <QStringList>
#include <QList>
#include <optional>
#include <vector>
#include <cstring>
#include <initializer_list>
#include <utility>
namespace augment {
struct CacheDiagnostic {
    QString name,state,reason;
    bool enabled=false,available=false;
    uint64_t hits=0,captures=0,bypasses=0,bytes=0;
    OBSWeakSource identity;
};
struct RenderloomDiagnostics {
    struct Budget {uint64_t reserved,limit;};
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
        result.rows.append(row);
    }
    return result;
}

// The contracts below expose independent cumulative counters. A snapshot
// can overlap a render; do not derive exact ratios from different calls.
enum class CounterPlugin {None, Sight, SightCutout, HyperShader, EmuLens};
inline CounterPlugin counterPlugin(obs_source_t *s){
    const char *id=obs_source_get_unversioned_id(s);
    if(!id)return CounterPlugin::None;
    const auto type=obs_source_get_type(s);
    if(type==OBS_SOURCE_TYPE_FILTER){
        if(!std::strcmp(id,"lll.sight.unified_tracking_filter"))return CounterPlugin::Sight;
        if(!std::strcmp(id,"lll.sight.u2net_filter"))return CounterPlugin::SightCutout;
        if(!std::strcmp(id,"emulens"))return CounterPlugin::EmuLens;
        if(!std::strcmp(id,"hypershader_filter"))return CounterPlugin::HyperShader;
    }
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
struct DiagnosticInstance {
    OBSWeakSource identity;
    QString plugin,name;
    bool enabled=false;
    QList<DiagnosticMetric> metrics;
    QString status;
};
struct DiagnosticSnapshot {
    QList<DiagnosticInstance> instances;
    std::optional<RenderloomDiagnostics::Budget> budget;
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
    if(selected.refs.empty())lines<<"No supported tracking or optics instances found.";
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
            break;
        case CounterPlugin::SightCutout:
            item.plugin="Sight Cutout";
            lines<<""<<"Sight Cutout — "+label;
            lines.append(counterLines(handler,"sight_longpipe_warp_stats_v1","Longpipe warp",
                {{"gpu_warps","CUDA warps"},{"cpu_warps","CPU warps"},{"memory_denials","Reported VRAM admission denials"}},&item.metrics));
            break;
        case CounterPlugin::HyperShader:
            item.plugin="HyperShaderFX";
            lines<<""<<"HyperShaderFX — "+label;
            lines.append(counterLines(handler,"hypershader_mp_capture_stats_v1","Native tracking capture",
                {{"busy_skips","Busy capture skips"},{"staged","Staging requests"},{"submitted","Submitted captures"}},&item.metrics));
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
        if(!item.plugin.isEmpty())result.instances.append(item);
    }
    result.truncated=result.truncated||selected.truncated;
    if(selected.truncated)lines<<"Tracking/optics list limited to 128 instances.";
    result.details=lines.join('\n');
    return result;
}
inline QString pluginDiagnosticsText(){return pluginDiagnosticsSnapshot().details;}
}
