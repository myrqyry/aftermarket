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
