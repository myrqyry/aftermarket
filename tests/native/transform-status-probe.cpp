#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QComboBox>
#include <QLabel>
#include <QTimer>
#include <QAction>
#include <QPushButton>
OBS_DECLARE_MODULE()
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"TRANSFORMCHECK %s=%d",name,ok);}
static void probe(){
    auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    auto *preview=main->findChild<QWidget*>("preview");
    auto *mode=main->findChild<QComboBox*>("previewScalingMode");
    auto *scale=main->findChild<QLabel*>("previewScalePercent");
    auto *lock=main->findChild<QAction*>("actionLockPreview");
    check("native_controls",preview&&mode&&scale&&lock);
    if(!preview||!mode||!scale||!lock){main->close();return;}
    main->activateWindow();
    auto *current=obs_frontend_get_current_scene();
    auto *settings=obs_data_create();
    obs_data_set_int(settings,"width",320);obs_data_set_int(settings,"height",180);
    auto *src=obs_source_create("color_source_v3","Transform status fixture",settings,nullptr);
    obs_data_release(settings);
    auto *scene=obs_scene_from_source(current);
    auto *item=scene&&src?obs_scene_add(scene,src):nullptr;
    if(item)obs_sceneitem_select(item,true);
    if(src)obs_source_release(src);
    if(current)obs_source_release(current);
    if(!item){check("fixture",false);main->close();return;}
    mode->setCurrentIndex(0);
    QTimer::singleShot(600,qApp,[=]{
        auto *layer=preview->findChild<QWidget*>("aftermarket-transform-visual");
        auto *hint=main->findChild<QLabel*>("aftermarket-transform-status");
        check("fitted",layer&&layer->isVisible()&&hint&&!hint->isVisible());
        const auto fittedText=scale->text();
        mode->setCurrentIndex(1);
        QTimer::singleShot(350,qApp,[=]{
            auto *layer=preview->findChild<QWidget*>("aftermarket-transform-visual");
            auto *hint=main->findChild<QLabel*>("aftermarket-transform-status");
            check("fixed_fallback",layer&&!layer->isVisible()&&hint&&hint->isVisible()&&hint->toolTip().contains("Scale to Window"));
            // Simulate the rounded-percentage collision without changing mode.
            scale->setText(fittedText);
            QTimer::singleShot(350,qApp,[=]{
                check("same_percent_fixed",layer&&!layer->isVisible()&&hint&&hint->isVisible());
                mode->setCurrentIndex(0);
                QTimer::singleShot(500,qApp,[=]{
                    check("restored_fit",layer&&layer->isVisible()&&hint&&!hint->isVisible());
                    lock->trigger();
                    QTimer::singleShot(300,qApp,[=]{
                        check("locked_preview",layer&&!layer->isVisible());
                        lock->trigger();
                        main->close();
                    });
                });
            });
        });
    });
}
static void frontend(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(2500,qApp,probe);}
bool obs_module_load(void){obs_frontend_add_event_callback(frontend,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
