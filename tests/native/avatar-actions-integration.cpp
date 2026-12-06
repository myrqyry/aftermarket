// Real optional providers/consumers, no desktop profile or installed module.
#include "action-strip.h"
#include "native-action-bridge.h"
#include "source-actions.h"
#include "source-action.h" // Timeline production dispatcher
#include <obs-module.h>
#include <graphics/graphics.h>
#include <QApplication>
#include <QTemporaryDir>
#include <algorithm>
#include <chrono>
#include <thread>
#include <iostream>
#include <vector>
#include <cstring>
#include <memory>
using Frame=std::vector<uint8_t>;
constexpr unsigned W=512,H=768;
static Frame draw(obs_source_t* source){
    Frame out;
    obs_enter_graphics();
    auto* rt=gs_texrender_create(GS_RGBA,GS_ZS_NONE);
    if(rt&&gs_texrender_begin(rt,W,H)){
        vec4 clear{};gs_clear(GS_CLEAR_COLOR,&clear,0,0);
        gs_projection_push();gs_matrix_push();gs_matrix_identity();gs_ortho(0,float(W),0,float(H),-100,100);
        gs_blend_state_push();gs_enable_blending(true);
        gs_blend_function(GS_BLEND_ONE,GS_BLEND_INVSRCALPHA);
        obs_source_video_render(source);
        gs_blend_state_pop();gs_matrix_pop();gs_projection_pop();gs_texrender_end(rt);
        auto* stage=gs_stagesurface_create(W,H,GS_RGBA);
        if(stage){
            gs_stage_texture(stage,gs_texrender_get_texture(rt));
            uint8_t* p=nullptr;uint32_t stride=0;
            if(gs_stagesurface_map(stage,&p,&stride)){
                if(stride>=W*4){out.resize(W*H*4);for(unsigned y=0;y<H;++y)memcpy(out.data()+y*W*4,p+y*stride,W*4);}
                gs_stagesurface_unmap(stage);
            }gs_stagesurface_destroy(stage);
        }
    }
    if(rt)gs_texrender_destroy(rt);
    obs_leave_graphics();return out;
}
static size_t visible(const Frame& f){size_t n=0;for(size_t i=3;i<f.size();i+=4)n+=f[i]>80;return n;}
static size_t changed(const Frame& a,const Frame& b){if(a.size()!=b.size()||a.empty())return 0;size_t n=0;for(size_t i=0;i<a.size();i+=4){bool diff=false;for(size_t c=0;c<4;++c)diff|=std::abs(int(a[i+c])-int(b[i+c]))>12;n+=diff;}return n;}

