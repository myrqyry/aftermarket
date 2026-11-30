#include "media-health.h"
#include <QCoreApplication>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<" "<<#x<<"\n";return 1;}}while(0)
static const char *phase="clock_stalled";
static long long age=100;
static bool emitAge=true;
static int calls=0;
static void sample(void*,calldata_t*c){
    ++calls;
    calldata_set_string(c,"phase",phase);
    if(emitAge)calldata_set_int(c,"sampleAgeMs",age);
}
static const char *name(void*){return "Health fixture";}
static void *create(obs_data_t*,obs_source_t*s){
    proc_handler_add(obs_source_get_proc_handler(s),
        "void streaming_media_playback_health_v1(out string phase, out int sampleAgeMs)",
        sample,nullptr);
    return s;
}
static void destroy(void*){}
int main(int argc,char**argv){
    QCoreApplication app(argc,argv);
    CHECK(obs_startup("en-US",nullptr,nullptr));
    obs_source_info i{};i.id="streaming_media_youtube";i.type=OBS_SOURCE_TYPE_INPUT;
    i.output_flags=OBS_SOURCE_ASYNC_VIDEO;i.get_name=name;i.create=create;i.destroy=destroy;
    obs_register_source(&i);
    auto*s=obs_source_create(i.id,"Camera feed",nullptr,nullptr);
    auto*p=obs_source_create_private(i.id,"Private",nullptr);
    CHECK(s&&p);
    obs_source_inc_active(p);
    CHECK(augment::activeMediaIssues().isEmpty()&&calls==0);
    obs_source_inc_showing(s);
    CHECK(augment::activeMediaIssues().isEmpty()&&calls==0);
    obs_source_inc_active(s);
    CHECK(augment::activeMediaIssues()==QStringList{"Camera feed — VOD clock stalled"});
    phase="startup_stalled";CHECK(augment::activeMediaIssues()==QStringList{"Camera feed — VOD startup stalled"});
    phase="recovering";CHECK(augment::activeMediaIssues()==QStringList{"Camera feed — Recovering"});
    phase="error";CHECK(augment::activeMediaIssues()==QStringList{"Camera feed — Playback error"});
    age=2001;CHECK(augment::activeMediaIssues().isEmpty());
    age=100;emitAge=false;CHECK(augment::activeMediaIssues().isEmpty());
    emitAge=true;phase="live_unverified";CHECK(augment::activeMediaIssues().isEmpty());
    phase="paused";CHECK(augment::activeMediaIssues().isEmpty());
    phase="unknown";CHECK(augment::activeMediaIssues().isEmpty());
    phase="clock_stalled";obs_source_set_enabled(s,false);
    CHECK(augment::activeMediaIssues().isEmpty());
    obs_source_set_enabled(s,true);obs_source_dec_active(s);
    CHECK(augment::activeMediaIssues().isEmpty());
    obs_source_dec_showing(s);obs_source_dec_active(p);
    obs_source_release(s);obs_source_release(p);
    obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
    obs_shutdown();
}
