#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QBoxLayout>
#include <QAbstractButton>
#include <QMouseEvent>
#include <QMenu>
#include <QTimer>
#include <QElapsedTimer>
#include <QTest>
#include <cmath>
OBS_DECLARE_MODULE()
static int failures=0;
static void check(const char *name,bool ok){
    if(!ok)++failures;
    blog(ok?LOG_INFO:LOG_ERROR,"SCENEORDERCHECK %s=%d",name,ok);
}
static const char *name(void*){return "Scene order fixture";}
static void *create(obs_data_t*,obs_source_t *s){return s;}
static void destroy(void*){}
static bool waitFor(const std::function<bool()> &predicate){
    QElapsedTimer elapsed;elapsed.start();
    do{if(predicate())return true;QTest::qWait(50);}while(elapsed.elapsed()<2400);
    return false;
}
static QBoxLayout *activeBox(QDockWidget *dock){
    for(const auto *id:{"hVolumeWidgets","vVolumeWidgets"})
        if(auto *w=dock->findChild<QWidget*>(id);w&&w->isVisible())
            return qobject_cast<QBoxLayout*>(w->layout());
    return nullptr;
}
static QList<QWidget*> channels(QDockWidget *dock){
    QList<QWidget*> result;
    auto *box=activeBox(dock);
    if(box)for(int i=0;i<box->count();++i){
        auto *w=box->itemAt(i)->widget();
        if(w&&w->findChild<QWidget*>("aftermarket-source-adjustments"))result.append(w);
    }
    return result;
}
static QString sourceId(QWidget *w){
    auto *controls=w->findChild<QWidget*>("aftermarket-source-adjustments");
    return controls?controls->property("aftermarket-source-uuid").toString():QString{};
}
static QStringList pairOrder(QDockWidget *dock,const QString &a,const QString &b){
    QStringList ids;for(auto *w:channels(dock)){
        auto id=sourceId(w);if(id==a||id==b)ids.append(id);
    }
    return ids;
}
static bool trigger(QDockWidget *dock,const QString &id){
    auto *menu=dock->findChild<QMenu*>("aftermarket-mixer-more-menu");
    if(!menu)return false;
    menu->popup(dock->mapToGlobal(QPoint(20,20)));
    QTest::qWait(60);
    auto *action=menu->findChild<QAction*>(id);
    const bool enabled=action&&action->isEnabled();
    if(enabled)action->trigger();
    menu->hide();QTest::qWait(50);
    return enabled;
}
static bool drag(QDockWidget *dock,const QString &from,const QString &to){
    QWidget *handle=nullptr,*target=nullptr;
    for(auto *w:channels(dock)){
        if(sourceId(w)==from)for(auto *b:w->findChildren<QAbstractButton*>())
            if(b->inherits("VolumeName")||b->objectName()=="VolumeName"){handle=b;break;}
        if(sourceId(w)==to)target=w;
    }
    if(!handle||!target)return false;
    const QPointF start=handle->mapToGlobal(handle->rect().center()),end=target->mapToGlobal(target->rect().center());
    QMouseEvent press(QEvent::MouseButtonPress,handle->mapFromGlobal(start.toPoint()),start,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(handle,&press);
    QMouseEvent move(QEvent::MouseMove,handle->mapFromGlobal(end.toPoint()),end,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(handle,&move);
    QMouseEvent release(QEvent::MouseButtonRelease,handle->mapFromGlobal(end.toPoint()),end,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(handle,&release);
    return true;
}
static void probe(){
    auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    auto *dock=main->findChild<QDockWidget*>("mixerDock");
    auto *first=obs_frontend_get_current_scene();
    auto *second=obs_scene_create("Scene order second");
    auto *a=obs_source_create("am_scene_order_audio","Alpha order",nullptr,nullptr);
    auto *b=obs_source_create("am_scene_order_audio","Beta order",nullptr,nullptr);
    if(!dock||!first||!second||!a||!b){check("fixture",false);main->close();return;}
    auto *scene=obs_scene_from_source(first);
    obs_scene_add(scene,a);obs_scene_add(scene,b);
    obs_scene_add(second,a);obs_scene_add(second,b);
    obs_source_set_volume(a,.42f);obs_source_set_volume(b,.63f);
    const QString aid=QString::fromUtf8(obs_source_get_uuid(a)),bid=QString::fromUtf8(obs_source_get_uuid(b));
    dock->show();dock->raise();main->resizeDocks({dock},{330},Qt::Horizontal);
    check("native_channels",waitFor([&]{return pairOrder(dock,aid,bid).size()==2;}));
    const auto initial=pairOrder(dock,aid,bid);
    if(initial.size()!=2){main->close();return;}
    const QStringList reversed{initial[1],initial[0]};
    check("enable_scene_order",trigger(dock,"aftermarket-scene-order"));
    check("unlock",trigger(dock,"aftermarket-unlock-order"));
    check("drag_and_order",drag(dock,initial[1],initial[0])&&waitFor([&]{return pairOrder(dock,aid,bid)==reversed;}));
    obs_frontend_set_current_scene(obs_scene_get_source(second));
    check("second_uses_default",waitFor([&]{return pairOrder(dock,aid,bid)==initial;}));
    obs_frontend_set_current_scene(first);
    check("first_restored",waitFor([&]{return pairOrder(dock,aid,bid)==reversed;}));
    check("reset_scene",trigger(dock,"aftermarket-reset-order")&&waitFor([&]{return pairOrder(dock,aid,bid)==initial;}));
    check("audio_unchanged",std::abs(obs_source_get_volume(a)-.42f)<.001f&&std::abs(obs_source_get_volume(b)-.63f)<.001f);
    obs_source_remove(a);obs_source_remove(b);obs_source_release(a);obs_source_release(b);
    obs_source_remove(obs_scene_get_source(second));obs_scene_release(second);obs_source_release(first);
    main->close();
}
static void frontend(enum obs_frontend_event e,void*){
    if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(3500,qApp,probe);
}
bool obs_module_load(void){
    obs_source_info info={};info.id="am_scene_order_audio";info.type=OBS_SOURCE_TYPE_INPUT;
    info.output_flags=OBS_SOURCE_AUDIO;info.get_name=name;info.create=create;info.destroy=destroy;
    obs_register_source(&info);obs_frontend_add_event_callback(frontend,nullptr);return true;
}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
