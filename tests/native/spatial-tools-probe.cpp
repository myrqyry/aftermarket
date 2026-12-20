#include <obs-module.h>
#include <util/platform.h>
#include <cstdint>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QToolButton>
#include <QLabel>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QTimer>
#include <QAction>
#include <QImage>
#include <QColorDialog>
#include <graphics/graphics.h>
#include <atomic>
#include <cstring>
#include <functional>
OBS_DECLARE_MODULE()
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"SPATIALCHECK %s=%d",name,ok);}
static void mouse(QWidget *w,QEvent::Type type,QPointF p){
    QMouseEvent event(type,p,w->mapToGlobal(p.toPoint()),type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(w,&event);
}
static std::atomic<int> pixel{-1};
static void sampleOutput(void*){
    if(pixel.load()!=-1)return;
    auto *tex=obs_get_main_texture();
    if(!tex)return;
    const auto fmt=gs_texture_get_color_format(tex);
    static bool logged=false;if(!logged){blog(LOG_INFO,"SPATIAL format=%d size=%ux%u",int(fmt),gs_texture_get_width(tex),gs_texture_get_height(tex));logged=true;}
    if(fmt!=GS_RGBA&&fmt!=GS_BGRA&&fmt!=GS_RGBA_UNORM&&fmt!=GS_BGRA_UNORM)return;
    auto *small=gs_texture_create(1,1,fmt,1,nullptr,0);
    auto *stage=gs_stagesurface_create(1,1,fmt);
    if(small&&stage){
        gs_copy_texture_region(small,0,0,tex,gs_texture_get_width(tex)/2,gs_texture_get_height(tex)/2,1,1);
        gs_stage_texture(stage,small);
        uint8_t *data=nullptr;uint32_t stride=0;
        if(gs_stagesurface_map(stage,&data,&stride)){
            if(data&&stride>=4)pixel.store((int(data[(fmt==GS_BGRA||fmt==GS_BGRA_UNORM)?2:0])<<16)|(int(data[1])<<8)|int(data[(fmt==GS_BGRA||fmt==GS_BGRA_UNORM)?0:2]));
            gs_stagesurface_unmap(stage);
        }
    }
    if(stage)gs_stagesurface_destroy(stage);if(small)gs_texture_destroy(small);
}
static void sample(std::function<void(QColor)> complete){
    pixel.store(-1);obs_add_main_rendered_callback(sampleOutput,nullptr);
    QTimer::singleShot(200,qApp,[complete]{
        obs_remove_main_rendered_callback(sampleOutput,nullptr);
        auto value=pixel.load();complete(value>=0?QColor::fromRgb(value):QColor{});
    });
}
static int liveChannelIndex(){
    for(int n=7;n<64;++n){
        auto *source=obs_get_output_source(n);
        const bool same=source&&strcmp(obs_source_get_id(source),"aftermarket_private_live_ink")==0;
        if(source)obs_source_release(source);
        if(same)return n;
    }
    return -1;
}
static bool liveChannel(){return liveChannelIndex()>=7;}
static bool emptyChannel(){return !liveChannel();}
static int32_t picked(){
    auto *m=obs_get_module("aftermarket");
    auto read=m?reinterpret_cast<int32_t(*)()>(os_dlsym(obs_get_module_lib(m),"aftermarket_program_color_v1")):nullptr;
    return read?read():-2;
}
static void probe(){
    check("program_color_initial",picked()==-1);
    auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    auto *preview=main->findChild<QWidget*>("preview");
    auto *region=main->findChild<QToolButton*>("aftermarket-spatial-region");
    auto *edit=main->findChild<QToolButton*>("aftermarket-spatial-edit");
    auto *arrow=main->findChild<QToolButton*>("aftermarket-spatial-arrow");
    auto *undo=main->findChild<QToolButton*>("aftermarket-spatial-undo");
    auto *toggle=main->findChild<QAction*>("toggleContextBar");
    check("tools",preview&&region&&edit&&arrow&&undo&&toggle&&edit->isChecked());
    if(!preview||!region||!edit||!arrow||!undo||!toggle){main->close();return;}
    main->activateWindow();toggle->setChecked(true);
    auto *rail=main->findChild<QWidget*>("aftermarket-spatial-toolbar");
    auto *status=main->findChild<QLabel*>("aftermarket-spatial-status");
    check("no_extra_draw_toggle",rail&&!main->findChild<QToolButton*>("aftermarket-spatial-draw")&&emptyChannel());
    if(!rail){main->close();return;}
    QTimer::singleShot(350,qApp,[=]{
        check("fitted_ready",region->isEnabled());
        const auto controls=rail->findChildren<QToolButton*>(QString(),Qt::FindDirectChildrenOnly);
        bool oneRow=controls.size()==11&&status&&status->isVisible()&&status->text()=="PRIVATE";
        const auto y=edit->geometry().center().y();
        for(auto *button:controls)
            oneRow&=button->isVisible()&&button->width()>=(button->text().isEmpty()?button->iconSize().width():button->fontMetrics().horizontalAdvance(button->text()))+6&&qAbs(button->geometry().center().y()-y)<=1&&rail->rect().contains(button->geometry());
        oneRow=oneRow&&qAbs(status->geometry().center().y()-y)<=1&&rail->rect().contains(status->geometry())&&status->width()>=status->fontMetrics().horizontalAdvance("PRIVATE · LIVE ON");
        blog(LOG_INFO,"SPATIAL row width=%d height=%d controls=%d statusWidth=%d",rail->width(),rail->height(),int(controls.size()),status?status->width():0);
        check("single_row_private_default",oneRow);
        bool icons=true;
        for(const auto *id:{"edit","region","arrow","ink","eyedropper","undo","clear"}){
            auto *button=rail->findChild<QToolButton*>(QString("aftermarket-spatial-")+id);
            icons&=button&&button->toolButtonStyle()==Qt::ToolButtonIconOnly&&button->text().isEmpty()&&
                !button->icon().isNull()&&!button->toolTip().isEmpty()&&!button->accessibleName().isEmpty();
        }
        check("paint_tool_icons",icons);

        rail->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/single-row.png");
        region->click();
        const auto c=QRectF(QPointF(0,0),QSizeF(preview->size())).center();
        const auto a=c-QPointF(25,20),b=c+QPointF(25,20);
        mouse(preview,QEvent::MouseButtonPress,a);
        mouse(preview,QEvent::MouseMove,b);
        mouse(preview,QEvent::MouseButtonRelease,b);
        auto *layer=preview->findChild<QWidget*>("aftermarket-spatial-private-layer");
        check("region",region->isChecked()&&undo->isEnabled()&&layer);
        check("private_surface",layer&&layer->windowFlags().testFlag(Qt::WindowTransparentForInput)&&layer->windowFlags().testFlag(Qt::WindowDoesNotAcceptFocus));
        if(layer){
            const auto im=layer->grab().toImage();
            check("rendered_region",im.pixelColor(c.toPoint()).alpha()>0&&im.pixelColor(QPoint(2,2)).alpha()==0);
        }else check("rendered_region",false);
        arrow->click();mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,b);
        undo->click();check("undo_arrow",undo->isEnabled());
        undo->click();check("undo_region",!undo->isEnabled());
        QKeyEvent esc(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
        QApplication::sendEvent(preview,&esc);check("native_edit",edit->isChecked());
        region->click();mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,b);
        toggle->setChecked(false);check("hide_resets",edit->isChecked()&&!undo->isEnabled());
        toggle->setChecked(true);
        auto *live=main->findChild<QToolButton*>("aftermarket-spatial-live");
        auto *studio=main->findChild<QToolButton*>("aftermarket-spatial-studio");
        auto *air=main->findChild<QToolButton*>("aftermarket-spatial-air");
        auto *color=main->findChild<QToolButton*>("aftermarket-spatial-color");
        auto *pick=main->findChild<QToolButton*>("aftermarket-spatial-eyedropper");
        check("layer_controls",live&&studio&&air&&color&&pick&&studio->text()=="Private"&&studio->isChecked()&&!air->isChecked()&&!air->isEnabled()&&emptyChannel());
        if(!live||!studio||!air||!color||!pick){main->close();return;}
        check("connected_layer_toggle",studio->geometry().right()+1==live->geometry().left()&&studio->height()==live->height());
        auto *sceneSource=obs_frontend_get_current_scene();
        auto *scene=obs_scene_from_source(sceneSource);
        auto *settings=obs_data_create();obs_data_set_int(settings,"color",0xff0000ff);
        obs_video_info video{};obs_get_video_info(&video);
        obs_data_set_int(settings,"width",video.base_width);obs_data_set_int(settings,"height",video.base_height);
        auto *fixture=obs_source_create("color_source_v3","Spatial test red",settings,nullptr);
        obs_data_release(settings);
        if(scene&&fixture)obs_scene_add(scene,fixture);
        if(fixture)obs_source_release(fixture);
        obs_source_release(sceneSource);
        QTimer::singleShot(350,qApp,[=]{
            const QPointF center=QRectF(QPointF(0,0),QSizeF(preview->size())).center();
            pick->click();mouse(preview,QEvent::MouseButtonPress,center);mouse(preview,QEvent::MouseButtonRelease,center);
            QTimer::singleShot(300,qApp,[=]{
            blog(LOG_INFO,"SPATIAL color %s",qPrintable(color->toolTip()));check("eyedropper",color->toolTip().contains("#FF0000",Qt::CaseInsensitive));
            check("program_color_sample",picked()==0xff0000);
            color->click();
            auto *dialog=main->findChild<QColorDialog*>("aftermarket-spatial-color-dialog");
            check("color_chooser",dialog!=nullptr);
            if(dialog){dialog->setCurrentColor(Qt::green);dialog->accept();}
            check("chosen_color",color->toolTip().contains("#00FF00"));
            check("program_color_not_ink",picked()==0xff0000);
            region->click();mouse(preview,QEvent::MouseButtonPress,center-QPointF(40,40));mouse(preview,QEvent::MouseButtonRelease,center+QPointF(40,40));
            sample([=](QColor baseline){
                blog(LOG_INFO,"SPATIAL baseline=%s valid=%d",qPrintable(baseline.name()),baseline.isValid());check("studio_output_private",baseline.isValid()&&baseline.red()>200&&baseline.green()<30&&emptyChannel());
                auto *prior63=obs_get_output_source(63);
                live->click();
                auto *after63=obs_get_output_source(63);
                check("occupied_channel_preserved",!prior63||prior63==after63);
                if(prior63)obs_source_release(prior63);
                if(after63)obs_source_release(after63);
                blog(LOG_INFO,"SPATIAL live enabled=%d checked=%d air=%d",live->isEnabled(),live->isChecked(),air->isChecked());
                check("live_off_air",live->isChecked()&&air->isEnabled()&&!air->isChecked()&&emptyChannel());
                air->click();
                check("live_attaches",liveChannel()&&air->isChecked());
                arrow->click();mouse(preview,QEvent::MouseButtonPress,center-QPointF(60,0));mouse(preview,QEvent::MouseMove,center+QPointF(60,0));
                QTimer::singleShot(180,qApp,[=]{
                sample([=](QColor draft){
                    check("live_drag_pixels",draft.isValid()&&draft.green()>180&&draft.red()<80);
                    mouse(preview,QEvent::MouseButtonRelease,center+QPointF(60,0));
                sample([=](QColor output){
                    blog(LOG_INFO,"SPATIAL output=%s valid=%d",qPrintable(output.name()),output.isValid());check("live_program_pixels",output.isValid()&&output.green()>180&&output.red()<80);
                    edit->click();
                    check("native_edit_live_visible",arrow->isVisible()&&edit->isChecked()&&liveChannel());
                    sample([=](QColor edited){
                    check("native_edit_live_pixels",edited.isValid()&&edited.green()>180&&edited.red()<80);
                    check("live_controls_still_visible",live->isVisible()&&live->isChecked()&&air->isVisible()&&air->isChecked()&&liveChannel());
                    studio->click();check("studio_switch_keeps_live",studio->isChecked()&&liveChannel()&&air->isChecked()&&!air->isEnabled());
                    air->click();check("private_air_disabled",air->isChecked()&&liveChannel());
                    rail->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/private-live-on.png");
                    live->click();check("live_air_enabled",live->isChecked()&&air->isEnabled()&&air->isChecked()&&liveChannel());
                    air->click();check("air_off_detaches",emptyChannel()&&!air->isChecked());
                    studio->click();live->click();check("air_off_preserved",air->isEnabled()&&!air->isChecked()&&emptyChannel());
                    rail->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/live-off.png");
                    sample([=](QColor hidden){
                        check("air_off_pixels",hidden.isValid()&&hidden.red()>200&&hidden.green()<30);
                        air->click();check("air_restores",liveChannel());
                        toggle->setChecked(false);check("hide_detaches",emptyChannel());
                        toggle->setChecked(true);
                        main->close();
                    });
                    });
                });
                });
                });
            });
            });
        });
    });
}
static void frontend(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(3000,qApp,probe);}
bool obs_module_load(void){obs_frontend_add_event_callback(frontend,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
