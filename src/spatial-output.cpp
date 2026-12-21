#include "spatial-output.h"
#include "spatial-render.h"
#include <obs-module.h>
#include "shared-synapse/program_color_v1.h"
#include <graphics/graphics.h>
#include <QImage>
#include <QTimer>
#include <QElapsedTimer>
#include <atomic>
#include <cmath>
namespace {
std::atomic<int32_t> lastProgramColor{-1};
}
MODULE_EXPORT int32_t aftermarket_program_color_v1(void){
    return lastProgramColor.load(std::memory_order_relaxed);
}
namespace augment {
namespace {
constexpr char sourceId[]="aftermarket_private_live_ink";
struct Frame { QImage image; QSize canvas; };
struct Shared {
    std::shared_ptr<const Frame> frame;
    std::atomic<bool> enabled{false};
};
// Only the GUI thread creates the private instance. No settings or pointers
// are serialized into the scene collection.
thread_local std::shared_ptr<Shared> creating;
// One explicit sample of the rendered program texture; no continuous readback.
struct PixelRequest {
    QPointF normalized;
    std::atomic<int> result{-1};
};
void capturePixel(void *opaque){
    auto &request=*static_cast<PixelRequest*>(opaque);
    if(request.result.load(std::memory_order_relaxed)!=-1)return;
    int result=-2;
    auto *tex=obs_get_main_texture();
    if(tex){
        const auto format=gs_texture_get_color_format(tex);
        const bool bgra=format==GS_BGRA||format==GS_BGRA_UNORM;
        if(bgra||format==GS_RGBA||format==GS_RGBA_UNORM){
            const uint32_t w=gs_texture_get_width(tex),h=gs_texture_get_height(tex);
            if(w&&h){
                auto *small=gs_texture_create(1,1,format,1,nullptr,0);
                auto *stage=gs_stagesurface_create(1,1,format);
                if(small&&stage){
                    const auto x=qMin(w-1,uint32_t(request.normalized.x()*w));
                    const auto y=qMin(h-1,uint32_t(request.normalized.y()*h));
                    gs_copy_texture_region(small,0,0,tex,x,y,1,1);
                    gs_stage_texture(stage,small);
                    uint8_t *data=nullptr;uint32_t stride=0;
                    if(gs_stagesurface_map(stage,&data,&stride)){
                        if(data&&stride>=4)result=(int(data[bgra?2:0])<<16)|(int(data[1])<<8)|int(data[bgra?0:2]);
                        gs_stagesurface_unmap(stage);
                    }
                }
                if(stage)gs_stagesurface_destroy(stage);
                if(small)gs_texture_destroy(small);
            }
        }
    }
    request.result.store(result,std::memory_order_release);
}
struct Render {
    std::shared_ptr<Shared> shared;
    std::shared_ptr<const Frame> uploaded;
    gs_texture_t *texture=nullptr;
};
void *create(obs_data_t *,obs_source_t *){
    if(!creating)return nullptr;
    return new Render{creating,{},nullptr};
}
void destroy(void *opaque){
    auto *r=static_cast<Render*>(opaque);
    obs_enter_graphics();gs_texture_destroy(r->texture);obs_leave_graphics();
    delete r;
}
uint32_t width(void *opaque){
    auto f=std::atomic_load(&static_cast<Render*>(opaque)->shared->frame);
    return f?uint32_t(f->canvas.width()):0;
}
uint32_t height(void *opaque){
    auto f=std::atomic_load(&static_cast<Render*>(opaque)->shared->frame);
    return f?uint32_t(f->canvas.height()):0;
}
enum gs_color_space colorSpace(void*,size_t,const enum gs_color_space*){
    return GS_CS_SRGB;
}
void draw(void *opaque,gs_effect_t *effect){
    auto *r=static_cast<Render*>(opaque);
    if(!r->shared->enabled.load(std::memory_order_acquire))return;
    auto frame=std::atomic_load(&r->shared->frame);
    if(!frame||frame->image.isNull())return;
    if(r->uploaded!=frame){
        const auto &im=frame->image;
        if(r->texture&&(gs_texture_get_width(r->texture)!=uint32_t(im.width())||gs_texture_get_height(r->texture)!=uint32_t(im.height()))){
            gs_texture_destroy(r->texture);r->texture=nullptr;
        }
        if(!r->texture)r->texture=gs_texture_create(im.width(),im.height(),GS_RGBA,1,nullptr,GS_DYNAMIC);
        if(!r->texture)return;
        gs_texture_set_image(r->texture,im.constBits(),im.bytesPerLine(),false);
        r->uploaded=frame;
    }
    gs_eparam_t *image=effect?gs_effect_get_param_by_name(effect,"image"):nullptr;
    if(!image){obs_source_draw(r->texture,0,0,frame->canvas.width(),frame->canvas.height(),false);return;}
    const bool previous=gs_framebuffer_srgb_enabled();
    gs_enable_framebuffer_srgb(true);
    gs_blend_state_push();
    gs_blend_function_separate(GS_BLEND_SRCALPHA,GS_BLEND_INVSRCALPHA,GS_BLEND_ONE,GS_BLEND_INVSRCALPHA);
    gs_effect_set_texture_srgb(image,r->texture);
    gs_draw_sprite(r->texture,0,uint32_t(frame->canvas.width()),uint32_t(frame->canvas.height()));
    gs_blend_state_pop();
    gs_enable_framebuffer_srgb(previous);
}
}
void registerSpatialOutput(){
    obs_source_info info{};
    info.id=sourceId;info.type=OBS_SOURCE_TYPE_INPUT;
    info.output_flags=OBS_SOURCE_VIDEO|OBS_SOURCE_SRGB|OBS_SOURCE_CAP_DISABLED|OBS_SOURCE_DO_NOT_DUPLICATE;
    info.get_name=[](void*){return "Aftermarket Live Ink";};
    info.create=create;info.destroy=destroy;info.get_width=width;info.get_height=height;info.video_render=draw;
    info.video_get_color_space=colorSpace;
    obs_register_source(&info);
}
struct SpatialOutput::State{
    std::shared_ptr<Shared> shared=std::make_shared<Shared>();
    obs_source_t *source=nullptr;
    int channel=-1;
    QSize canvas;
    QVector<SpatialMark> marks;
    PixelRequest request;
    QTimer poll;
    QElapsedTimer age;
    std::function<void(QColor)> completion;
    bool sampling=false;
    void finishSample(bool deliver){
        if(!sampling)return;
        poll.stop();obs_remove_main_rendered_callback(capturePixel,&request);sampling=false;
        auto callback=std::move(completion);
        const auto value=request.result.load(std::memory_order_acquire);
        if(deliver){
            lastProgramColor.store(value>=0?value:-1,std::memory_order_relaxed);
            if(callback)callback(value>=0?QColor::fromRgb(value):QColor{});
        }
    }
    bool owns()const{
        if(channel<0||!source)return false;
        auto *current=obs_get_output_source(uint32_t(channel));
        const bool same=current==source;
        if(current)obs_source_release(current);
        return same;
    }
    void detach(){
        shared->enabled.store(false,std::memory_order_release);
        std::atomic_store(&shared->frame,std::shared_ptr<const Frame>{});
        if(owns())obs_set_output_source(uint32_t(channel),nullptr);
        if(source)obs_source_release(source);
        source=nullptr;channel=-1;marks.clear();canvas={};
    }
    bool attach(){
        // Reserve only a free high channel; never displace an OBS audio
        // device or another global overlay. Explicit Live selection only.
        for(int n=MAX_CHANNELS-1;n>=7;--n){
            auto *existing=obs_get_output_source(uint32_t(n));
            if(existing){obs_source_release(existing);continue;}
            creating=shared;
            source=obs_source_create_private(sourceId,"Aftermarket Live Ink",nullptr);
            creating.reset();
            if(!source)return false;
            existing=obs_get_output_source(uint32_t(n));
            if(existing){obs_source_release(existing);obs_source_release(source);source=nullptr;continue;}
            channel=n;obs_set_output_source(uint32_t(n),source);
            if(owns())return true;
            detach();return false;
        }
        return false;
    }
};
SpatialOutput::SpatialOutput():state(new State){
    auto *s=state.get();
    s->poll.setInterval(20);
    QObject::connect(&s->poll,&QTimer::timeout,&s->poll,[s]{
        if(s->request.result.load(std::memory_order_acquire)!=-1||s->age.elapsed()>750)s->finishSample(true);
    });
}
SpatialOutput::~SpatialOutput(){state->finishSample(false);state->detach();}
void SpatialOutput::sample(QPointF point,std::function<void(QColor)> callback){
    auto &s=*state;
    s.finishSample(false);
    lastProgramColor.store(-1,std::memory_order_relaxed);
    if(!std::isfinite(point.x())||!std::isfinite(point.y())||point.x()<0||point.x()>1||point.y()<0||point.y()>1){
        if(callback)callback({});return;
    }
    s.request.normalized=point;s.request.result.store(-1,std::memory_order_release);
    s.completion=std::move(callback);s.sampling=true;s.age.start();
    obs_add_main_rendered_callback(capturePixel,&s.request);s.poll.start();
}
bool SpatialOutput::publish(const QVector<SpatialMark>& marks,QSize canvas,bool enabled){
    auto &s=*state;
    if(!enabled){if(s.source)s.detach();return true;}
    obs_video_info info{};
    if(canvas.isEmpty()||!obs_get_video_info(&info)||canvas!=QSize(int(info.base_width),int(info.base_height))){s.detach();return false;}
    if(s.source&&!s.owns()){s.detach();return false;}
    if(!s.source&&!s.attach())return false;
    if(s.canvas==canvas&&s.marks==marks&&s.shared->enabled.load())return true;
    auto frame=std::make_shared<Frame>();
    frame->canvas=canvas;
    if(!marks.isEmpty()){
        const QSize raster=canvas.scaled(QSize(1280,720),Qt::KeepAspectRatio);
        frame->image=QImage(raster,QImage::Format_RGBA8888);
        if(frame->image.isNull()){s.detach();return false;}
        frame->image.fill(Qt::transparent);
        QPainter p(&frame->image);
        paintSpatialMarks(p,QRectF(QPointF(),QSizeF(raster)),marks);
    }
    s.canvas=canvas;s.marks=marks;
    std::atomic_store(&s.shared->frame,std::shared_ptr<const Frame>(frame));
    s.shared->enabled.store(true,std::memory_order_release);
    return true;
}
}
