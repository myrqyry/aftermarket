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
#include <QContextMenuEvent>
#include <QSpinBox>
#include <QSlider>
#include <QDial>
#include <QPointer>
#include <cmath>
#include <cstring>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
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
static void deviceProbe(QMainWindow*m,QDockWidget*d,QWidget*w,obs_source_t*s){
 QStringList devices;
 obs_enum_audio_monitoring_devices([](void*p,const char*,const char*id){
  if(id&&*id&&std::strcmp(id,"default"))static_cast<QStringList*>(p)->append(QString::fromUtf8(id));return true;
 },&devices);
 const char*type=nullptr;bool backend=false;
 for(size_t i=0;obs_enum_filter_types(i,&type);++i)if(type&&std::strcmp(type,"audio_monitor")==0)backend=true;
 check("device_backend",backend&&!devices.isEmpty());if(!backend||devices.isEmpty())return;
 // Fixture produces no audio frames; seed the real backend at the first enumerated device.
 const auto device=devices.first();
 auto*settings=obs_data_create();
 obs_data_set_string(settings,"device",device.toUtf8().constData());
 obs_data_set_double(settings,"volume",50);
 obs_data_set_bool(settings,"aftermarket_device_send",true);
 obs_data_set_bool(settings,"linked",false);obs_data_set_int(settings,"mute",1);
 auto*filter=obs_source_create_private("audio_monitor","Managed fixture send",settings);obs_data_release(settings);
 if(filter)obs_source_filter_add(s,filter);
 check("device_fixture",filter&&obs_filter_get_parent(filter)==s);
 if(!filter)return;
 wait(1100);click(w,QPoint(30,43));
 auto menu=[&]()->QMenu*{
  // Discover the first device row by its actual context menu, not a fixed row step.
  for(int y=244;y<qMin(w->height(),310);y+=4){
   const QPoint pt(w->width()-35,y);
   QContextMenuEvent event(QContextMenuEvent::Mouse,pt,w->mapToGlobal(pt));
   QApplication::sendEvent(w,&event);
   if(auto*menu=d->findChild<QMenu*>("aftermarket-device-send-menu");menu&&menu->isVisible()){
    if(menu->findChild<QSpinBox*>("aftermarket-send-gain"))return menu;
    menu->close();QApplication::processEvents();
   }
  }
  return nullptr;
 };
 auto value=[&](const char*k){auto*x=obs_source_get_settings(filter);const double result=obs_data_get_double(x,k);obs_data_release(x);return result;};
 auto edit=[&](const char*id,int next){
  auto*p=menu();auto*spin=p?p->findChild<QSpinBox*>(id):nullptr;
  if(spin)spin->setValue(next);if(p)p->close();wait(100);return spin!=nullptr;
 };
 auto mute=[&]{
  auto*p=menu();auto*a=p?p->findChild<QAction*>("aftermarket-send-muted"):nullptr;
  if(a)a->trigger();if(p)p->close();wait(100);return a!=nullptr;
 };
 const auto nativeGain=obs_source_get_volume(s);const bool nativeMuted=obs_source_muted(s);
 auto eq=[](double a,double b){return std::abs(a-b)<.001;};
 check("device_gain",edit("aftermarket-send-gain",35)&&eq(value("volume"),35));
 check("device_gain_undo",history(m,true)&&eq(value("volume"),50));
 check("device_gain_redo",history(m,false)&&eq(value("volume"),35));
 check("device_pan",edit("aftermarket-send-pan",-40)&&eq(value("balance"),-.4));
 check("device_pan_undo",history(m,true)&&eq(value("balance"),0));
 check("device_pan_redo",history(m,false)&&eq(value("balance"),-.4));
 check("device_delay",edit("aftermarket-send-delay",125)&&eq(value("delay"),125));
 check("device_delay_undo",history(m,true)&&eq(value("delay"),0));
 check("device_delay_redo",history(m,false)&&eq(value("delay"),125));
 check("device_mute",mute()&&eq(value("volume"),0)&&eq(value("aftermarket_send_gain"),35));
 check("device_mute_undo",history(m,true)&&eq(value("volume"),35));
 check("device_mute_redo",history(m,false)&&eq(value("volume"),0));
 check("device_muted_gain",edit("aftermarket-send-gain",42)&&eq(value("volume"),0)&&eq(value("aftermarket_send_gain"),42));
 check("device_muted_gain_undo",history(m,true)&&eq(value("volume"),0)&&eq(value("aftermarket_send_gain"),35));
 check("device_muted_gain_redo",history(m,false)&&eq(value("volume"),0)&&eq(value("aftermarket_send_gain"),42));
 check("device_unmute",mute()&&eq(value("volume"),42));
 check("device_unmute_undo",history(m,true)&&eq(value("volume"),0)&&eq(value("aftermarket_send_gain"),42));
 check("device_unmute_redo",history(m,false)&&eq(value("volume"),42));
 auto*external=obs_data_create();obs_data_set_double(external,"balance",.25);obs_source_update(filter,external);obs_data_release(external);
 check("device_stale",history(m,true)&&eq(value("volume"),42)&&eq(value("balance"),.25));
 check("device_parent_unchanged",eq(obs_source_get_volume(s),nativeGain)&&obs_source_muted(s)==nativeMuted);
 // A removed filter must be restored in its original chain position with
 // the original UUID and complete settings, including disabled state.
 auto *left=obs_source_create_private("gain_filter","Left neighbor",nullptr);
 auto *right=obs_source_create_private("gain_filter","Right neighbor",nullptr);
 if(left)obs_source_filter_add(s,left);if(right)obs_source_filter_add(s,right);
 obs_source_filter_set_index(s,filter,1);obs_source_set_enabled(filter,false);
 auto uuid=[](obs_source_t*f){return f?QString::fromUtf8(obs_source_get_uuid(f)):QString{};};
 auto chain=[&]{QStringList out;obs_source_enum_filters(s,[](obs_source_t*,obs_source_t*f,void*p){
  static_cast<QStringList*>(p)->append(QString::fromUtf8(obs_source_get_uuid(f)));
 },&out);return out;};
 const auto id=uuid(filter);const auto oldChain=chain();
 auto snap=[](obs_source_t*f){QJsonObject o;if(f){auto*x=obs_source_get_settings(f);o=QJsonDocument::fromJson(obs_data_get_json(x)).object();obs_data_release(x);}return o;};
 const auto before=snap(filter);
 auto find=[&]()->obs_source_t*{obs_source_t*found=nullptr;obs_source_enum_filters(s,[](obs_source_t*,obs_source_t*f,void*p){
  if(std::strcmp(obs_source_get_unversioned_id(f),"audio_monitor")==0)*static_cast<obs_source_t**>(p)=f;
 },&found);return found;};
 auto action=[&](const QString&label){
  wait(1100);click(w,QPoint(30,43));
  for(int y=244;y<qMin(w->height(),310);y+=4){
   const QPoint pt(w->width()-35,y);
   QContextMenuEvent event(QContextMenuEvent::Mouse,pt,w->mapToGlobal(pt));QApplication::sendEvent(w,&event);
   for(auto*p:d->findChildren<QMenu*>("aftermarket-device-send-menu"))if(p->isVisible()){
    for(auto*a:p->actions())if(a->text()==label&&a->isEnabled()){a->trigger();p->close();wait(100);return true;}
    p->close();QApplication::processEvents();
   }
  }return false;
 };
 check("membership_fixture",left&&right&&oldChain.size()==3&&oldChain.at(1)==id);
 check("membership_remove",action("Remove independent send")&&!find());
 obs_source_release(filter);filter=nullptr;wait(250);
 bool undone=history(m,true);wait(200);
 auto*restored=find();
 const bool exact=undone&&restored&&uuid(restored)==id&&snap(restored)==before&&!obs_source_enabled(restored)&&chain()==oldChain;
 check("membership_remove_undo",exact);
 bool redone=history(m,false);wait(200);
 check("membership_remove_redo",exact&&redone&&!find()&&chain().size()==2);
 if(find())obs_source_filter_remove(s,find());
 check("membership_create",action("Connect independent send")&&find()&&obs_source_enabled(find()));
 const auto created=uuid(find());const auto createdSettings=snap(find());const auto createdChain=chain();
 undone=history(m,true);wait(200);
 check("membership_create_undo",undone&&!find()&&chain().size()==2);
 redone=history(m,false);wait(200);
 check("membership_create_redo",redone&&find()&&!created.isEmpty()&&uuid(find())==created&&snap(find())==createdSettings&&chain()==createdChain);
 if(find()){
  auto*x=obs_data_create();obs_data_set_double(x,"volume",19);obs_source_update(find(),x);obs_data_release(x);
 }
 check("membership_stale",history(m,true)&&find()&&snap(find()).value("volume").toDouble()==19);
 if(left){obs_source_filter_remove(s,left);obs_source_release(left);}
 if(right){obs_source_filter_remove(s,right);obs_source_release(right);}
 if(find())obs_source_filter_remove(s,find());
}
static void frontProbe(QDockWidget*d,QToolButton*flip,obs_source_t*scene,obs_source_t*s){
 QWidget *front=nullptr;
 for(auto*w:d->findChildren<QWidget*>())if(w->property("aftermarket-mixer-scan-count").isValid())front=w;
 auto scans=[&](){return front?front->property("aftermarket-mixer-scan-count").toULongLong():0;};
 auto controls=[&](obs_source_t*source)->QWidget*{
  const auto id=QString::fromUtf8(obs_source_get_uuid(source));
  if(front)for(auto*w:front->findChildren<QWidget*>("aftermarket-source-adjustments"))
    if(w->property("aftermarket-source-uuid").toString()==id)return w;
  return nullptr;
 };
 auto *row=controls(s);
 QPointer<QWidget> original=row;
 check("front_setup",front&&front->isVisible()&&row&&scans()>0);
 if(!front||!row)return;
 auto values=[&](int pan,int offset){
  auto*r=controls(s);
  auto*p=r?r->findChild<QSlider*>("aftermarket-pan-slider"):nullptr;
  auto*o=r?r->findChild<QSpinBox*>("aftermarket-offset-ms"):nullptr;
  return p&&o&&p->value()==pan&&o->value()==offset;
 };
 const auto before=scans();wait(2200);
 blog(LOG_INFO,"ROUTEDETAIL front_idle_ms=2200 scans=%llu",static_cast<unsigned long long>(scans()-before));
 check("front_idle",scans()==before);
 auto start=scans();
 obs_source_set_balance_value(s,.72f);obs_source_set_sync_offset(s,234000000);
 wait(450);
 check("front_external_values",values(72,234)&&scans()>start&&original&&original==controls(s));
 start=scans();
 for(int i=0;i<10;++i)obs_source_set_sync_offset(s,(300+i)*1000000LL);
 wait(450);
 blog(LOG_INFO,"ROUTEDETAIL front_burst_events=10 scans=%llu",static_cast<unsigned long long>(scans()-start));
 check("front_coalesced",values(72,309)&&scans()>start&&scans()-start<=2);
 auto*extra=obs_source_create("am_route_history","Late routing fixture",nullptr,nullptr);
 auto*item=extra?obs_scene_add(obs_scene_from_source(scene),extra):nullptr;
 wait(650);
 check("front_added",item&&controls(extra)&&original&&original==controls(s));
 if(item)obs_sceneitem_remove(item);
 if(extra){obs_source_remove(extra);wait(650);check("front_removed",!controls(extra)&&original&&original==controls(s));obs_source_release(extra);}
 else check("front_removed",false);
 flip->click();wait(300);start=scans();
 obs_source_set_sync_offset(s,456000000);wait(1000);
 check("front_hidden",!front->isVisible()&&scans()==start);
 flip->click();wait(450);
 check("front_reopened",front->isVisible()&&scans()>start&&values(72,456));
 auto rootBinding=[&](obs_source_t *source){
  auto *r=controls(source);auto *channel=r?r->parentWidget():nullptr;
  return channel&&channel->property("aftermarket-identity-managed").toBool()&&
   channel->property("aftermarket-source-uuid").toString()==QString::fromUtf8(obs_source_get_uuid(source))&&
   channel->property("aftermarket-source-name").toString()==QString::fromUtf8(obs_source_get_name(source));
 };
 check("front_uuid_binding",rootBinding(s));
 QPointer<QWidget> beforeRename=controls(s);
 obs_source_set_name(s,"Renamed routing fixture");
 wait(650);
 check("front_rename_binding",rootBinding(s)&&beforeRename&&beforeRename==controls(s)&&values(72,456));

}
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
 if(qEnvironmentVariableIsSet("AM_FRONT_REFRESH")){frontProbe(d,f,scene,s);finish();return;}
 f->click();wait(650);
 auto*w=d->findChild<QWidget*>("aftermarket-route-canvas");
 check("setup",w&&w->isVisible());if(!w||!w->isVisible()){finish();return;}
 if(qEnvironmentVariableIsSet("AM_DEVICE_TEST")){deviceProbe(m,d,w,s);finish();return;}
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
 // Count authoritative query invocations on the actual production widget.
 QWidget *bay=w;
 while(bay&&!bay->property("aftermarket-route-scan-count").isValid())bay=bay->parentWidget();
 auto scans=[&](){return bay?bay->property("aftermarket-route-scan-count").toULongLong():0;};
 wait(500);
 const auto before=scans();wait(2200);
 blog(LOG_INFO,"ROUTEDETAIL idle_ms=2200 scans=%llu",static_cast<unsigned long long>(scans()-before));
 check("refresh_idle",bay&&before>0&&scans()==before);
 auto checked=[&](int expected){
  if(!mode)return false;
  for(auto*a:mode->actions())if(a->data().toInt()==expected)return a->isChecked();
  return false;
 };
 auto start=scans();
 obs_source_set_monitoring_type(s,OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT);
 wait(450);
 check("refresh_external_monitor",bay&&checked(2)&&scans()>start);
 start=scans();
 for(int i=0;i<10;++i)obs_source_set_audio_mixers(s,i%2?0x15:0x14);
 wait(450);
 blog(LOG_INFO,"ROUTEDETAIL burst_events=10 scans=%llu",static_cast<unsigned long long>(scans()-start));
 check("refresh_coalesced",bay&&scans()>start&&scans()-start<=2);
 f->click();wait(250);start=scans();
 obs_source_set_monitoring_type(s,OBS_MONITORING_TYPE_NONE);wait(1000);
 check("refresh_hidden",bay&&scans()==start);
 f->click();wait(350);
 check("refresh_reopened",bay&&scans()>start&&checked(0));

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
