#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsProxyWidget>
#include <QGraphicsPathItem>
#include <QComboBox>
#include <QSpinBox>
#include <QToolButton>
#include <QPointer>
#include <QScrollBar>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QAction>
#include <QTimer>
#include <QEventLoop>
#include <QLabel>
#include <QLineEdit>
#include <cmath>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"GRAPHCHECK %s=%d",n,ok);}
static void wait(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
static double gamma(obs_source_t*f){auto*s=obs_source_get_settings(f);double g=obs_data_get_double(s,"gamma");obs_data_release(s);return g;}
static bool history(QMainWindow*m,bool undo){auto*a=m->findChild<QAction*>(undo?"actionMainUndo":"actionMainRedo");if(!a||!a->isEnabled())return false;a->trigger();return true;}
static const char*fixtureName(void*){return "Graph property fixture";}
static void*fixtureCreate(obs_data_t*,obs_source_t*){return new int(0);}
static void fixtureDestroy(void*p){delete static_cast<int*>(p);}
static void fixtureDefaults(obs_data_t*d){obs_data_set_default_bool(d,"extra",false);obs_data_set_default_int(d,"amount",2);obs_data_set_default_string(d,"mode","a");}
static bool modified(obs_properties_t*p,obs_property_t*,obs_data_t*d){
 obs_property_set_visible(obs_properties_get(p,"amount"),obs_data_get_bool(d,"extra"));return true;
}
static obs_properties_t*fixtureProps(void*){
 auto*p=obs_properties_create();
 auto*g=obs_properties_create();
 auto*extra=obs_properties_add_bool(g,"extra","Extra controls");
 obs_property_set_modified_callback(extra,modified);
 obs_properties_add_int(g,"amount","Amount",0,10,1);
 auto*mode=obs_properties_add_list(g,"mode","Mode",OBS_COMBO_TYPE_LIST,OBS_COMBO_FORMAT_STRING);
 obs_property_list_add_string(mode,"A","a");obs_property_list_add_string(mode,"B","b");obs_property_list_add_string(mode,"Disabled","c");obs_property_list_item_disable(mode,2,true);
 obs_properties_add_group(p,"group","Advanced",OBS_GROUP_NORMAL,g);
 return p;
}
static void run(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*d=m->findChild<QDockWidget*>("aftermarket-source-inspector-dock");
 auto*scene=obs_frontend_get_current_scene();auto*s=obs_source_create("color_source_v3","Graph fixture",nullptr,nullptr);
 auto*i=obs_scene_add(obs_scene_from_source(scene),s);obs_source_release(scene);
 if(!d||!s||!i){check("setup",false);m->close();return;}
 obs_source_info info{};info.id="am_graph_property_fixture";info.type=OBS_SOURCE_TYPE_FILTER;info.output_flags=OBS_SOURCE_VIDEO;
 info.get_name=fixtureName;info.create=fixtureCreate;info.destroy=fixtureDestroy;info.get_defaults=fixtureDefaults;info.get_properties=fixtureProps;
 obs_register_source(&info);
 auto*a=obs_source_create_private("color_filter_v2","Warm graph",nullptr),*b=obs_source_create_private("color_filter_v2","Cool graph",nullptr);
 obs_source_filter_add(s,a);obs_source_filter_add(s,b);obs_sceneitem_select(i,true);
 d->show();d->raise();wait(1100);
 auto*t=d->findChild<QPushButton*>("aftermarket-inspect-filter-graph-toggle");
 check("toggle_present",t!=nullptr);
 if(t)t->click();wait(350);
 auto*v=d->findChild<QGraphicsView*>("aftermarket-filter-graph");
 check("canvas",v&&v->isVisible());
 auto findFor=[&](obs_source_t*filter,const char*key){if(v)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))if(auto*w=p->widget()->findChild<QWidget*>(QString("aftermarket-graph-%1-%2").arg(QString::fromUtf8(obs_source_get_uuid(filter)),key)))return w;return static_cast<QWidget*>(nullptr);};
 auto find=[&](const char*key){return findFor(a,key);};
 auto*control=qobject_cast<QDoubleSpinBox*>(find("property-gamma"));
 check("inline_gamma",control&&control->isVisible());
 if(control){control->setValue(.42);QMetaObject::invokeMethod(control,"editingFinished");}
 wait(300);check("native_setting",std::abs(gamma(a)-.42)<.001&&std::abs(gamma(b))<.001);
 check("setting_undo",history(m,true)&&std::abs(gamma(a))<.001);
 check("setting_redo",history(m,false)&&std::abs(gamma(a)-.42)<.001);
 wait(950);
 auto*enabled=qobject_cast<QCheckBox*>(find("enabled"));
 if(enabled)enabled->click();wait(300);check("native_bypass",enabled&&!obs_source_enabled(a));
 check("bypass_undo",history(m,true)&&obs_source_enabled(a));
 wait(950);
 auto*select=qobject_cast<QPushButton*>(find("select"));
 if(select)select->click();
 auto*up=d->findChild<QPushButton*>("aftermarket-inspect-filter-up");
 auto*down=d->findChild<QPushButton*>("aftermarket-inspect-filter-down");
 int old=obs_source_filter_get_index(s,a);
 if(select&&up&&down){if(old==0)up->click();else down->click();}
 wait(250);check("native_order",select&&obs_source_filter_get_index(s,a)!=old);
 check("order_undo",history(m,true)&&obs_source_filter_get_index(s,a)==old);
 wait(900);
 auto *dynamic=obs_source_create_private(info.id,"Dynamic graph",nullptr);
 obs_source_filter_add(s,dynamic);wait(950);
 auto *extra=qobject_cast<QCheckBox*>(findFor(dynamic,"property-extra"));
 check("dynamic_hidden",extra&&!findFor(dynamic,"property-amount"));
 if(extra)extra->click();wait(350);
 auto*amount=qobject_cast<QSpinBox*>(findFor(dynamic,"property-amount"));
 check("dynamic_reveal",amount&&amount->isVisible());
 if(amount){amount->setValue(7);QMetaObject::invokeMethod(amount,"editingFinished");}wait(300);
 auto*data=obs_source_get_settings(dynamic);check("group_setting",obs_data_get_int(data,"amount")==7);obs_data_release(data);
 auto*mode=qobject_cast<QComboBox*>(findFor(dynamic,"property-mode"));
 if(mode){mode->setCurrentIndex(1);QMetaObject::invokeMethod(mode,"activated",Q_ARG(int,1));}wait(300);
 data=obs_source_get_settings(dynamic);check("list_setting",QString::fromUtf8(obs_data_get_string(data,"mode"))=="b");obs_data_release(data);
 // Stale settings edit and undo must not overwrite another editor.
 auto*stale=qobject_cast<QDoubleSpinBox*>(find("property-gamma"));
 auto*external=obs_source_get_settings(a);obs_data_set_double(external,"gamma",.81);obs_source_update(a,external);obs_data_release(external);
 if(stale){stale->setValue(.12);QMetaObject::invokeMethod(stale,"editingFinished");}
 wait(300);check("stale_setting_refused",std::abs(gamma(a)-.81)<.001);
 // A real canvas gets substantially more room in graph mode.
 check("graph_focus_space",v&&v->height()>180);
 auto*direction=d->findChild<QPushButton*>("aftermarket-filter-graph-direction");
 if(direction)direction->click();wait(250);
 check("horizontal_layout",v&&direction&&v->sceneRect().width()>1000);
 d->setFloating(true);d->resize(1100,700);wait(300);
 if(v){v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->maximum()/2);v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/graph-horizontal.png");}
 if(direction)direction->click();wait(250);
 check("vertical_layout",v&&v->sceneRect().width()<400);
 obs_source_filter_remove(s,dynamic);obs_source_release(dynamic);wait(950);
 check("external_remove",v&&v->sceneRect().height()>0);
 if(v)v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/graph.png");
 if(t)t->click();wait(150);
 check("list_restored",v&&!v->isVisible());
 obs_source_remove(s);obs_source_release(a);obs_source_release(b);obs_source_release(s);m->close();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(3500,qApp,run);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
