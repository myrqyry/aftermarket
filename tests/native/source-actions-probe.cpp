#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QAbstractButton>
#include <QMouseEvent>
#include <QTimer>
OBS_DECLARE_MODULE()
static QMainWindow *mainWindow;
static obs_source_t *video,*audio;
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"ACTIONCHECK %s=%d",name,ok);}
static bool advance(obs_source_t *source){
    auto *settings=obs_source_get_settings(source);
    const bool value=obs_data_get_bool(settings,"auto_advance");
    obs_data_release(settings);return value;
}
static bool choose(const QString &query,bool accept){
    auto *field=mainWindow->findChild<QLineEdit*>("aftermarket-command-center");
    if(!field||!field->isVisible())return false;
    const auto pt=field->rect().center();
    QMouseEvent click(QEvent::MouseButtonPress,pt,field->mapToGlobal(pt),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(field,&click);
    auto *popup=mainWindow->findChild<QDialog*>("aftermarket-command-popup");
    auto *input=popup?popup->findChild<QLineEdit*>("aftermarket-command-input"):nullptr;
    auto *list=popup?popup->findChild<QListWidget*>("aftermarket-command-results"):nullptr;
    if(!popup||!popup->isVisible()||!input||!list)return false;
    input->setText(query);
    if(list->count()!=1){popup->reject();return false;}
    list->setCurrentRow(0);
    QMetaObject::invokeMethod(input,"returnPressed",Qt::DirectConnection);
    auto *confirm=mainWindow->findChild<QMessageBox*>("aftermarket-command-confirm");
    if(!confirm||!confirm->isVisible())return false;
    confirm->button(accept?QMessageBox::Yes:QMessageBox::No)->click();
    return true;
}
static void finish(){
    for(auto *s:{video,audio})if(s){obs_source_remove(s);obs_source_release(s);}
    video=audio=nullptr;mainWindow->close();
}
static void probe(){
    mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    if(!mainWindow)return;
    auto *sceneSource=obs_frontend_get_current_scene();
    auto *scene=obs_scene_from_source(sceneSource);
    auto *settings=obs_data_create();
    obs_data_set_bool(settings,"auto_advance",false);
    video=obs_source_create("streaming_media_youtube","Fixture Video",settings,nullptr);
    obs_data_release(settings);
    settings=obs_data_create();
    obs_data_set_bool(settings,"auto_advance",false);
    audio=obs_source_create("streaming_media_audio","Fixture Audio",settings,nullptr);
    obs_data_release(settings);
    check("real_sources",scene&&video&&audio);
    if(!scene||!video||!audio){if(sceneSource)obs_source_release(sceneSource);finish();return;}
    obs_scene_add(scene,video);obs_scene_add(scene,audio);obs_source_release(sceneSource);
    mainWindow->resize(1450,820);
    QTimer::singleShot(800,qApp,[]{
        check("cancel_discovered",choose("/Fixture Video Enable auto-advance",false));
        QTimer::singleShot(250,qApp,[]{
            check("cancel_unchanged",!advance(video)&&!advance(audio));
            check("video_discovered",choose("/Fixture Video Enable auto-advance",true));
            QTimer::singleShot(750,qApp,[]{
                blog(LOG_INFO,"ACTIONSTATE video=%d audio=%d",advance(video),advance(audio));
                check("video_only",advance(video)&&!advance(audio));
                check("audio_discovered",choose("/Fixture Audio Enable auto-advance",true));
                QTimer::singleShot(750,qApp,[]{
                    check("audio_applied",advance(video)&&advance(audio));
                    check("disable_discovered",choose("/Fixture Video Disable auto-advance",true));
                    QTimer::singleShot(750,qApp,[]{
                        blog(LOG_INFO,"ACTIONSTATE video=%d audio=%d",advance(video),advance(audio));
                        check("disable_target",!advance(video)&&advance(audio));
                        finish();
                    });
                });
            });
        });
    });
}
static void event(enum obs_frontend_event e,void*){
    if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1500,qApp,probe);
}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
