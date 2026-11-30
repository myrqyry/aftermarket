#pragma once
#include <obs.hpp>
#include <QStringList>
#include <vector>
#include <cstring>

namespace augment {
inline bool activeMediaSource(obs_source_t *source){
    if(!source||obs_obj_is_private(source)||obs_source_removed(source)||
       !obs_source_enabled(source)||!obs_source_active(source))return false;
    const char *id=obs_source_get_unversioned_id(source);
    return id&&(!std::strcmp(id,"streaming_media_youtube")||
                !std::strcmp(id,"streaming_media_audio"));
}
inline QStringList activeMediaIssues(){
    // Never invoke a foreign proc under OBS's enumeration lock.
    std::vector<OBSSourceAutoRelease> sources;
    obs_enum_sources([](void*p,obs_source_t*s){
        auto &list=*static_cast<std::vector<OBSSourceAutoRelease>*>(p);
        if(activeMediaSource(s))
            if(auto *ref=obs_source_get_ref(s))list.emplace_back(ref);
        return list.size()<128;
    },&sources);
    QStringList issues;
    for(const auto &source:sources){
        if(!activeMediaSource(source))continue;
        calldata_t call;calldata_init(&call);
        const char *phase=nullptr;long long age=-1;
        QString issue;
        if(proc_handler_call(obs_source_get_proc_handler(source),
                             "streaming_media_playback_health_v1",&call)&&
           calldata_get_string(&call,"phase",&phase)&&phase&&
           calldata_get_int(&call,"sampleAgeMs",&age)&&age>=0&&age<=2000){
            if(!std::strcmp(phase,"clock_stalled"))issue="VOD clock stalled";
            else if(!std::strcmp(phase,"startup_stalled"))issue="VOD startup stalled";
            else if(!std::strcmp(phase,"recovering"))issue="Recovering";
            else if(!std::strcmp(phase,"error"))issue="Playback error";
        }
        calldata_free(&call);
        if(!issue.isEmpty()&&activeMediaSource(source))
            issues.append(QString::fromUtf8(obs_source_get_name(source)).left(120)
                          .replace('\n',' ').replace('\r',' ')+" — "+issue);
    }
    return issues;
}
}
