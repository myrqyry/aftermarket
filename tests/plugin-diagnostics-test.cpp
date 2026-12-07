#include "plugin-diagnostics.h"
#include <QCoreApplication>
#include <iostream>
#include <chrono>
#include <thread>
#include <graphics/vec4.h>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<" "<<#x<<"\n";return 1;}}while(0)
namespace {
const char *name(void*){return "Diagnostics fixture";}
void *create(obs_data_t*,obs_source_t*s){return s;}
void destroy(void*){}
static int wrongCalls=0;
static bool malformed=false;
void *counterSource(obs_data_t*,obs_source_t*s){
    const std::string id=obs_source_get_id(s);
    auto *h=obs_source_get_proc_handler(s);
    if(id=="lll.sight.unified_tracking_filter"){
        proc_handler_add(h,"void sight_tracking_capture_stats_v1(out int captures, out int growths)",
            [](void*,calldata_t*c){calldata_set_int(c,"captures",120);calldata_set_int(c,"growths",4);},nullptr);
        proc_handler_add(h,"void sight_tracking_shared_capture_stats_v1(out int direct, out int shared, out int scaled, out int full)",
            [](void*,calldata_t*c){calldata_set_int(c,"direct",20);calldata_set_int(c,"shared",malformed?-1:100);calldata_set_int(c,"scaled",80);if(!malformed)calldata_set_int(c,"full",110);},nullptr);
        proc_handler_add(h,"void sight_inference_status_v1(out string phase, out string backend, out string health, out string error, out int successes, out int failures, out float last_ms)",
            [](void*,calldata_t*c){calldata_set_string(c,"phase","loaded");calldata_set_string(c,"backend","LiteRT GPU");calldata_set_string(c,"health","recent");calldata_set_string(c,"error","");calldata_set_int(c,"successes",42);calldata_set_int(c,"failures",malformed?-1:1);calldata_set_float(c,"last_ms",12.5);},nullptr);
    }else if(id=="lll.sight.native_sd_live_filter"){
        proc_handler_add(h,"void sight_native_sd_live_status_v1(out string status, out string error, out string backend, out bool loaded, out int sequence)",
            [](void*,calldata_t*c){calldata_set_string(c,"status","failed");calldata_set_string(c,"error","Interrupted initialization");calldata_set_string(c,"backend","CUDA0");calldata_set_bool(c,"loaded",false);calldata_set_int(c,"sequence",malformed?-1:0);},nullptr);
        proc_handler_add(h,"void mqr_inference_recovery_v1(in bool execute, in int revision, in bool confirm, out bool available, out bool clear_required, out int current_revision, out bool accepted)",
            [](void*,calldata_t*c){calldata_set_bool(c,"available",true);calldata_set_bool(c,"clear_required",true);calldata_set_int(c,"current_revision",3);calldata_set_bool(c,"accepted",calldata_bool(c,"execute")&&calldata_bool(c,"confirm")&&calldata_int(c,"revision")==3);},nullptr);
    }else if(id=="lll.sound.stts_rvc_filter"){
        const std::string label=obs_source_get_name(s);
        proc_handler_add(h,"void sound_rvc_native_v1(out string status, out int hops, out float processing_ms, out int delay_ms)",[](void*data,calldata_t*c){const std::string label=obs_source_get_name(static_cast<obs_source_t*>(data));calldata_set_string(c,"status",label=="Recovered RVC"||label=="Empty RVC"?"ready":"error");calldata_set_int(c,"hops",0);calldata_set_float(c,"processing_ms",0);calldata_set_int(c,"delay_ms",1500);},s);
        proc_handler_add(h,"void sound_rvc_fault_v1(out string code)",[](void*data,calldata_t*c){if(!malformed)calldata_set_string(c,"code",std::string(obs_source_get_name(static_cast<obs_source_t*>(data)))=="Gap RVC"?"timestamp_gap":"gpu_headroom");},s);
        if(label=="Legacy RVC")return s;
        proc_handler_add(h,"void sound_rvc_pipeline_faults_v1(out int input_overflows, out int wet_underruns, out int wet_overflows, out int timestamp_gaps, out string last_fault)",[](void*data,calldata_t*c){const std::string label=obs_source_get_name(static_cast<obs_source_t*>(data));calldata_set_int(c,"input_overflows",0);calldata_set_int(c,"wet_underruns",malformed?-1:label=="Empty RVC"?0:3);calldata_set_int(c,"wet_overflows",0);calldata_set_int(c,"timestamp_gaps",label=="Gap RVC"?1:0);calldata_set_string(c,"last_fault",malformed?"unrecognized":label=="Empty RVC"?"none":label=="Gap RVC"?"timestamp_gap":"wet_underrun");},s);
    }else if(id=="lll.sound.stts_rvc_streaming_filter"){
        proc_handler_add(h,"void sound_rvc_streaming_v1(out string status, out int hops, out float processing_ms, out int delay_ms)",[](void*data,calldata_t*c){const std::string label=obs_source_get_name(static_cast<obs_source_t*>(data));calldata_set_string(c,"status",label=="Recovered stream"?"ready":"error");calldata_set_int(c,"hops",42);calldata_set_float(c,"processing_ms",51.5);calldata_set_int(c,"delay_ms",450);},s);
        proc_handler_add(h,"void sound_rvc_streaming_fault_v1(out string code)",[](void*,calldata_t*c){if(!malformed)calldata_set_string(c,"code","gpu_headroom");},nullptr);
        proc_handler_add(h,"void sound_rvc_streaming_recovery_v1(out int automatic_retries)",[](void*,calldata_t*c){calldata_set_int(c,"automatic_retries",1);},nullptr);
        proc_handler_add(h,"void sound_rvc_streaming_pipeline_faults_v1(out int input_overflows, out int wet_underruns, out int wet_overflows, out int timestamp_gaps, out string last_fault)",[](void*,calldata_t*c){calldata_set_int(c,"input_overflows",0);calldata_set_int(c,"wet_underruns",malformed?-1:0);calldata_set_int(c,"wet_overflows",0);calldata_set_int(c,"timestamp_gaps",1);calldata_set_string(c,"last_fault","timestamp_gap");},nullptr);
        proc_handler_add(h,"void mqr_inference_recovery_v1(in bool execute, in int revision, in bool confirm, out bool available, out bool clear_required, out int current_revision, out bool accepted)",[](void*data,calldata_t*c){bool failed=std::string(obs_source_get_name(static_cast<obs_source_t*>(data)))!="Recovered stream";calldata_set_bool(c,"available",failed);calldata_set_bool(c,"clear_required",false);calldata_set_int(c,"current_revision",7);calldata_set_bool(c,"accepted",failed&&calldata_bool(c,"execute")&&calldata_int(c,"revision")==7);},s);
        // A streaming producer must never be queried using the legacy contract.
        proc_handler_add(h,"void sound_rvc_native_v1(out string status)",[](void*,calldata_t*){++wrongCalls;},nullptr);
    }else if(id=="lll.sound.dac_filter"){
        proc_handler_add(h,"void sound_dac_native_v1(out string status, out int hops, out float processing_ms, out int delay_ms, out int applied_token_mode)",
            [](void*,calldata_t*c){calldata_set_string(c,"status","waiting_gpu");calldata_set_int(c,"hops",0);calldata_set_float(c,"processing_ms",0);calldata_set_int(c,"delay_ms",400);},nullptr);
    }else if(id=="lll.sound.dac44_filter"){
        const std::string label=obs_source_get_name(s);
        proc_handler_add(h,"void sound_dac44_native_v1(out string status, out int hops, out float processing_ms, out int delay_ms)",
            [](void*data,calldata_t*c){calldata_set_string(c,"status",static_cast<obs_source_t*>(data)&&std::string(obs_source_get_name(static_cast<obs_source_t*>(data)))=="Recovered DAC44"?"ready":"error");calldata_set_int(c,"hops",23);calldata_set_float(c,"processing_ms",54.);calldata_set_int(c,"delay_ms",480);},s);
        if(label=="Legacy DAC44")return s;
        proc_handler_add(h,"void sound_dac44_pipeline_faults_v1(out int input_overflows, out int wet_underruns, out int wet_overflows, out int timestamp_gaps)",
            [](void*,calldata_t*c){calldata_set_int(c,"input_overflows",0);calldata_set_int(c,"wet_underruns",malformed?-1:2);calldata_set_int(c,"wet_overflows",0);calldata_set_int(c,"timestamp_gaps",1);},nullptr);
        proc_handler_add(h,"void sound_dac44_transport_failure_v1(out string reason, out string stage, out int sequence, out int bytes, out int errno_value, out float elapsed_ms, out bool warm, out int revision)",
            [](void*data,calldata_t*c){const auto label=std::string(obs_source_get_name(static_cast<obs_source_t*>(data)));
                calldata_set_string(c,"reason",label=="Empty DAC44"?"":"deadline");calldata_set_string(c,"stage",label=="Empty DAC44"?"":"reply_header");calldata_set_int(c,"sequence",label=="Empty DAC44"?0:24);calldata_set_int(c,"bytes",0);calldata_set_int(c,"errno_value",0);calldata_set_float(c,"elapsed_ms",malformed?-1.:85.587);calldata_set_bool(c,"warm",false);calldata_set_int(c,"revision",label=="Empty DAC44"?0:1);},s);
    }else if(id=="lll.sight.u2net_filter"){
        if(std::string(obs_source_get_name(s))=="Legacy cutout")return s;
        proc_handler_add(h,"void sight_longpipe_warp_stats_v1(out int gpu_warps, out int cpu_warps, out int memory_denials)",
            [](void*,calldata_t*c){calldata_set_int(c,"gpu_warps",7);calldata_set_int(c,"cpu_warps",12);calldata_set_int(c,"memory_denials",malformed?-1:3);},nullptr);
        proc_handler_add(h,"void sight_longpipe_audio_pressure_v1(out int skips)",[](void*,calldata_t*c){calldata_set_int(c,"skips",malformed?-1:9);},nullptr);
        proc_handler_add(h,"void sight_longpipe_warp_admission_v1(out int retries, out int recovered, out int busy_fallbacks)",
            [](void*,calldata_t*c){calldata_set_int(c,"retries",5);calldata_set_int(c,"recovered",malformed?-1:2);calldata_set_int(c,"busy_fallbacks",1);},nullptr);
    }else if(id=="hypershader_filter"){
        proc_handler_add(h,"void hypershader_mp_capture_stats_v1(out int busy_skips, out int staged, out int submitted)",
            [](void*,calldata_t*c){calldata_set_int(c,"busy_skips",90);calldata_set_int(c,"staged",120);calldata_set_int(c,"submitted",119);},nullptr);
        proc_handler_add(h,"void hypershader_graph_budget_v1(out int reserved_bytes, out int module_reserved_bytes)",
            [](void*,calldata_t*c){calldata_set_int(c,"reserved_bytes",malformed?-1:131072);calldata_set_int(c,"module_reserved_bytes",malformed?-1:262144);},nullptr);
    }else if(id=="emulens"){
        proc_handler_add(h,"void emulens_resource_stats_v1(out int reused_targets)",
            [](void*,calldata_t*c){calldata_set_int(c,"reused_targets",42);},nullptr);
        proc_handler_add(h,"void mqr_texture_memory_v1(out int owned_color_bytes)",
            [](void*,calldata_t*c){calldata_set_int(c,"owned_color_bytes",malformed?-1:196608);},nullptr);
    }else{
        proc_handler_add(h,"void hypershader_mp_capture_stats_v1(out int busy_skips, out int staged, out int submitted)",
            [](void*,calldata_t*c){++wrongCalls;calldata_set_int(c,"busy_skips",-1);},nullptr);
    }
    return s;
}

uint32_t dim(void*){return 64;}
void render(void*,gs_effect_t*){
    auto *e=obs_get_base_effect(OBS_EFFECT_SOLID);
    vec4 color;vec4_set(&color,.25f,.5f,.75f,1.f);
    gs_effect_set_vec4(gs_effect_get_param_by_name(e,"color"),&color);
    while(gs_effect_loop(e,"Solid"))gs_draw_sprite(nullptr,0,64,64);
}
void output(void*,video_data*){}
}
int main(int argc,char**argv){
 QCoreApplication app(argc,argv);
 CHECK(obs_startup("en-US",nullptr,nullptr));
 CHECK(augment::renderloomDiagnostics().rows.isEmpty());
 if(argc==1){
    // A filter with the known ID but no versioned procedures models an
    // older/unavailable producer. Never synthesize zero telemetry.
    obs_source_info i{};i.id="renderloom_frame_reuse";i.type=OBS_SOURCE_TYPE_FILTER;
    i.get_name=name;i.create=create;i.destroy=destroy;
    obs_register_source(&i);
    auto *f=obs_source_create_private(i.id,"Legacy cache",nullptr);CHECK(f);
    auto unavailable=augment::renderloomDiagnostics();
    CHECK(unavailable.rows.size()==1&&!unavailable.rows[0].available&&!unavailable.budget);
    CHECK(unavailable.text().contains("Telemetry unavailable"));
    obs_source_release(f);
    obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
    CHECK(augment::renderloomDiagnostics().rows.isEmpty());
    // Older or absent priority peer is distinct from a known zero allowance.
    obs_source_info priority=i;priority.id="renderloom_frame_reuse"; // same registered type; attach fixture procs to instance below
    auto *p=obs_source_create_private(priority.id,"Priority cache",nullptr);CHECK(p);
    auto *h=obs_source_get_proc_handler(p);
    proc_handler_add(h,"void renderloom_cache_budget_v1(out int reserved_bytes, out int limit_bytes)",
        [](void*,calldata_t*c){calldata_set_int(c,"reserved_bytes",16384);calldata_set_int(c,"limit_bytes",268435456);},nullptr);
    proc_handler_add(h,"void renderloom_cache_priority_v1(out bool peer_available, out int effective_limit_bytes)",
        [](void*,calldata_t*c){calldata_set_bool(c,"peer_available",!malformed);calldata_set_int(c,"effective_limit_bytes",0);},nullptr);
    auto priorityReport=augment::renderloomDiagnostics();
    CHECK(priorityReport.budget&&priorityReport.budget->priorityLimit==0);
    malformed=true;priorityReport=augment::renderloomDiagnostics();
    CHECK(priorityReport.budget&&!priorityReport.budget->priorityLimit);malformed=false;
    obs_source_release(p);obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
    CHECK(augment::renderloomDiagnostics().rows.isEmpty());
    const char* ids[]={"lll.sight.unified_tracking_filter","hypershader_filter","emulens","unrelated_filter","lll.sight.u2net_filter","lll.sound.dac_filter","lll.sight.native_sd_live_filter","lll.sound.stts_rvc_filter","lll.sound.dac44_filter","lll.sound.stts_rvc_streaming_filter"};
    std::vector<obs_source_t*> instances;
    for(const auto *id:ids){
        obs_source_info counter=i;counter.id=id;counter.create=counterSource;
        obs_register_source(&counter);
        auto *instance=obs_source_create_private(id,id,nullptr);CHECK(instance);
        instances.push_back(instance);
    }
    obs_source_set_enabled(instances[1],false);
    auto *legacy=obs_source_create_private("lll.sight.u2net_filter","Legacy cutout",nullptr);
    CHECK(legacy);
    instances.push_back(legacy);
    for(const auto*label:{"Legacy DAC44","Recovered DAC44","Empty DAC44"}){
        auto*extra=obs_source_create_private("lll.sound.dac44_filter",label,nullptr);CHECK(extra);instances.push_back(extra);
    }
    for(const auto*label:{"Legacy RVC","Recovered RVC","Empty RVC","Gap RVC"}){
        auto*extra=obs_source_create_private("lll.sound.stts_rvc_filter",label,nullptr);CHECK(extra);instances.push_back(extra);
    }
    auto*stream=obs_source_create_private("lll.sound.stts_rvc_streaming_filter","Recovered stream",nullptr);CHECK(stream);instances.push_back(stream);
    const auto snapshot=augment::pluginDiagnosticsSnapshot();
    CHECK(snapshot.instances.size()==18);
    for(const auto &instance:snapshot.instances){
        CHECK(instance.identity);
        if(instance.plugin=="Sight")CHECK(instance.metrics.size()>=6&&instance.metrics[0].value==120&&instance.metrics[3].value==100);
        if(instance.plugin=="Sight Live Diffusion"){
            CHECK(instance.status.contains("Interrupted initialization")&&instance.status.contains("CUDA0")&&instance.metrics.size()==1&&instance.metrics[0].value==0);
            CHECK(instance.recovery.available&&instance.recovery.clearRequired&&instance.recovery.revision==3);
            CHECK(!augment::requestRecovery(instance,false)&&augment::requestRecovery(instance,true));
        }
        if(instance.plugin=="Sight Cutout"){
            CHECK(instance.metrics.size()>=3&&instance.metrics[2].label=="Reported VRAM admission denials");
            if(instance.name=="Legacy cutout")CHECK(!instance.metrics[0].value&&!instance.metrics[1].value&&!instance.metrics[2].value);
            else CHECK(instance.metrics[0].value==7&&instance.metrics[1].value==12&&instance.metrics[2].value==3);
        }
        if(instance.plugin=="Sight Cutout"){
            CHECK(instance.metrics.size()>=4&&instance.metrics[3].label=="Audio pressure skips");
            CHECK(instance.name=="Legacy cutout"?!instance.metrics[3].value:instance.metrics[3].value==9);
            CHECK(instance.metrics.size()>=7&&instance.metrics[4].label=="Warp lease retry attempts"&&instance.metrics[5].label=="Warps recovered by retry"&&instance.metrics[6].label=="Busy lease CPU fallbacks");
            if(instance.name=="Legacy cutout")CHECK(!instance.metrics[4].value&&!instance.metrics[5].value&&!instance.metrics[6].value);
            else CHECK(instance.metrics[4].value==5&&instance.metrics[5].value==2&&instance.metrics[6].value==1);
        }
        if(instance.plugin=="Sound RVC"){
            CHECK(instance.metrics.size()==6&&instance.metrics[3].label=="Wet underruns");
            if(instance.name=="Legacy RVC")CHECK(!instance.metrics[3].value&&instance.status.contains("Pipeline history unavailable"));
            else if(instance.name=="Empty RVC")CHECK(instance.metrics[3].value==0&&instance.status.contains("No recorded pipeline fault"));
            else if(instance.name=="Gap RVC")CHECK(instance.metrics[5].value==1&&instance.status.contains("Timestamp discontinuity")&&instance.status.contains("Last pipeline fault"));
            else CHECK(instance.metrics[3].value==3&&instance.status.contains("Last pipeline fault: Wet underrun"));
            if(instance.name=="Recovered RVC")CHECK(instance.status.startsWith("ready"));
        }
        if(instance.plugin=="Sound RVC Streaming"){
            CHECK(instance.metrics.size()==6&&instance.metrics[0].value==42&&instance.metrics[1].value==1&&instance.metrics[5].value==1);
            CHECK(instance.status.contains("450 ms configured delay")&&instance.status.contains("Last pipeline fault: Timestamp discontinuity"));
            if(instance.name=="Recovered stream")CHECK(instance.status.startsWith("ready")&&!instance.recovery.available&&!instance.status.contains("Insufficient CUDA memory headroom"));
            else CHECK(instance.status.contains("Insufficient CUDA memory headroom")&&instance.recovery.available&&instance.recovery.revision==7&&augment::requestRecovery(instance,false));
        }
        if(instance.plugin=="Sound DAC44"){
            CHECK(instance.metrics.size()==5&&instance.metrics[2].label=="Wet underruns");
            if(instance.name=="Legacy DAC44")CHECK(!instance.metrics[2].value&&instance.status.contains("Transport history unavailable"));
            else {
                CHECK(instance.metrics[2].value==2);
                if(instance.name=="Empty DAC44")CHECK(instance.status.contains("No recorded transport failure"));
                else CHECK(instance.status.contains("Last transport failure")&&instance.status.contains("Deadline")&&instance.status.contains("reply header")&&instance.status.contains("85.6 ms")&&instance.status.contains("revision 1"));
                if(instance.name=="Recovered DAC44")CHECK(instance.status.startsWith("ready"));
            }
        }
        if(instance.plugin=="HyperShaderFX")CHECK(instance.metrics.size()==4&&instance.metrics[0].value==90&&!instance.enabled&&instance.metrics[3].bytes&&instance.metrics[3].value==131072);
        if(instance.plugin=="EmuLensFX")CHECK(instance.metrics.size()==2&&instance.metrics[0].value==42&&instance.metrics[1].bytes&&instance.metrics[1].value==196608);
    }
    CHECK(snapshot.shaderGraphReserved==262144);
    auto report=snapshot.details;
    CHECK(report.contains("Insufficient CUDA memory headroom"));
    CHECK(report.contains("LiteRT GPU")&&report.contains("12.5 ms")&&report.contains("Waiting for GPU admission"));
    CHECK(report.contains("Sight")&&report.contains("Submitted captures: 120")&&report.contains("Buffer growths: 4"));
    CHECK(report.contains("Shared captures: 100")&&report.contains("Resampled captures: 80"));
    CHECK(report.contains("HyperShaderFX")&&report.contains("Busy capture skips: 90")&&report.contains("(disabled)"));
    CHECK(report.contains("EmuLensFX")&&report.contains("Retained common targets: 42")&&wrongCalls==0);
    malformed=true;
    report=augment::pluginDiagnosticsText();
    CHECK(!report.contains("Insufficient CUDA memory headroom"));
    CHECK(report.contains("Shared image capture: unavailable")&&!report.contains("Shared captures: 100"));
    CHECK(report.contains("Inference telemetry unavailable")&&!report.contains("LiteRT GPU"));
    CHECK(report.contains("Submitted captures: 120")&&wrongCalls==0);
    const auto invalid=augment::pluginDiagnosticsSnapshot();
    CHECK(!invalid.shaderGraphReserved);
    for(const auto &instance:invalid.instances)if(instance.plugin=="HyperShaderFX")CHECK(instance.metrics.size()==4&&instance.metrics[3].bytes&&!instance.metrics[3].value);
    for(const auto &instance:invalid.instances)if(instance.plugin=="EmuLensFX")
        CHECK(instance.metrics.size()==2&&instance.metrics[1].bytes&&!instance.metrics[1].value);
    CHECK(report.contains("Owned color textures: unavailable"));
    CHECK(report.contains("Longpipe warp: unavailable")&&!report.contains("CUDA warps: 7"));
    CHECK(report.contains("Audio pressure: unavailable")&&!report.contains("Audio pressure skips: 9"));
    CHECK(report.contains("Longpipe admission: unavailable")&&!report.contains("Warp lease retry attempts: 5"));
    CHECK(report.contains("DAC44 pipeline faults: unavailable")&&!report.contains("Wet underruns: 2"));
    CHECK(!report.contains("85.6 ms"));
    CHECK(report.contains("RVC pipeline faults: unavailable")&&!report.contains("Wet underruns: 3")&&!report.contains("Last pipeline fault: Wet underrun"));
    for(auto *instance:instances)obs_source_release(instance);
    obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
    CHECK(!augment::pluginDiagnosticsText().contains("Submitted captures: 120"));
    obs_shutdown();return 0;
 }
 obs_video_info v{};v.graphics_module="libobs-opengl";v.fps_num=30;v.fps_den=1;
 v.base_width=v.output_width=v.base_height=v.output_height=64;
 v.output_format=VIDEO_FORMAT_BGRA;v.colorspace=VIDEO_CS_709;v.range=VIDEO_RANGE_FULL;
 v.scale_type=OBS_SCALE_BILINEAR;
 CHECK(obs_reset_video(&v)==OBS_VIDEO_SUCCESS);
 obs_module_t *module=nullptr;
 CHECK(obs_open_module(&module,argv[1],".")==MODULE_SUCCESS&&obs_init_module(module));
 obs_source_info i{};i.id="diagnostic_test_input";i.type=OBS_SOURCE_TYPE_INPUT;
 i.output_flags=OBS_SOURCE_VIDEO|OBS_SOURCE_CUSTOM_DRAW|OBS_SOURCE_SRGB;
 i.get_name=name;i.create=create;i.destroy=destroy;i.get_width=dim;i.get_height=dim;i.video_render=render;
 obs_register_source(&i);
 auto *s=obs_source_create(i.id,"Fixture",nullptr,nullptr);
 auto *settings=obs_data_create();obs_data_set_bool(settings,"opaque_opt_in",true);obs_data_set_int(settings,"cadence",2);
 auto *f=obs_source_create("renderloom_frame_reuse","Live cache",settings,nullptr);
 auto *idle=obs_source_create_private("renderloom_frame_reuse","Idle cache",settings);
 obs_data_release(settings);CHECK(s&&f&&idle);
 obs_source_filter_add(s,f);obs_source_filter_add(s,idle);obs_source_set_enabled(idle,false);
 obs_set_output_source(0,s);obs_add_raw_video_callback(nullptr,output,nullptr);
 augment::RenderloomDiagnostics report;
 for(int tries=0;tries<100;++tries){
    report=augment::renderloomDiagnostics();
    if(report.budget&&report.budget->reserved==16384&&report.rows.size()==2){
        bool hit=false;
        for(const auto &r:report.rows)if(r.name=="Live cache"&&r.available&&r.hits>0)hit=true;
        if(hit)break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
 }
 CHECK(report.rows.size()==2&&report.budget&&report.budget->reserved==16384&&report.budget->limit==256ULL*1024*1024);
 bool live=false,disabled=false;
 for(const auto &r:report.rows){
    if(r.name=="Live cache")live=r.available&&r.bytes==16384&&r.hits>0;
    if(r.name=="Idle cache")disabled=!r.enabled;
 }
 std::cout<<report.text().toStdString()<<"\n";
 CHECK(live&&disabled);
 CHECK(report.text().contains("256.0 MiB")&&report.text().contains("Live cache")&&report.text().contains("16.0 KiB"));
 std::cout<<"RENDERLOOM_DIAGNOSTICS rows="<<report.rows.size()<<" reserved="<<report.budget->reserved<<" limit="<<report.budget->limit<<" PASS=1\n";
 obs_remove_raw_video_callback(output,nullptr);obs_set_output_source(0,nullptr);
 obs_source_filter_remove(s,idle);obs_source_filter_remove(s,f);obs_source_release(idle);obs_source_release(f);obs_source_release(s);
 obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
 CHECK(augment::renderloomDiagnostics().rows.isEmpty());
 obs_shutdown();return 0;
}
