#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QToolButton>
#include <QTimer>
OBS_DECLARE_MODULE()
static obs_source_t *media=nullptr;
static obs_sceneitem_t *item=nullptr;
static QMainWindow *window=nullptr;
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"MEDIACHECK %s=%d",key,ok);}
static QToolButton *button(){return window->findChild<QToolButton*>("aftermarket-health-stats");}
static bool alert(){
    auto*b=button();
    return b&&b->isVisible()&&b->toolTip().contains("Health fixture — Playback error");
}
static void finish(){
    if(item){obs_sceneitem_remove(item);item=nullptr;}
    if(media){obs_source_remove(media);obs_source_release(media);media=nullptr;}
    window->close();
}
static void probe(){
    window=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    window->resize(1450,820);
    auto *sceneSource=obs_frontend_get_current_scene();
    auto *scene=obs_scene_from_source(sceneSource);
    auto *settings=obs_data_create();
    // Rejected locally by provider allowlist; no request or real stream needed.
    obs_data_set_string(settings,"url","https://example.invalid/not-supported");
    media=obs_source_create("streaming_media_youtube","Health fixture",settings,nullptr);
    obs_data_release(settings);
    check("real_source",scene&&media);
    if(!scene||!media){if(sceneSource)obs_source_release(sceneSource);finish();return;}
    QTimer::singleShot(1800,qApp,[sceneSource]{
        check("inactive_ignored",!alert());
        item=obs_scene_add(obs_scene_from_source(sceneSource),media);
        obs_source_release(sceneSource);
        QTimer::singleShot(2200,qApp,[]{
            check("active_error_visible",obs_source_active(media)&&alert());
            auto*b=button();
            check("separate_media_reason",b&&b->toolTip().contains("Media playback")&&
                  !b->toolTip().contains("Network drops"));
            obs_sceneitem_set_visible(item,false);
            QTimer::singleShot(2200,qApp,[]{
                check("hidden_clears",!obs_source_active(media)&&!alert());
                obs_sceneitem_set_visible(item,true);
                QTimer::singleShot(2200,qApp,[]{
                    check("restored_alert",alert());
                    obs_source_media_stop(media);
                    QTimer::singleShot(2200,qApp,[]{
                        check("stop_clears",!alert());
                        finish();
                    });
                });
            });
        });
    });
}
static void event(enum obs_frontend_event e,void*){
    if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1800,qApp,probe);
}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
