#pragma once
#include <obs.hpp>
#include <QStringList>
#include <QList>
#include <optional>
#include <vector>
#include <cstring>
namespace augment {
struct CacheDiagnostic {
    QString name,state,reason;
    bool enabled=false,available=false;
    uint64_t hits=0,captures=0,bypasses=0,bytes=0;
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
}
