#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsProxyWidget>
#include <QGraphicsPathItem>
#include <QMouseEvent>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QKeyEvent>
#include <QColorDialog>
#include <QInputDialog>
#include <QPlainTextEdit>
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
#include <functional>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"GRAPHCHECK %s=%d",n,ok);}
static void wait(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
static double gamma(obs_source_t*f){auto*s=obs_source_get_settings(f);double g=obs_data_get_double(s,"gamma");obs_data_release(s);return g;}
static bool history(QMainWindow*m,bool undo){auto*a=m->findChild<QAction*>(undo?"actionMainUndo":"actionMainRedo");if(!a||!a->isEnabled())return false;a->trigger();return true;}
static const char*fixtureName(void*){return "Graph property fixture";}
static void*fixtureCreate(obs_data_t*,obs_source_t*){return new int(0);}
static void fixtureDestroy(void*p){delete static_cast<int*>(p);}
static void fixtureDefaults(obs_data_t*d){obs_data_set_default_bool(d,"extra",false);obs_data_set_default_int(d,"amount",2);obs_data_set_default_string(d,"mode","a");obs_data_set_default_int(d,"tint",0x80402010);obs_data_set_default_string(d,"caption","Initial");}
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
 obs_properties_add_color_alpha(g,"tint","Tint");obs_properties_add_text(g,"caption","Caption",OBS_TEXT_MULTILINE);obs_properties_add_text(g,"password","Password",OBS_TEXT_PASSWORD);obs_properties_add_group(p,"group","Advanced",OBS_GROUP_NORMAL,g);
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
 // Drive actual viewport mouse events from a node grip to a later node.
 auto grip=[&](obs_source_t*f){
  if(v)for(auto*item:v->scene()->items())if(item->data(0).toString()=="am-drag:"+QString::fromUtf8(obs_source_get_uuid(f)))return item;
  return static_cast<QGraphicsItem*>(nullptr);
 };
 auto drag=[&](obs_source_t*f,obs_source_t*dest,std::function<void()> concurrent={}){
  auto*g=grip(f),*h=grip(dest);if(!g||!h)return false;
  auto start=v->mapFromScene(g->sceneBoundingRect().center()),end=v->mapFromScene(h->sceneBoundingRect().center()+QPointF(110,0));
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){
   QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);
   QApplication::sendEvent(v->viewport(),&e);
  };
  if(!v->viewport()->rect().contains(start)||!v->viewport()->rect().contains(end))return false;
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);
  send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  if(concurrent)concurrent();
  send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);return true;
 };
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 auto*first=obs_source_filter_get_index(s,a)>obs_source_filter_get_index(s,b)?a:b;
 auto*last=first==a?b:a;int prior=obs_source_filter_get_index(s,first),lastIndex=obs_source_filter_get_index(s,last);
 bool dragged=drag(first,last);wait(350);
 check("drag_reorders",dragged&&obs_source_filter_get_index(s,first)==lastIndex);
 check("drag_undo",dragged&&history(m,true)&&obs_source_filter_get_index(s,first)==prior);
 wait(950);
 // A concurrent native mutation between press and release must win.
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 int dynamicPrior=obs_source_filter_get_index(s,dynamic);
 bool staleDrag=drag(first,last,[&]{obs_source_filter_set_index(s,dynamic,size_t(prior));});
 wait(350);
 check("stale_drag_refused",staleDrag&&obs_source_filter_get_index(s,dynamic)==prior&&obs_source_filter_get_index(s,first)==prior-1);
 obs_source_filter_set_index(s,dynamic,size_t(dynamicPrior));wait(950);

 // Port-to-port wiring must translate to one native order mutation.
 auto port=[&](const QString&tag){
  if(v)for(auto*item:v->scene()->items())if(item->data(0).toString()==tag)return item;
  return static_cast<QGraphicsItem*>(nullptr);
 };
 auto uid=[](obs_source_t*f){return QString::fromUtf8(obs_source_get_uuid(f));};
 auto wire=[&](const QString&from,const QString&to,std::function<void()> concurrent={}){
  auto*g=port(from),*h=port(to);if(!g||!h)return false;
  QPoint start=v->mapFromScene(g->sceneBoundingRect().center()),end=v->mapFromScene(h->sceneBoundingRect().center());
  if(!v->viewport()->rect().contains(start)||!v->viewport()->rect().contains(end))return false;
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){
   QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);
   QApplication::sendEvent(v->viewport(),&e);
  };
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);
  send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  if(concurrent)concurrent();
  send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);return true;
 };
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 int beforeWire=obs_source_filter_get_index(s,last);
 bool wired=wire("am-out:"+uid(last),"am-in:"+uid(first));wait(350);
 check("wire_reorder",wired&&obs_source_filter_get_index(s,last)==prior);
 check("wire_undo",wired&&history(m,true)&&obs_source_filter_get_index(s,last)==beforeWire);
 wait(950);
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 bool reverse=wire("am-in:"+uid(first),"am-out:"+uid(last));wait(350);
 check("wire_reverse",reverse&&obs_source_filter_get_index(s,last)==prior);
 check("wire_reverse_undo",reverse&&history(m,true)&&obs_source_filter_get_index(s,last)==beforeWire);
 wait(950);
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 bool invalid=wire("am-out:"+uid(last),"am-out:"+uid(first));wait(250);
 check("wire_wrong_direction",invalid&&obs_source_filter_get_index(s,last)==beforeWire);
 bool self=wire("am-out:"+uid(last),"am-in:"+uid(last));wait(250);
 check("wire_self_refused",self&&obs_source_filter_get_index(s,last)==beforeWire);
 bool changed=wire("am-out:"+uid(last),"am-in:"+uid(first),[&]{obs_source_filter_set_index(s,dynamic,size_t(prior));});
 wait(350);
 check("wire_stale_refused",changed&&obs_source_filter_get_index(s,dynamic)==prior&&obs_source_filter_get_index(s,last)==beforeWire-1);
 obs_source_filter_set_index(s,dynamic,size_t(dynamicPrior));wait(950);
 // Endpoint connections use the same insertion semantics.
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 bool sourceWired=wire("am-out:@source","am-in:"+uid(last));wait(350);
 check("wire_source_endpoint",sourceWired&&obs_source_filter_get_index(s,last)==prior);
 check("wire_source_undo",sourceWired&&history(m,true)&&obs_source_filter_get_index(s,last)==beforeWire);wait(950);
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->maximum());
 bool outputWired=wire("am-out:"+uid(last),"am-in:@output");wait(350);
 check("wire_output_endpoint",outputWired&&obs_source_filter_get_index(s,last)==0);
 check("wire_output_undo",outputWired&&history(m,true)&&obs_source_filter_get_index(s,last)==beforeWire);wait(950);
 auto*swatch=qobject_cast<QPushButton*>(findFor(dynamic,"property-tint"));
 if(swatch)swatch->click();wait(100);
 QColorDialog*picker=nullptr;for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QColorDialog*>(w);c&&c->isVisible())picker=c;
 check("color_picker",picker&&picker->testOption(QColorDialog::ShowAlphaChannel));
 if(picker){picker->setCurrentColor(QColor(17,34,51,68));picker->accept();}wait(300);
 data=obs_source_get_settings(dynamic);check("color_native_abgr",obs_data_get_int(data,"tint")==0x44332211);obs_data_release(data);
 bool undone=picker&&history(m,true);data=obs_source_get_settings(dynamic);check("color_undo",undone&&obs_data_get_int(data,"tint")==0x80402010);obs_data_release(data);
 wait(950);
 swatch=qobject_cast<QPushButton*>(findFor(dynamic,"property-tint"));if(swatch)swatch->click();wait(100);
 QColorDialog*cancel=nullptr;for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QColorDialog*>(w);c&&c->isVisible())cancel=c;
 if(cancel){cancel->setCurrentColor(QColor(255,0,0,0));cancel->reject();}wait(250);
 data=obs_source_get_settings(dynamic);check("color_cancel",cancel&&obs_data_get_int(data,"tint")==0x80402010);obs_data_release(data);

 auto*caption=qobject_cast<QPushButton*>(findFor(dynamic,"property-caption"));
 if(caption)caption->click();wait(100);
 QInputDialog*textDialog=nullptr;for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QInputDialog*>(w);c&&c->isVisible())textDialog=c;
 check("multiline_editor",textDialog&&textDialog->findChild<QPlainTextEdit*>()&&!findFor(dynamic,"property-password"));
 if(textDialog){textDialog->setTextValue("First line\nSecond line");textDialog->accept();}wait(300);
 data=obs_source_get_settings(dynamic);check("multiline_native",QString::fromUtf8(obs_data_get_string(data,"caption"))=="First line\nSecond line");obs_data_release(data);
 bool textUndo=textDialog&&history(m,true);data=obs_source_get_settings(dynamic);
 check("multiline_undo",textUndo&&QString::fromUtf8(obs_data_get_string(data,"caption"))=="Initial");obs_data_release(data);wait(950);
 // Free placement changes geometry, never OBS processing order.
 auto*free=d->findChild<QPushButton*>("aftermarket-filter-graph-free");
 auto*reset=d->findChild<QPushButton*>("aftermarket-filter-graph-reset");
 check("free_controls",free&&reset);
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 auto position=[&](obs_source_t*f){auto*g=grip(f);return g?g->sceneBoundingRect().center():QPointF(-1,-1);};
 auto relocate=[&](obs_source_t*f,QPointF delta){
  auto*g=grip(f);if(!g)return false;
  QPoint start=v->mapFromScene(g->sceneBoundingRect().center()),end=v->mapFromScene(g->sceneBoundingRect().center()+delta);
  if(!v->viewport()->rect().contains(start)||!v->viewport()->rect().contains(end))return false;
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){
   QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);
   QApplication::sendEvent(v->viewport(),&e);
  };
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);
  send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);return true;
 };
 if(free)free->click();wait(200);
 QPointF original=position(first);int nativeBefore=obs_source_filter_get_index(s,first);
 bool moved=free&&relocate(first,QPointF(30,85));wait(350);
 QPointF placed=position(first);
 check("free_move",moved&&QLineF(original,placed).length()>60);
 check("free_native_unchanged",moved&&obs_source_filter_get_index(s,first)==nativeBefore);
 if(t)t->click();wait(150);if(t)t->click();wait(350);
 check("free_reopen",moved&&QLineF(placed,position(first)).length()<2);
 if(direction)direction->click();wait(250);if(direction)direction->click();wait(250);
 check("free_orientation_restore",moved&&QLineF(placed,position(first)).length()<2);
 // Read the actual persisted configuration, not just the view's cache.
 const QString layoutPath=QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/home/.config/obs-studio/plugin_config/aftermarket/filter-graph-layouts.json";
 auto persisted=[&](){
  QFile f(layoutPath);if(!f.open(QIODevice::ReadOnly))return QJsonObject{};
  auto outer=QJsonDocument::fromJson(f.readAll()).object();
  auto payload=outer.value("types").toObject().value("filter-graph:v1:horizontal").toObject().value(uid(s)).toString();
  return QJsonDocument::fromJson(payload.toUtf8()).object().value("positions").toObject();
 };
 const auto stored=persisted().value(uid(first)).toArray();
 check("free_disk_saved",stored.size()==2&&std::abs(stored[0].toDouble()+139-placed.x())<9&&
       std::abs(stored[1].toDouble()-2-placed.y())<9&&!(QFileInfo(layoutPath).permissions()&(QFileDevice::ReadGroup|QFileDevice::WriteGroup|QFileDevice::ReadOther|QFileDevice::WriteOther)));
 // A drop directly over a neighbouring node must not hide its controls.
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 bool collision=relocate(first,position(last)-position(first));wait(300);
 check("free_overlap_refused",collision&&QLineF(placed,position(first)).length()<2&&persisted().value(uid(first)).toArray()==stored);
 // Fit the entire canvas, not just one node; jump back to a selected node.
 auto*fitAll=d->findChild<QPushButton*>("aftermarket-filter-graph-fit-all");
 auto*focusNode=d->findChild<QPushButton*>("aftermarket-filter-graph-focus");
 if(fitAll)fitAll->click();wait(200);
 bool fits=v&&fitAll&&v->viewport()->rect().adjusted(-2,-2,2,2).contains(v->mapFromScene(v->sceneRect()).boundingRect());
 check("fit_all",fits);
 auto*chosen=qobject_cast<QPushButton*>(findFor(first,"select"));
 if(chosen)chosen->click();
 if(focusNode)focusNode->click();wait(200);
 check("focus_selected",focusNode&&chosen&&v->transform().m11()>=.75&&v->viewport()->rect().contains(v->mapFromScene(position(first))));
 // Middle-button pan works even over a property widget and never edits it.
 auto*controlPan=qobject_cast<QDoubleSpinBox*>(findFor(first,"property-gamma"));
 bool middle=false;
 if(v&&controlPan){
  const int oldX=v->horizontalScrollBar()->value(),oldY=v->verticalScrollBar()->value();
  auto start=v->mapFromScene(position(first)+QPointF(0,80));
  auto end=start+QPoint(-100,-80);
  if(v->viewport()->rect().contains(start)&&v->viewport()->rect().contains(end)){
   auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){
    QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);
    QApplication::sendEvent(v->viewport(),&e);
   };
   const double before=gamma(first);
   send(QEvent::MouseButtonPress,start,Qt::MiddleButton,Qt::MiddleButton);
   send(QEvent::MouseMove,end,Qt::NoButton,Qt::MiddleButton);
   send(QEvent::MouseButtonRelease,end,Qt::MiddleButton,Qt::NoButton);
   middle=(v->horizontalScrollBar()->value()!=oldX||v->verticalScrollBar()->value()!=oldY)&&gamma(first)==before;
  }
 }
 check("middle_pan",middle);
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 if(auto*fit=d->findChild<QPushButton*>("aftermarket-filter-graph-fit-node"))fit->click();wait(150);
 // The free arrangement belongs to the source; it is not inherited by a
 // different source, and a return reloads it from the persisted store.
 auto *other=obs_source_create("color_source_v3","Other graph layout",nullptr,nullptr);
 auto *otherFilter=obs_source_create_private("color_filter_v2","Other filter",nullptr);
 auto *otherScene=obs_frontend_get_current_scene();auto *otherItem=obs_scene_add(obs_scene_from_source(otherScene),other);obs_source_release(otherScene);
 obs_source_filter_add(other,otherFilter);obs_sceneitem_select(i,false);obs_sceneitem_select(otherItem,true);wait(950);
 check("free_source_isolated",position(first)==QPointF(-1,-1)&&position(otherFilter)!=QPointF(-1,-1));
 obs_sceneitem_select(otherItem,false);obs_sceneitem_select(i,true);obs_sceneitem_remove(otherItem);
 obs_source_remove(other);obs_source_release(otherFilter);obs_source_release(other);wait(950);
 check("free_source_restore",QLineF(placed,position(first)).length()<2);
 check("source_view_reset",v&&v->horizontalScrollBar()->value()==v->horizontalScrollBar()->minimum()&&v->verticalScrollBar()->value()==v->verticalScrollBar()->minimum());
 // Rewiring still changes order even in Free mode; a positioned node
 // remains pinned to the same location through order changes and undo.
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 bool freeWire=wire("am-out:"+uid(last),"am-in:"+uid(first));wait(350);
 check("free_wire_reorders",freeWire&&obs_source_filter_get_index(s,last)==prior&&QLineF(placed,position(first)).length()<2);
 check("free_wire_undo",freeWire&&history(m,true)&&obs_source_filter_get_index(s,last)==beforeWire);wait(950);
 // The native rewire can put an automatic card underneath a pinned card.
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 bool overlapWire=wire("am-out:"+uid(last),"am-in:"+uid(first));wait(350);
 auto rectFor=[&](obs_source_t*f){
  auto*control=findFor(f,"select");
  if(control)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item);p&&p->widget()->isAncestorOf(control))return p->sceneBoundingRect();
  return QRectF{};
 };
 const bool overlapped=rectFor(first).intersects(rectFor(last));
 auto*tidy=d->findChild<QPushButton*>("aftermarket-filter-graph-tidy");
 if(tidy)tidy->click();wait(350);
 check("tidy_overlap",overlapWire&&overlapped&&tidy&&!rectFor(first).intersects(rectFor(last)));
 check("tidy_pinned",tidy&&QLineF(placed,position(first)).length()<2&&obs_source_filter_get_index(s,last)==prior);
 check("tidy_persisted",tidy&&persisted().contains(uid(last)));
 if(overlapWire)history(m,true);wait(950);

 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 // Capture the actual non-linear layout before resetting it.
 if(v)v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/graph-free.png");

 // Reset returns geometry to the native order without editing it.
 if(reset)reset->click();wait(300);
 check("free_reset",moved&&reset&&QLineF(original,position(first)).length()<2&&obs_source_filter_get_index(s,first)==nativeBefore);
 check("free_reset_persisted",persisted().isEmpty());
 if(free&&free->isChecked())free->click();wait(200);
 // At overview scale the canvas is read-only: double-click to focus a
 // real node instead of accidentally changing a tiny embedded control.
 d->resize(620,620);wait(250);if(fitAll)fitAll->click();wait(250);
 bool overview=v&&fitAll&&v->transform().m11()<.5&&v->viewport()->rect().adjusted(-2,-2,2,2).contains(v->mapFromScene(v->sceneRect()).boundingRect());
 check("overview_narrow",overview);
 bool overviewFocus=false,overviewSafe=false;
 if(overview){
  auto*g=grip(first);
  auto*toggle=qobject_cast<QCheckBox*>(findFor(first,"enabled"));
  QGraphicsProxyWidget*proxy=nullptr;
  if(toggle)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item);p&&p->widget()->isAncestorOf(toggle)){proxy=p;break;}
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){
   QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);
   QApplication::sendEvent(v->viewport(),&e);
  };
  if(proxy&&toggle){
   auto pos=v->mapFromScene(proxy->mapToScene(proxy->subWidgetRect(toggle).center()));
   bool enabled=obs_source_enabled(first);
   send(QEvent::MouseButtonPress,pos,Qt::LeftButton,Qt::LeftButton);
   send(QEvent::MouseButtonRelease,pos,Qt::LeftButton,Qt::NoButton);wait(150);
   overviewSafe=obs_source_enabled(first)==enabled;
  }
  if(g){
   auto pos=v->mapFromScene(g->sceneBoundingRect().center()+QPointF(0,35));
   send(QEvent::MouseButtonDblClick,pos,Qt::LeftButton,Qt::LeftButton);
   send(QEvent::MouseButtonRelease,pos,Qt::LeftButton,Qt::NoButton);
   wait(250);
   overviewFocus=v->transform().m11()>=.75&&v->viewport()->rect().contains(v->mapFromScene(position(first)));
  }
 }
 check("overview_read_only",overviewSafe);
 check("overview_doubleclick_focus",overviewFocus);
 d->resize(1100,700);wait(250);
 if(auto*fit=d->findChild<QPushButton*>("aftermarket-filter-graph-fit-node"))fit->click();wait(150);

 if(v){v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->maximum()/2);v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/graph-horizontal.png");}
 // Use an actual async-capable input with sync and async filters.
 obs_source_info inputInfo{};inputInfo.id="am_graph_async_input";inputInfo.type=OBS_SOURCE_TYPE_INPUT;inputInfo.output_flags=OBS_SOURCE_ASYNC_VIDEO;
 inputInfo.get_name=fixtureName;inputInfo.create=fixtureCreate;inputInfo.destroy=fixtureDestroy;obs_register_source(&inputInfo);
 obs_source_info asyncInfo=info;asyncInfo.id="am_graph_async_filter";asyncInfo.output_flags=OBS_SOURCE_ASYNC_VIDEO;asyncInfo.filter_video=[](void*,obs_source_frame*f){return f;};obs_register_source(&asyncInfo);
 auto*mixed=obs_source_create(inputInfo.id,"Mixed graph fixture",nullptr,nullptr);
 auto*sync=obs_source_create_private("color_filter_v2","Synchronous",nullptr);
 auto*async=obs_source_create_private(asyncInfo.id,"Asynchronous",nullptr);
 auto*scene2=obs_frontend_get_current_scene();auto*item2=obs_scene_add(obs_scene_from_source(scene2),mixed);obs_source_release(scene2);
 obs_source_filter_add(mixed,sync);obs_source_filter_add(mixed,async);
 obs_sceneitem_select(i,false);obs_sceneitem_select(item2,true);wait(950);
 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 int syncBefore=obs_source_filter_get_index(mixed,sync),asyncBefore=obs_source_filter_get_index(mixed,async);
 bool mixedWired=wire("am-out:"+uid(async),"am-in:"+uid(sync));wait(350);
 check("wire_category_refused",mixedWired&&syncBefore==1&&asyncBefore==0&&obs_source_filter_get_index(mixed,sync)==syncBefore&&obs_source_filter_get_index(mixed,async)==asyncBefore);
 obs_sceneitem_select(item2,false);obs_sceneitem_select(i,true);
 obs_sceneitem_remove(item2);obs_source_remove(mixed);obs_source_release(sync);obs_source_release(async);obs_source_release(mixed);wait(950);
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
