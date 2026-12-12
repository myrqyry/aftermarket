#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QToolButton>
#include <QMouseEvent>
#include <QAction>
#include <QTimer>
#include <QEventLoop>
#include <QMenu>
OBS_DECLARE_MODULE()
static void check(const char *n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"ROUTECHECK %s=%d",n,ok);}
static void wait(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
static const char *name(void*){return "Routing history fixture";}
static void *create(obs_data_t*,obs_source_t*s){return s;}
static void destroy(void*){}
static void mouse(QWidget*w,QEvent::Type type,QPoint p,Qt::MouseButton b,Qt::MouseButtons held){
 QMouseEvent e(type,QPointF(p),QPointF(w->mapToGlobal(p)),b,held,Qt::NoModifier);QApplication::sendEvent(w,&e);
}
static void click(QWidget*w,QPoint p){mouse(w,QEvent::MouseButtonPress,p,Qt::LeftButton,Qt::LeftButton);mouse(w,QEvent::MouseButtonRelease,p,Qt::LeftButton,Qt::NoButton);}
static bool history(QMainWindow*m,bool undo){auto*a=m->findChild<QAction*>(undo?"actionMainUndo":"actionMainRedo");if(!a||!a->isEnabled())return false;a->trigger();return true;}
static void probe(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*scene=obs_frontend_get_current_scene();
 auto*s=obs_source_create("am_route_history","000 Routing fixture",nullptr,nullptr);
 auto finish=[&]{if(s)obs_source_release(s);if(scene)obs_source_release(scene);if(m)m->close();};
 if(!m||!scene||!s){check("setup",false);finish();return;}
 obs_scene_add(obs_scene_from_source(scene),s);
 obs_source_set_audio_mixers(s,0x15);
 auto*d=m->findChild<QDockWidget*>("mixerDock");
 auto*f=d?d->findChild<QToolButton*>("aftermarket-audiobus-toggle"):nullptr;
 if(!d||!f){check("setup",false);finish();return;}
 d->setFloating(true);d->resize(410,500);d->show();wait(600);
 f->click();wait(650);
 auto*w=d->findChild<QWidget*>("aftermarket-route-canvas");
 check("setup",w&&w->isVisible());if(!w||!w->isVisible()){finish();return;}
 const QPoint source(30,43),track(w->width()-27,43),monitor(w->width()-27,16);
 click(w,source);click(w,track);wait(150);
 check("toggle",obs_source_get_audio_mixers(s)==0x14);
 check("track_undo",history(m,true)&&obs_source_get_audio_mixers(s)==0x15);
 check("track_redo",history(m,false)&&obs_source_get_audio_mixers(s)==0x14);
 wait(1000);
 mouse(w,QEvent::MouseButtonPress,source,Qt::LeftButton,Qt::LeftButton);
 mouse(w,QEvent::MouseMove,track,Qt::NoButton,Qt::LeftButton);
 mouse(w,QEvent::MouseButtonRelease,track,Qt::LeftButton,Qt::NoButton);
 check("connect",obs_source_get_audio_mixers(s)==0x15);
 // Repeated connect is a no-op; undo must undo the actual connect.
 mouse(w,QEvent::MouseButtonPress,source,Qt::LeftButton,Qt::LeftButton);
 mouse(w,QEvent::MouseMove,track,Qt::NoButton,Qt::LeftButton);
 mouse(w,QEvent::MouseButtonRelease,track,Qt::LeftButton,Qt::NoButton);
 check("idempotent_connect",history(m,true)&&obs_source_get_audio_mixers(s)==0x14);
 check("connect_redo",history(m,false)&&obs_source_get_audio_mixers(s)==0x15);
 click(w,monitor);wait(150);
 check("monitor",obs_source_get_monitoring_type(s)==OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT&&obs_source_get_audio_mixers(s)==0x15);
 check("monitor_undo",history(m,true)&&obs_source_get_monitoring_type(s)==OBS_MONITORING_TYPE_NONE&&obs_source_get_audio_mixers(s)==0x15);
 check("monitor_redo",history(m,false)&&obs_source_get_monitoring_type(s)==OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT);
 wait(1000);
 auto*menu=w->parentWidget();Q_UNUSED(menu);
 auto*mode=d->findChild<QMenu*>("aftermarket-monitor-mode-menu");
 QAction*only=nullptr;if(mode)for(auto*a:mode->actions())if(a->data().toInt()==1)only=a;
 if(only)only->trigger();
 check("monitor_only",only&&obs_source_get_monitoring_type(s)==OBS_MONITORING_TYPE_MONITOR_ONLY);
 check("monitor_only_undo",history(m,true)&&obs_source_get_monitoring_type(s)==OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT);
 check("monitor_only_redo",history(m,false)&&obs_source_get_monitoring_type(s)==OBS_MONITORING_TYPE_MONITOR_ONLY);
 obs_source_set_monitoring_type(s,OBS_MONITORING_TYPE_NONE);
 check("stale_monitor",history(m,true)&&obs_source_get_monitoring_type(s)==OBS_MONITORING_TYPE_NONE);
 wait(1000);click(w,track);wait(150);
 obs_source_set_audio_mixers(s,0x2a);
 check("stale_mask",history(m,true)&&obs_source_get_audio_mixers(s)==0x2a);
 finish();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(4000,qApp,probe);}
bool obs_module_load(){
 const auto root=qEnvironmentVariable("PRESET_ROOT");
 if(!root.startsWith("/tmp/am-routing-history.")||qEnvironmentVariable("HOME")!=root+"/home"||qEnvironmentVariable("XDG_CONFIG_HOME")!=root+"/home/.config")return false;
 obs_source_info info{};info.id="am_route_history";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;info.get_name=name;info.create=create;info.destroy=destroy;obs_register_source(&info);
 obs_frontend_add_event_callback(event,nullptr);return true;
}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