using Source=std::unique_ptr<obs_source_t,decltype(&obs_source_release)>;
static bool wait(obs_source_t* source,Frame& f,const auto& predicate){
    for(int i=0;i<150;++i){
        f=draw(source);
        if(predicate(f))return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(45));
    }
    return false;
}
static int qualify(const char* model,const char* oldModel){
    auto make=[&](const char* name){
        auto* c=obs_data_create();
        obs_data_set_string(c,"model_path",model);obs_data_set_string(c,"face_channel","avatar-integration-unused");
        obs_data_set_int(c,"width",W);obs_data_set_int(c,"height",H);obs_data_set_bool(c,"idle",false);
        Source source(obs_source_create("lll.sight.native_p2lrt_source",name,c,nullptr),obs_source_release);
        obs_data_release(c);return source;
    };
    auto a=make("Avatar A"),b=make("Avatar B");
    if(!a||!b)return 1;
    Frame neutral,other,pose;
    if(!wait(a.get(),neutral,[](const Frame& f){return visible(f)>3000;})||
       !wait(b.get(),other,[](const Frame& f){return visible(f)>3000;}))return 2;
    auto refresh=[&]{draw(a.get());draw(b.get());};
    auto moved=[&](obs_source_t* target,const Frame& base){
        return wait(target,pose,[&](const Frame& f){return visible(f)>3000&&changed(base,f)>500;});
    };
    auto clear=[&](obs_source_t* target,const Frame& base){
        return wait(target,pose,[&](const Frame& f){return visible(f)>3000&&changed(base,f)<20;});
    };
    bool ok=true;
    auto check=[&](const char* name,bool passed){ok&=passed;std::cout<<"AVATARCHECK "<<name<<"="<<passed<<std::endl;};
    augment::SourceActionCatalog catalog;
    auto commands=catalog.discover("fixture");
    auto select=[&](QString label,QString name){
        for(const auto& c:commands)if(c.label==label&&c.group.startsWith(name+" ·"))return c.id;
        return QString{};
    };
    const auto cmd=select("Greet","Avatar A");
    check("catalog_exact_sources",commands.size()==8&&!cmd.isEmpty()&&!select("Greet","Avatar B").isEmpty());
    check("discovery_inert",changed(neutral,draw(a.get()))<20&&changed(other,draw(b.get()))<20);
    refresh();
    check("wrong_collection",!catalog.run(cmd,"wrong"));
    check("command_admitted",catalog.run(cmd,"fixture"));
    check("command_target",moved(a.get(),neutral)&&changed(other,draw(b.get()))<20);
    check("command_recovers",clear(a.get(),neutral));
    // Persistent hotkey binding is source UUID plus registered name, not
    // runtime numeric key or mutable display name.
    augment::NativeActionBridge bridge;
    auto binding=augment::NativeActionBridge::binding("source",obs_source_get_uuid(b.get()),"sight.p2l.bow");
    auto choices=bridge.enumerateHotkeys();
    check("hotkey_discovered",std::any_of(choices.begin(),choices.end(),[&](const auto& c){return c.binding==binding&&c.label=="Bow"&&c.group.contains("Avatar B");}));
    QTemporaryDir config;
    if(!config.isValid())return 3;
    augment::ActionStrip strip(config.filePath("strip.json"),{},[&]{return bridge.enumerateHotkeys();},[&](const QString& id){return bridge.triggerHotkey(id);});
    check("strip_binding",strip.addItem({"avatar-bow","hotkey",binding,"Bow B"}));
    obs_source_set_name(b.get(),"Avatar B renamed");
    refresh();
    obs_hotkey_enable_callback_rerouting(true);
    check("strip_trigger",strip.trigger("avatar-bow"));
    obs_hotkey_enable_callback_rerouting(false);
    check("strip_target_after_rename",moved(b.get(),other)&&changed(neutral,draw(a.get()))<20);
    check("strip_recovers",clear(b.get(),other));
    // Timeline's real serialized binding and rediscovery/dispatch code.
    NativeSourceAction::Binding timeline;
    for(const auto& c:NativeSourceAction::choices())
        if(c.binding.uuid==QString::fromUtf8(obs_source_get_uuid(a.get()))&&c.binding.id=="gesture.cheer")timeline=c.binding;
    auto decoded=NativeSourceAction::decode(NativeSourceAction::encode(timeline));
    check("timeline_serialized_binding",decoded.has_value()&&NativeSourceAction::available(*decoded));
    refresh();
    check("timeline_dispatch",decoded&&NativeSourceAction::dispatch(*decoded));
    check("timeline_target",moved(a.get(),neutral)&&changed(other,draw(b.get()))<20);
    check("timeline_recovers",clear(a.get(),neutral));
    std::this_thread::sleep_for(std::chrono::milliseconds(650));
    check("hidden_rejects",!catalog.run(cmd,"fixture")&&decoded&&!NativeSourceAction::dispatch(*decoded));
    auto* c=obs_data_create();
    obs_data_set_string(c,"model_path",oldModel);obs_source_update(a.get(),c);obs_data_release(c);
    // obs_source_update is asynchronous for a video source. Observe the
    // new generation rather than accidentally checking the old frame.
    check("old_rig_renders",wait(a.get(),pose,[&](const Frame& f){
        return visible(f)>3000&&changed(neutral,f)>1000&&NativeSourceAction::descriptors(a.get()).isEmpty();
    }));
    check("reload_unadvertises",!catalog.run(cmd,"fixture"));
    check("old_rig_no_social_actions",NativeSourceAction::descriptors(a.get()).isEmpty()&&decoded&&!NativeSourceAction::available(*decoded));
    obs_source_remove(b.get());
    check("removed_hotkey_rejects",!strip.trigger("avatar-bow"));
    obs_source_remove(a.get());
    check("removed_command_rejects",!catalog.run(cmd,"fixture"));
    return ok?0:4;
}
int main(int argc,char** argv){
    QApplication app(argc,argv);
    if(argc!=5||!obs_startup("en-US",nullptr,nullptr))return 10;
    obs_video_info v{};v.graphics_module="libobs-opengl";v.fps_num=30;v.fps_den=1;
    v.base_width=W;v.base_height=H;v.output_width=W;v.output_height=H;v.output_format=VIDEO_FORMAT_RGBA;v.scale_type=OBS_SCALE_DISABLE;
    obs_audio_info audio{};audio.samples_per_sec=48000;audio.speakers=SPEAKERS_STEREO;
    if(!obs_reset_audio(&audio)||obs_reset_video(&v)!=OBS_VIDEO_SUCCESS){obs_shutdown();return 11;}
    obs_module_t* module=nullptr;
    if(obs_open_module(&module,argv[1],argv[2])!=MODULE_SUCCESS||!obs_init_module(module)){obs_shutdown();return 12;}
    int rc=qualify(argv[3],argv[4]);obs_shutdown();return rc;
}
