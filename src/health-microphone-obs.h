#pragma once
#include "health-stats.h"
#include <obs.hpp>

namespace augment {
// Native slot identity is independent of display-name lookup. Call only
// from the GUI thread after an explicit user action.
inline bool mutedGlobalMic(obs_source_t *source){
    return source&&!obs_source_removed(source)&&obs_source_enabled(source)&&
        (obs_source_get_output_flags(source)&OBS_SOURCE_AUDIO)&&
        obs_source_get_audio_mixers(source)!=0&&obs_source_muted(source);
}
inline bool unmuteGlobalMic(const HealthMicrophone &target,const QString &collection,bool outputActive){
    if(!outputActive||target.slot<3||target.slot>6||target.uuid.isEmpty()||
       target.collection.isEmpty()||target.collection!=collection)return false;
    OBSSourceAutoRelease source=obs_get_output_source(target.slot);
    if(!mutedGlobalMic(source)||QString::fromUtf8(obs_source_get_uuid(source))!=target.uuid||
       QString::fromUtf8(obs_source_get_name(source))!=target.name)return false;
    obs_source_set_muted(source,false);
    return !obs_source_muted(source);
}
}
