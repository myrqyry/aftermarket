#include <obs-module.h>
#include <obs.hpp>
#include <QMetaType>
Q_DECLARE_METATYPE(OBSSource);
#include <graphics/graphics.h>
#include <graphics/vec4.h>
#include <vector>
#include <cstring>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QScreen>
#include <QBoxLayout>
#include <QMainWindow>
#include <QDockWidget>
#include <QDialog>
#include <QListWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsProxyWidget>
#include <QGraphicsPathItem>
#include <QGraphicsEllipseItem>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QKeyEvent>
#include <QColorDialog>
#include <QInputDialog>
#include <QFileDialog>
#include <QFontDialog>
#include <QDir>
#include <QPlainTextEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QToolButton>
#include <QPointer>
#include <QScrollBar>
#include <QScrollArea>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QAction>
#include <QMenu>
#include <QMessageBox>
#include <QTabBar>
#include <QDialogButtonBox>
#include <QContextMenuEvent>
#include <QTimer>
#include <QEventLoop>
#include <QElapsedTimer>
#include <algorithm>
#include <QLabel>
#include <QTextDocument>
#include <QLineEdit>
#include <cmath>
#include <functional>
#include <atomic>
#include <array>
#include <util/platform.h>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"GRAPHCHECK %s=%d",n,ok);}
static void wait(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
static QAbstractButton *graphButton(QWidget *root,const QString &name){return root?root->findChild<QAbstractButton*>(name):nullptr;}
static QAction *graphAction(QWidget *root,const QString &name){return root?root->findChild<QAction*>(name):nullptr;}
static bool graphHas(QWidget *root,const QString &name){return graphButton(root,name)||graphAction(root,name);}
static bool graphChecked(QWidget *root,const QString &name){if(auto *b=graphButton(root,name))return b->isChecked();if(auto *a=graphAction(root,name))return a->isChecked();return false;}
static void graphActivate(QWidget *root,const QString &name){if(auto *b=graphButton(root,name))b->click();else if(auto *a=graphAction(root,name))a->trigger();}
static double gamma(obs_source_t*f){auto*s=obs_source_get_settings(f);double g=obs_data_get_double(s,"gamma");obs_data_release(s);return g;}
static bool history(QMainWindow*m,bool undo){auto*a=m->findChild<QAction*>(undo?"actionMainUndo":"actionMainRedo");if(!a||!a->isEnabled())return false;a->trigger();return true;}
static const char*fixtureName(void*){return "Graph property fixture";}
static void*fixtureCreate(obs_data_t*,obs_source_t*){return new int(0);}
static void fixtureDestroy(void*p){delete static_cast<int*>(p);}
static void fixtureDefaults(obs_data_t*d){obs_data_set_default_bool(d,"extra",false);obs_data_set_default_int(d,"amount",2);obs_data_set_default_string(d,"mode","a");obs_data_set_default_int(d,"tint",0x80402010);obs_data_set_default_string(d,"caption","Initial");obs_data_set_default_bool(d,"ordinary",false);obs_data_set_default_string(d,"single","First");}
static bool modified(obs_properties_t*p,obs_property_t*,obs_data_t*d){
 obs_property_set_visible(obs_properties_get(p,"amount"),obs_data_get_bool(d,"extra"));return true;
}
static obs_properties_t*fixtureProps(void*){
 auto*p=obs_properties_create();
 auto*g=obs_properties_create();
 auto*extra=obs_properties_add_bool(g,"extra","Extra controls");
 obs_property_set_modified_callback(extra,modified);
 obs_properties_add_int(g,"amount","Amount",0,10,1);
 obs_properties_add_bool(g,"ordinary","Ordinary flag");obs_properties_add_text(g,"single","Single line",OBS_TEXT_DEFAULT);
 auto*mode=obs_properties_add_list(g,"mode","Mode",OBS_COMBO_TYPE_LIST,OBS_COMBO_FORMAT_STRING);
 obs_property_list_add_string(mode,"A","a");obs_property_list_add_string(mode,"B","b");obs_property_list_add_string(mode,"Disabled","c");obs_property_list_item_disable(mode,2,true);
 obs_properties_add_color_alpha(g,"tint","Tint");obs_properties_add_text(g,"caption","A & B <1>",OBS_TEXT_MULTILINE);obs_properties_add_text(g,"password","Password",OBS_TEXT_PASSWORD);obs_properties_add_path(g,"file","File",OBS_PATH_FILE,"Text (*.txt)",qgetenv("PRESET_ROOT").constData());
 obs_properties_add_path(g,"directory","Directory",OBS_PATH_DIRECTORY,nullptr,qgetenv("PRESET_ROOT").constData());
 obs_properties_add_font(g,"font","Font");
 auto*longSlider=obs_properties_add_int_slider(g,"long_slider","Detailed frequency crossover compensation",0,100000,1);
 obs_property_int_set_suffix(longSlider," Hz");

 obs_properties_add_group(p,"group","Advanced",OBS_GROUP_NORMAL,g);
 return p;
}
// Separate two-process persistence check using a real saved OBS scene.
static void restartProbe(bool seed){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*d=m?m->findChild<QDockWidget*>("aftermarket-source-inspector-dock"):nullptr;
 const QString root=QString::fromUtf8(qgetenv("PRESET_ROOT"));
 QFile evidence(root+"/restart-position.json");
 obs_source_t *source=nullptr,*filter=nullptr;
 auto*scene=obs_frontend_get_current_scene();
 auto*sc=scene?obs_scene_from_source(scene):nullptr;
 obs_sceneitem_t*item=nullptr;
 if(seed&&sc){
  source=obs_source_create("color_source_v3","Restart layout fixture",nullptr,nullptr);
  filter=obs_source_create_private("color_filter_v2","Restart layout filter",nullptr);
  if(source&&filter){obs_source_filter_add(source,filter);item=obs_scene_add(sc,source);}
 }else if(sc){
  item=obs_scene_find_source(sc,"Restart layout fixture");
  if(item){source=obs_source_get_ref(obs_sceneitem_get_source(item));
   if(source)obs_source_enum_filters(source,[](obs_source_t*,obs_source_t*f,void*p){
    auto**out=static_cast<obs_source_t**>(p);
    if(!*out&&QString::fromUtf8(obs_source_get_name(f))=="Restart layout filter")*out=obs_source_get_ref(f);
   },&filter);
  }
 }
 auto finish=[&]{if(filter)obs_source_release(filter);if(source)obs_source_release(source);if(scene)obs_source_release(scene);if(m)m->close();};
 if(!d||!item||!filter||!source){check(seed?"restart_seed_setup":"restart_loaded_scene",false);finish();return;}
 obs_sceneitem_select(item,true);d->show();d->setFloating(true);d->resize(1100,700);wait(1100);
 auto*t=d->findChild<QPushButton*>("aftermarket-inspect-filter-graph-toggle");
 if(t&&!t->isChecked())t->click();wait(250);
 if(!graphChecked(d,"aftermarket-filter-graph-direction"))graphActivate(d,"aftermarket-filter-graph-direction");wait(250);
 if(!graphChecked(d,"aftermarket-filter-graph-free"))graphActivate(d,"aftermarket-filter-graph-free");wait(250);
 auto*v=d->findChild<QGraphicsView*>("aftermarket-filter-graph");
 auto uid=[](obs_source_t*f){return QString::fromUtf8(obs_source_get_uuid(f));};
 auto grip=[&](){if(v)for(auto*item:v->scene()->items())if(item->data(0).toString()=="am-drag:"+uid(filter))return item;return static_cast<QGraphicsItem*>(nullptr);};
 if(!v||!graphHas(d,"aftermarket-filter-graph-free")||!grip()){check(seed?"restart_seed_canvas":"restart_loaded_canvas",false);finish();return;}
 if(seed){
  QPointF before=grip()->sceneBoundingRect().center();
  auto start=v->mapFromScene(before),end=v->mapFromScene(before+QPointF(15,100));
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){
   QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);
   QApplication::sendEvent(v->viewport(),&e);
  };
  const bool inView=v->viewport()->rect().contains(start)&&v->viewport()->rect().contains(end);
  if(inView){send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);}
  wait(350);
  const QPointF after=grip()->sceneBoundingRect().center();
  QJsonObject obj{{"source",uid(source)},{"filter",uid(filter)},{"x",after.x()},{"y",after.y()}};
  bool saved=evidence.open(QIODevice::WriteOnly)&&evidence.write(QJsonDocument(obj).toJson())>0;evidence.close();
  check("restart_seed_moved",inView&&saved&&QLineF(before,after).length()>50);
  obs_frontend_save();wait(500);
 }else{
  bool read=evidence.open(QIODevice::ReadOnly);
  auto obj=QJsonDocument::fromJson(evidence.readAll()).object();
  check("restart_saved_ids",read&&obj.value("source").toString()==uid(source)&&obj.value("filter").toString()==uid(filter));
  auto actual=grip()->sceneBoundingRect().center();
  check("restart_saved_position",read&&QLineF(actual,QPointF(obj.value("x").toDouble(),obj.value("y").toDouble())).length()<2);
 }
 finish();
}
static void auxiliaryProbe(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*d=m?m->findChild<QDockWidget*>("aftermarket-source-inspector-dock"):nullptr;
 auto*scene=obs_frontend_get_current_scene();auto*sc=scene?obs_scene_from_source(scene):nullptr;
 auto*color=obs_data_create();
 obs_data_set_int(color,"width",160);obs_data_set_int(color,"height",96);obs_data_set_int(color,"color",0xff2050e0);
 auto*parent=obs_source_create("color_source_v3","Aux parent",color,nullptr);
 obs_data_set_int(color,"color",0xff40d020);
 auto*texture=obs_source_create("color_source_v3","Aux texture",color,nullptr);obs_data_release(color);
 auto*settings=obs_data_create();
 obs_data_set_int(settings,"preset",1);obs_data_set_int(settings,"preset_schema",2);
 obs_data_set_string(settings,"shader_file","shaders/root/filter.spatial_studio.effect");
 obs_data_set_int(settings,"param_environment_mode",1);obs_data_set_double(settings,"param_panel_opacity",0);
 auto*filter=obs_source_create_private("hypershader_filter","Spatial aux",settings);obs_data_release(settings);
 auto *neighbor=obs_source_create_private("color_filter_v2","Unchanged graph neighbor",nullptr);
 auto finish=[&]{if(neighbor)obs_source_release(neighbor);if(filter)obs_source_release(filter);if(parent)obs_source_release(parent);if(texture)obs_source_release(texture);if(scene)obs_source_release(scene);if(m)m->close();};
 if(!d||!sc||!parent||!texture||!filter){check("aux_setup",false);finish();return;}
 auto*item=obs_scene_add(sc,parent);auto*textureItem=obs_scene_add(sc,texture);
 obs_sceneitem_select(textureItem,false);obs_sceneitem_select(item,true);obs_source_filter_add(parent,filter);
 if(neighbor){obs_source_set_enabled(neighbor,false);obs_source_filter_add(parent,neighbor);obs_source_filter_set_index(parent,filter,0);}
 obs_source_inc_showing(texture);wait(2000);
 d->show();d->setFloating(true);d->resize(1300,800);wait(950);
 auto*t=d->findChild<QPushButton*>("aftermarket-inspect-filter-graph-toggle");
 if(t&&!t->isChecked())t->click();wait(350);
 auto*v=d->findChild<QGraphicsView*>("aftermarket-filter-graph");
 auto uid=[](obs_source_t*f){return QString::fromUtf8(obs_source_get_uuid(f));};
 auto port=[&](const QString&tag){if(v)for(auto*item:v->scene()->items())if(item->data(0).toString()==tag)return item;return static_cast<QGraphicsItem*>(nullptr);};
 auto neighborControl=[&]()->QWidget*{
  if(v&&neighbor)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
   if(auto*w=p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(neighbor)+"-select"))return w;
  return nullptr;
 };
 QPointer<QWidget> neighborIdentity=neighborControl();
 auto affectedControl=[&]()->QWidget*{
  if(v&&filter)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
   if(auto*w=p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(filter)+"-select"))return w;
  return nullptr;
 };
 QPointer<QWidget> affectedIdentity=affectedControl();

 const auto input="am-aux-in:"+uid(filter)+":0",output="am-aux-out:"+uid(texture);
 check("aux_dynamic_slots",port(input)&&port("am-aux-in:"+uid(filter)+":3")&&!port("am-aux-in:"+uid(filter)+":4"));
 check("aux_safe_source",port(output)&&!port("am-aux-out:"+uid(parent)));
 auto wire=[&](const QString&from,const QString&to,std::function<void()> concurrent={}){
  auto*g=port(from),*h=port(to);if(!g||!h)return false;
  const auto a=g->sceneBoundingRect().center(),b=h->sceneBoundingRect().center();
  const auto delta=b-a;
  const qreal scale=std::min({1.,(v->viewport()->width()-40.)/std::max(1.,std::abs(delta.x())),(v->viewport()->height()-40.)/std::max(1.,std::abs(delta.y()))});
  v->resetTransform();v->scale(scale,scale);
  v->centerOn((a+b)/2);
  auto start=v->mapFromScene(g->sceneBoundingRect().center()),end=v->mapFromScene(h->sceneBoundingRect().center());
  if(!v->viewport()->rect().contains(start)||!v->viewport()->rect().contains(end))return false;
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);QApplication::sendEvent(v->viewport(),&e);};
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  if(concurrent)concurrent();
  send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);return true;
 };
 auto capture=[&]{
  std::vector<uint8_t> frame;obs_enter_graphics();
  auto*target=gs_texrender_create(GS_RGBA,GS_ZS_NONE);auto*stage=gs_stagesurface_create(160,96,GS_RGBA);
  if(target&&stage&&gs_texrender_begin(target,160,96)){
   gs_projection_push();gs_matrix_push();gs_matrix_identity();gs_ortho(0,160,0,96,-100,100);
   vec4 clear{};gs_clear(GS_CLEAR_COLOR,&clear,0,0);obs_source_video_render(parent);
   gs_matrix_pop();gs_projection_pop();gs_texrender_end(target);
   if(auto*tex=gs_texrender_get_texture(target)){gs_stage_texture(stage,tex);uint8_t*p=nullptr;uint32_t pitch=0;
    if(gs_stagesurface_map(stage,&p,&pitch)){frame.resize(160*96*4);for(int y=0;y<96;y++)std::memcpy(frame.data()+y*160*4,p+y*pitch,160*4);gs_stagesurface_unmap(stage);}}
  }
  if(stage)gs_stagesurface_destroy(stage);if(target)gs_texrender_destroy(target);obs_leave_graphics();return frame;
 };
 auto stableFrame=[&]{std::vector<uint8_t> f;for(int i=0;i<8;i++){f=capture();wait(35);}return f;};
 auto dry=stableFrame();
 bool lit=false;
 bool wired=wire(output,input,[&]{auto*a=port(input),*b=port("am-in:"+uid(filter));lit=a&&b&&a->opacity()>.9&&b->opacity()<.6;});wait(500);
 auto bound=[&]{auto*s=obs_source_get_settings(filter);bool ok=obs_data_get_int(s,"channel0_type")==2&&QString::fromUtf8(obs_data_get_string(s,"channel0_source"))=="hs-source:v1:"+uid(texture);obs_data_release(s);return ok;};
 check("aux_highlights",wired&&lit);
 check("aux_native_binding",wired&&bound()&&obs_source_filter_get_index(parent,filter)==0);
 auto wet=stableFrame();
 check("aux_render",wet.size()==160*96*4&&dry.size()==wet.size()&&dry!=wet&&wet[(48*160+80)*4+1]>150);
 check("aux_undo",wired&&history(m,true)&&!bound());wait(950);
 check("aux_render_undo",stableFrame()==dry);
 check("aux_redo",wired&&history(m,false)&&bound());wait(950);
 if(v)v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/auxiliary.png");
 auto*clearButton=d->findChild<QPushButton*>("aftermarket-graph-"+uid(filter)+"-aux-clear-0");
 if(!clearButton&&v)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item)){
  if(auto*b=p->widget()->findChild<QPushButton*>("aftermarket-graph-"+uid(filter)+"-aux-clear-0")){clearButton=b;break;}
 }
 if(clearButton)clearButton->click();wait(500);
 check("aux_disconnect",clearButton&&!bound()&&stableFrame()==dry);
 // Guard the commit even if an eligible source becomes filtered after drag begins.
 auto*blocker=obs_source_create_private("color_filter_v2","Aux dependency guard",nullptr);
 bool attempted=wire(output,input,[&]{obs_source_filter_add(texture,blocker);});wait(2000);
 check("aux_stale_source_refused",attempted&&!bound()&&!port(output));
 obs_source_filter_remove(texture,blocker);obs_source_release(blocker);wait(2200);
 check("aux_source_reappears",port(output)!=nullptr);
 auto*newSettings=obs_source_get_settings(filter);
 obs_data_set_string(newSettings,"shader_file","shaders/root/filter.hue_correct.effect");obs_source_update(filter,newSettings);obs_data_release(newSettings);
 wait(2500);
 check("aux_shader_switch",!port(input)&&!port(output));
 obs_source_dec_showing(texture);check("aux_neighbor_identity",neighborIdentity&&neighborIdentity==neighborControl());
 check("aux_affected_identity",affectedIdentity&&affectedIdentity==affectedControl());
 finish();
}
static void sidechainProbe(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*d=m?m->findChild<QDockWidget*>("aftermarket-source-inspector-dock"):nullptr;
 auto*scene=obs_frontend_get_current_scene();auto*sc=scene?obs_scene_from_source(scene):nullptr;
 obs_source_info info{};info.id="am_sidechain_audio";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;
 info.get_name=fixtureName;info.create=fixtureCreate;info.destroy=fixtureDestroy;obs_register_source(&info);
 auto*parent=obs_source_create(info.id,"Sidechain receiver",nullptr,nullptr);
 auto*voice=obs_source_create(info.id,"Sidechain voice",nullptr,nullptr);
 auto*settings=obs_data_create();obs_data_set_int(settings,"mode",1);obs_data_set_double(settings,"threshold",0);
 obs_data_set_int(settings,"route1_source",11);obs_data_set_int(settings,"route1_target",5);obs_data_set_double(settings,"route1_amount",-1);
 auto*filter=obs_source_create_private("hyperdsp_dynamics_filter","Sidechain dynamics",settings);obs_data_release(settings);
 auto *neighbor=obs_source_create_private("gain_filter","Unchanged graph neighbor",nullptr);
 auto finish=[&]{if(neighbor)obs_source_release(neighbor);if(filter)obs_source_release(filter);if(parent)obs_source_release(parent);if(voice)obs_source_release(voice);if(scene)obs_source_release(scene);if(m)m->close();};
 if(!d||!sc||!parent||!voice||!filter){check("side_setup",false);finish();return;}
 auto*item=obs_scene_add(sc,parent);auto*voiceItem=obs_scene_add(sc,voice);obs_sceneitem_select(voiceItem,false);obs_sceneitem_select(item,true);
 obs_source_filter_add(parent,filter);
 if(neighbor){obs_source_set_enabled(neighbor,false);obs_source_filter_add(parent,neighbor);obs_source_filter_set_index(parent,filter,0);}
 obs_source_set_audio_active(parent,true);obs_source_set_audio_active(voice,true);
 d->show();d->setFloating(true);d->resize(1300,800);wait(950);
 auto*t=d->findChild<QPushButton*>("aftermarket-inspect-filter-graph-toggle");if(t&&!t->isChecked())t->click();wait(350);
 auto*v=d->findChild<QGraphicsView*>("aftermarket-filter-graph");
 auto uid=[](obs_source_t*f){return QString::fromUtf8(obs_source_get_uuid(f));};
 auto port=[&](const QString&tag){if(v)for(auto*item:v->scene()->items())if(item->data(0).toString()==tag)return item;return static_cast<QGraphicsItem*>(nullptr);};
 auto neighborControl=[&]()->QWidget*{
  if(v&&neighbor)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
   if(auto*w=p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(neighbor)+"-select"))return w;
  return nullptr;
 };
 QPointer<QWidget> neighborIdentity=neighborControl();
 auto affectedControl=[&]()->QWidget*{
  if(v&&filter)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
   if(auto*w=p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(filter)+"-select"))return w;
  return nullptr;
 };
 QPointer<QWidget> affectedIdentity=affectedControl();

 const auto input="am-aux-in:"+uid(filter)+":0",output="am-aux-out:"+uid(voice)+":audio";
 check("side_dynamic",port(input)&&port(input)->data(1).toUInt()==OBS_SOURCE_AUDIO&&!port("am-aux-in:"+uid(filter)+":1"));
 check("side_source",port(output)&&!port("am-aux-out:"+uid(parent)+":audio"));
 auto wire=[&](const QString&from,const QString&to,std::function<void()> concurrent={}){
  auto*g=port(from),*h=port(to);if(!g||!h)return false;
  const auto a=g->sceneBoundingRect().center(),b=h->sceneBoundingRect().center();
  const auto delta=b-a;
  const qreal scale=std::min({1.,(v->viewport()->width()-40.)/std::max(1.,std::abs(delta.x())),(v->viewport()->height()-40.)/std::max(1.,std::abs(delta.y()))});
  v->resetTransform();v->scale(scale,scale);
  v->centerOn((a+b)/2);
  auto start=v->mapFromScene(g->sceneBoundingRect().center()),end=v->mapFromScene(h->sceneBoundingRect().center());
  if(!v->viewport()->rect().contains(start)||!v->viewport()->rect().contains(end))return false;
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);QApplication::sendEvent(v->viewport(),&e);};
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  if(concurrent)concurrent();send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);return true;
 };
 auto bound=[&]{auto*s=obs_source_get_settings(filter);bool ok=obs_data_get_int(s,"route1_source")==11&&obs_data_get_int(s,"route1_target")==5&&obs_data_get_double(s,"route1_amount")==-1&&QString::fromUtf8(obs_data_get_string(s,"route1_audio_source"))==uid(voice);obs_data_release(s);return ok;};
 struct Stats{std::atomic<unsigned> n{0};std::atomic<double> sum{0};};
 auto capture=[](void*p,obs_source_t*,const audio_data*a,bool){if(!a||!a->data[0])return;auto&s=*static_cast<Stats*>(p);double sum=0;auto*f=reinterpret_cast<const float*>(a->data[0]);for(unsigned i=0;i<a->frames;++i)sum+=f[i]*f[i];double old=s.sum.load();while(!s.sum.compare_exchange_weak(old,old+sum)){}s.n+=a->frames;};
 auto measure=[&](float peak){
  obs_audio_info ai{};if(!obs_get_audio_info(&ai))return -1.0;
  Stats stats;std::vector<float> p(ai.samples_per_sec/100),q(p.size());
  for(size_t i=0;i<p.size();++i){p[i]=.4f*std::sin(float(i)*6.2831853f*1000/ai.samples_per_sec);q[i]=peak*std::sin(float(i)*6.2831853f*1000/ai.samples_per_sec);}
  for(int k=0;k<100;++k){
   obs_source_audio a{};a.frames=p.size();a.speakers=ai.speakers;a.format=AUDIO_FORMAT_FLOAT_PLANAR;a.samples_per_sec=ai.samples_per_sec;a.timestamp=os_gettime_ns();
   for(unsigned c=0;c<get_audio_channels(ai.speakers);++c)a.data[c]=reinterpret_cast<uint8_t*>(q.data());
   obs_source_output_audio(voice,&a);
   if(k==60)obs_source_add_audio_capture_callback(parent,capture,&stats);
   for(unsigned c=0;c<get_audio_channels(ai.speakers);++c)a.data[c]=reinterpret_cast<uint8_t*>(p.data());
   obs_source_output_audio(parent,&a);wait(10);
  }
  obs_source_remove_audio_capture_callback(parent,capture,&stats);
  return stats.n?std::sqrt(stats.sum.load()/stats.n.load()):-1.0;
 };
 double dry=measure(.5f);bool lit=false;
 bool wired=wire(output,input,[&]{auto*a=port(input),*b=port("am-in:"+uid(filter));lit=a&&b&&a->opacity()>.9&&b->opacity()<.6;});wait(500);
 check("side_highlights",wired&&lit);check("side_binding",wired&&bound()&&obs_source_filter_get_index(parent,filter)==0);
 double wet=measure(.5f);blog(LOG_INFO,"SIDE_RMS dry=%f wet=%f",dry,wet);
 check("side_audio",dry>.25&&dry<.31&&wet>dry*.40&&wet<dry*.60);
 check("side_undo",wired&&history(m,true)&&!bound());wait(500);
 double restored=measure(.5f);check("side_audio_undo",restored>dry*.95&&restored<dry*1.05);
 check("side_redo",wired&&history(m,false)&&bound());wait(950);
 QPushButton*clear=nullptr;if(v)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))if(auto*b=p->widget()->findChild<QPushButton*>("aftermarket-graph-"+uid(filter)+"-aux-clear-0")){clear=b;break;}
 if(clear)clear->click();wait(700);
 auto*current=obs_source_get_settings(filter);check("side_disconnect",clear&&!bound()&&obs_data_get_int(current,"route1_source")==11&&obs_data_get_int(current,"route1_target")==5&&obs_data_get_double(current,"route1_amount")==-1);obs_data_release(current);
 bool stale=wire(output,input,[&]{auto*s=obs_source_get_settings(filter);obs_data_set_int(s,"route1_source",0);obs_source_update(filter,s);obs_data_release(s);});wait(2200);
 check("side_stale_route",stale&&!bound()&&!port(input)&&!port(output));
 check("side_neighbor_identity",neighborIdentity&&neighborIdentity==neighborControl());
 check("side_affected_identity",affectedIdentity&&affectedIdentity==affectedControl());
 finish();
}
// Actual HyperDSP and Framerot modules, with a graph-authored control route.
static void modulationProbe(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*d=m?m->findChild<QDockWidget*>("aftermarket-source-inspector-dock"):nullptr;
 auto*scene=obs_frontend_get_current_scene();auto*sc=scene?obs_scene_from_source(scene):nullptr;
 obs_source_info info{};info.id="am_modulation_audio";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;
 info.get_name=fixtureName;info.create=fixtureCreate;info.destroy=fixtureDestroy;obs_register_source(&info);
 auto*audio=obs_source_create(info.id,"Modulation audio",nullptr,nullptr);
 auto*video=obs_source_create("color_source_v3","Modulation video",nullptr,nullptr);
 auto*hs=obs_data_create();obs_data_set_int(hs,"mode",2);
 auto*provider=obs_source_create_private("hyperdsp_transient_filter","Control producer",hs);obs_data_release(hs);
 auto*fs=obs_data_create();obs_data_set_int(fs,"mode",9);obs_data_set_bool(fs,"layer_compressed",true);
 obs_data_set_int(fs,"frequency_low",10);obs_data_set_int(fs,"frequency_mid",20);obs_data_set_int(fs,"frequency_high",30);
 obs_data_set_int(fs,"audio_depth",100);obs_data_set_string(fs,"audio_source","");
 auto*target=obs_source_create_private("framerot_filter","Control destination",fs);obs_data_release(fs);
 auto finish=[&]{if(target)obs_source_release(target);if(provider)obs_source_release(provider);if(video)obs_source_release(video);if(audio)obs_source_release(audio);if(scene)obs_source_release(scene);if(m)m->close();};
 if(!d||!sc||!audio||!video||!provider||!target){check("mod_setup",false);finish();return;}
 obs_source_filter_add(audio,provider);obs_source_filter_add(video,target);
 auto*ai=obs_scene_add(sc,audio);auto*vi=obs_scene_add(sc,video);obs_sceneitem_select(ai,false);obs_sceneitem_select(vi,true);
 obs_source_set_audio_active(audio,true);
 d->show();d->setFloating(true);d->resize(1300,800);wait(1100);
 auto*t=d->findChild<QPushButton*>("aftermarket-inspect-filter-graph-toggle");if(t&&!t->isChecked())t->click();wait(350);
 auto*v=d->findChild<QGraphicsView*>("aftermarket-filter-graph");
 auto uid=[](obs_source_t*f){return QString::fromUtf8(obs_source_get_uuid(f));};
 auto port=[&](const QString&tag){if(v)for(auto*i:v->scene()->items())if(i->data(0).toString()==tag)return i;return static_cast<QGraphicsItem*>(nullptr);};
 const auto out="am-aux-out:"+uid(audio)+"/"+uid(provider)+":control",in="am-aux-in:"+uid(target)+":0";
 check("mod_discovery",port(out)&&port(in)&&port(out)->data(1).toUInt()==port(in)->data(1).toUInt()&&port(in)->data(1).toUInt()!=OBS_SOURCE_AUDIO&&port(in)->data(1).toUInt()!=OBS_SOURCE_VIDEO);
 auto bound=[&]{auto*s=obs_source_get_settings(target);bool ok=QString::fromUtf8(obs_data_get_string(s,"audio_source"))==uid(audio)&&QString::fromUtf8(obs_data_get_string(s,"audio_filter"))=="hdsp-filter:v1:"+uid(provider)&&obs_data_get_int(s,"audio_depth")==100;obs_data_release(s);return ok;};
 auto wire=[&](const QString&from,const QString&to,std::function<void()> concurrent={}){
  auto*g=port(from),*h=port(to);if(!g||!h)return false;
  const auto a=g->sceneBoundingRect().center(),b=h->sceneBoundingRect().center(),delta=b-a;
  const qreal scale=std::min({1.,(v->viewport()->width()-40.)/std::max(1.,std::abs(delta.x())),(v->viewport()->height()-40.)/std::max(1.,std::abs(delta.y()))});
  v->resetTransform();v->scale(scale,scale);v->centerOn((a+b)/2);
  auto start=v->mapFromScene(a),end=v->mapFromScene(b);
  if(!v->viewport()->rect().contains(start)||!v->viewport()->rect().contains(end))return false;
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);QApplication::sendEvent(v->viewport(),&e);};
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  if(concurrent)concurrent();send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);return true;
 };
 bool lit=false;bool wired=wire(out,in,[&]{auto*a=port(in),*b=port("am-in:"+uid(target));lit=a&&b&&a->opacity()>.9&&b->opacity()<.6;});wait(600);
 check("mod_typed_wire",wired&&lit&&bound()&&obs_source_filter_get_index(video,target)==0);
 check("mod_undo",bound()&&history(m,true)&&!bound());wait(650);
 check("mod_redo",history(m,false)&&bound());wait(650);
 // Real signal path: pulse the actual DSP, then observe actual Framerot effective values.
 bool changed=false;obs_audio_info aiInfo{};
 if(obs_get_audio_info(&aiInfo)){
  std::vector<float> samples(aiInfo.samples_per_sec/100);
  for(int k=0;k<110;++k){
   for(size_t j=0;j<samples.size();++j)samples[j]=(k%14<7?.7f:0.f)*std::sin(float(j)*6.2831853f*80/aiInfo.samples_per_sec);
   obs_source_audio a{};a.frames=samples.size();a.speakers=aiInfo.speakers;a.format=AUDIO_FORMAT_FLOAT_PLANAR;a.samples_per_sec=aiInfo.samples_per_sec;a.timestamp=os_gettime_ns();
   for(unsigned c=0;c<get_audio_channels(aiInfo.speakers);++c)a.data[c]=reinterpret_cast<uint8_t*>(samples.data());
   obs_source_output_audio(audio,&a);wait(12);
   calldata_t data{};auto ready=proc_handler_call(obs_source_get_proc_handler(target),"framerot_audio_status_v1",&data);
   changed|=ready&&calldata_bool(&data,"available")&&(calldata_int(&data,"low")!=10||calldata_int(&data,"mid")!=20||calldata_int(&data,"high")!=30);calldata_free(&data);
  }
 }
 check("mod_effective_signal",changed);
 obs_source_set_name(provider,"Renamed producer");wait(1900);
 check("mod_rename_identity",bound()&&port(out));
 if(v)v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/modulation.png");
 QPushButton*clear=nullptr;if(v)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))if(auto*b=p->widget()->findChild<QPushButton*>("aftermarket-graph-"+uid(target)+"-aux-clear-0")){clear=b;break;}
 if(clear)clear->click();wait(600);
 auto*s=obs_source_get_settings(target);check("mod_disconnect",clear&&!bound()&&obs_data_get_int(s,"frequency_low")==10&&obs_data_get_int(s,"frequency_mid")==20&&obs_data_get_int(s,"frequency_high")==30&&obs_data_get_int(s,"audio_depth")==100);obs_data_release(s);
 bool stale=wire(out,in,[&]{obs_source_set_enabled(provider,false);});wait(2000);
 check("mod_stale_provider",stale&&!bound()&&!port(out));
 finish();
}
static void builderSidechainProbe(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*d=m?m->findChild<QDockWidget*>("aftermarket-source-inspector-dock"):nullptr;
 auto*scene=obs_frontend_get_current_scene();auto*sc=scene?obs_scene_from_source(scene):nullptr;
 obs_source_info info{};info.id="am_sidechain_audio";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;
 info.get_name=fixtureName;info.create=fixtureCreate;info.destroy=fixtureDestroy;obs_register_source(&info);
 auto*parent=obs_source_create(info.id,"Sidechain receiver",nullptr,nullptr);
 auto*voice=obs_source_create(info.id,"Sidechain voice",nullptr,nullptr);
 auto*quiet=obs_source_create(info.id,"Quiet controller",nullptr,nullptr);
 const QString base=QString::fromUtf8(R"JSON({"schema":1,"nodes":[{"effect":"gain","inputs":[{"source":-1,"weight":1}]}],"output":0,"controls":[{"id":"level","name":"Output level","default":1,"bindings":[{"node":0,"parameter":"gain_db","low":-12,"high":0}]}],"routes":[{"control":"level","source":11,"amount":-1,"channel":"%1"}]})JSON").arg(QString::fromUtf8(obs_source_get_uuid(quiet)));
 auto*settings=obs_data_create();obs_data_set_string(settings,"graph_json",base.toUtf8().constData());
 auto*filter=obs_source_create_private("hyperdsp_graph_filter","Sidechain graph",settings);obs_data_release(settings);
 auto *neighbor=obs_source_create_private("gain_filter","Unchanged graph neighbor",nullptr);
 auto finish=[&]{if(neighbor)obs_source_release(neighbor);if(quiet)obs_source_release(quiet);if(filter)obs_source_release(filter);if(parent)obs_source_release(parent);if(voice)obs_source_release(voice);if(scene)obs_source_release(scene);if(m)m->close();};
 if(!d||!sc||!parent||!voice||!filter){check("builder_side_setup",false);finish();return;}
 auto*item=obs_scene_add(sc,parent);auto*voiceItem=obs_scene_add(sc,voice);obs_sceneitem_select(voiceItem,false);obs_sceneitem_select(item,true);
 obs_source_filter_add(parent,filter);
 if(neighbor){obs_source_set_enabled(neighbor,false);obs_source_filter_add(parent,neighbor);obs_source_filter_set_index(parent,filter,0);}
 obs_source_set_audio_active(parent,true);obs_source_set_audio_active(voice,true);
 d->show();d->setFloating(true);d->resize(1300,800);wait(950);
 auto*t=d->findChild<QPushButton*>("aftermarket-inspect-filter-graph-toggle");if(t&&!t->isChecked())t->click();wait(350);
 auto*v=d->findChild<QGraphicsView*>("aftermarket-filter-graph");
 auto uid=[](obs_source_t*f){return QString::fromUtf8(obs_source_get_uuid(f));};
 auto port=[&](const QString&tag){if(v)for(auto*item:v->scene()->items())if(item->data(0).toString()==tag)return item;return static_cast<QGraphicsItem*>(nullptr);};
 auto neighborControl=[&]()->QWidget*{
  if(v&&neighbor)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
   if(auto*w=p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(neighbor)+"-select"))return w;
  return nullptr;
 };
 QPointer<QWidget> neighborIdentity=neighborControl();
 auto affectedControl=[&]()->QWidget*{
  if(v&&filter)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
   if(auto*w=p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(filter)+"-select"))return w;
  return nullptr;
 };
 QPointer<QWidget> affectedIdentity=affectedControl();

 const auto input="am-aux-in:"+uid(filter)+":0",output="am-aux-out:"+uid(voice)+":audio";
 check("builder_side_dynamic",port(input)&&port(input)->data(1).toUInt()==OBS_SOURCE_AUDIO&&!port("am-aux-in:"+uid(filter)+":1"));
 check("builder_side_source",port(output)&&!port("am-aux-out:"+uid(parent)+":audio"));
 auto wire=[&](const QString&from,const QString&to,std::function<void()> concurrent={}){
  auto*g=port(from),*h=port(to);if(!g||!h)return false;
  const auto a=g->sceneBoundingRect().center(),b=h->sceneBoundingRect().center();
  const auto delta=b-a;
  const qreal scale=std::min({1.,(v->viewport()->width()-40.)/std::max(1.,std::abs(delta.x())),(v->viewport()->height()-40.)/std::max(1.,std::abs(delta.y()))});
  v->resetTransform();v->scale(scale,scale);
  v->centerOn((a+b)/2);
  auto start=v->mapFromScene(g->sceneBoundingRect().center()),end=v->mapFromScene(h->sceneBoundingRect().center());
  if(!v->viewport()->rect().contains(start)||!v->viewport()->rect().contains(end))return false;
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);QApplication::sendEvent(v->viewport(),&e);};
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  if(concurrent)concurrent();send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);return true;
 };
 auto raw=[&]{auto*s=obs_source_get_settings(filter);QString v=QString::fromUtf8(obs_data_get_string(s,"graph_json"));obs_data_release(s);return v;};
 auto doc=[&]{return QJsonDocument::fromJson(raw().toUtf8()).object();};
 auto route=[&]{return doc().value("routes").toArray().at(0).toObject();};
 auto bound=[&]{auto r=route();return r.value("channel").toString()==uid(voice)&&r.value("control").toString()=="level"&&r.value("amount").toDouble()==-1;};
 struct Stats{std::atomic<unsigned> n{0};std::atomic<double> sum{0};};
 auto capture=[](void*p,obs_source_t*,const audio_data*a,bool){if(!a||!a->data[0])return;auto&s=*static_cast<Stats*>(p);double sum=0;auto*f=reinterpret_cast<const float*>(a->data[0]);for(unsigned i=0;i<a->frames;++i)sum+=f[i]*f[i];double old=s.sum.load();while(!s.sum.compare_exchange_weak(old,old+sum)){}s.n+=a->frames;};
 auto measure=[&](float peak){
  obs_audio_info ai{};if(!obs_get_audio_info(&ai))return -1.0;
  Stats stats;std::vector<float> p(ai.samples_per_sec/100),q(p.size());
  for(size_t i=0;i<p.size();++i){p[i]=.4f*std::sin(float(i)*6.2831853f*1000/ai.samples_per_sec);q[i]=peak*std::sin(float(i)*6.2831853f*1000/ai.samples_per_sec);}
  for(int k=0;k<100;++k){
   obs_source_audio a{};a.frames=p.size();a.speakers=ai.speakers;a.format=AUDIO_FORMAT_FLOAT_PLANAR;a.samples_per_sec=ai.samples_per_sec;a.timestamp=os_gettime_ns();
   for(unsigned c=0;c<get_audio_channels(ai.speakers);++c)a.data[c]=reinterpret_cast<uint8_t*>(q.data());
   obs_source_output_audio(voice,&a);
   if(k==60)obs_source_add_audio_capture_callback(parent,capture,&stats);
   for(unsigned c=0;c<get_audio_channels(ai.speakers);++c)a.data[c]=reinterpret_cast<uint8_t*>(p.data());
   obs_source_output_audio(parent,&a);wait(10);
  }
  obs_source_remove_audio_capture_callback(parent,capture,&stats);
  return stats.n?std::sqrt(stats.sum.load()/stats.n.load()):-1.0;
 };
 double dry=measure(.5f);bool lit=false;
 bool wired=wire(output,input,[&]{auto*a=port(input),*b=port("am-in:"+uid(filter));lit=a&&b&&a->opacity()>.9&&b->opacity()<.6;});wait(500);
 check("builder_side_highlights",wired&&lit);check("builder_side_binding",wired&&bound()&&obs_source_filter_get_index(parent,filter)==0);
 double wet=measure(.5f);blog(LOG_INFO,"SIDE_RMS dry=%f wet=%f",dry,wet);
 check("builder_side_audio",dry>.25&&dry<.31&&wet>dry*.40&&wet<dry*.60);
 check("builder_side_undo",wired&&history(m,true)&&raw()==base);wait(500);
 double restored=measure(.5f);check("builder_side_audio_undo",restored>dry*.95&&restored<dry*1.05);
 check("builder_side_redo",wired&&history(m,false)&&bound());wait(950);
 QPushButton*clear=nullptr;if(v)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))if(auto*b=p->widget()->findChild<QPushButton*>("aftermarket-graph-"+uid(filter)+"-aux-clear-0")){clear=b;break;}
 if(clear)clear->click();wait(700);
 check("builder_side_disconnect",clear&&!bound()&&doc().value("routes").toArray().isEmpty()&&doc().value("nodes").toArray().size()==1&&doc().value("controls").toArray().size()==1);
 check("builder_side_disconnect_undo",clear&&history(m,true)&&bound());wait(950);
 bool stale=wire("am-aux-out:"+uid(quiet)+":audio",input,[&]{auto*s=obs_source_get_settings(filter);obs_data_set_string(s,"graph_json","invalid draft");obs_source_update(filter,s);obs_data_release(s);});wait(2200);
 check("builder_side_stale_route",stale&&raw()=="invalid draft"&&!port(input)&&!port(output));
 check("builder_side_neighbor_identity",neighborIdentity&&neighborIdentity==neighborControl());
 check("builder_side_affected_identity",affectedIdentity&&affectedIdentity==affectedControl());
 finish();
}
static obs_properties_t* graphLargeProps(void*){
 auto*p=obs_properties_create();
 for(int i=0;i<40;++i){
  const auto key=QString("setting_%1").arg(i).toLatin1();
  const auto label=QString("Setting %1").arg(i+1,2,10,QChar('0')).toLatin1();
  obs_properties_add_int(p,key.constData(),label.constData(),0,100,1);
 }
 return p;
}
static int graphActionCalls=0;
static obs_properties_t* graphActionProps(void*){
 auto*p=obs_properties_create();
 obs_properties_add_button2(p,"run_action","Run fixture action",[](obs_properties_t*,obs_property_t*,void*){++graphActionCalls;return true;},nullptr);
 auto*disabled=obs_properties_add_button2(p,"disabled_action","Disabled action",[](obs_properties_t*,obs_property_t*,void*){++graphActionCalls;return false;},nullptr);
 obs_property_set_enabled(disabled,false);
 auto*url=obs_properties_add_button2(p,"url_action","Website",nullptr,nullptr);
 obs_property_button_set_type(url,OBS_BUTTON_URL);
 char address[]="https://example.com";obs_property_button_set_url(url,address);
 return p;
}
static void nativeWindowProbe(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*scene=obs_frontend_get_current_scene();auto*sc=scene?obs_scene_from_source(scene):nullptr;
 auto*source=obs_source_create("color_source_v3","Native graph fixture",nullptr,nullptr);
 auto*other=obs_source_create("color_source_v3","Other graph fixture",nullptr,nullptr);
 auto*first=obs_source_create_private("color_filter_v2","Native warm",nullptr);
 auto*last=obs_source_create_private("color_filter_v2","Native cool",nullptr);
 auto finish=[&]{for(auto*w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicFilters"))w->close();if(first)obs_source_release(first);if(last)obs_source_release(last);if(source)obs_source_release(source);if(other)obs_source_release(other);if(scene)obs_source_release(scene);if(m)m->close();};
 if(!sc||!source||!other||!first||!last){check("window_setup",false);finish();return;}
 auto*item=obs_scene_add(sc,other);obs_sceneitem_select(item,true);obs_scene_add(sc,source);
 obs_source_filter_add(source,first);obs_source_filter_add(source,last);
 obs_frontend_open_source_filters(source);wait(850);
 QDialog*dlg=nullptr;for(auto*w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicFilters")&&w->isVisible())dlg=qobject_cast<QDialog*>(w);
 if(!dlg){check("window_setup",false);finish();return;}
 dlg->resize(1100,740);
 auto*t=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-toggle");
 auto*list=dlg->findChild<QListWidget*>("effectFilters");
 auto*split=dlg->findChild<QWidget*>("rightLayout");
 check("window_toggle",t&&t->isVisible()&&list&&list->isVisible()&&split&&split->isVisible());
 if(!t){finish();return;}
 QPointer<QWidget> nativePreview=dlg->findChild<QWidget*>("preview");
 QPointer<QWidget> nativePreviewParent=nativePreview?nativePreview->parentWidget():nullptr;
 const auto nativePreviewMinimum=nativePreview?nativePreview->minimumSize():QSize{};
 t->click();wait(450);
 auto*v=dlg->findChild<QGraphicsView*>("aftermarket-filter-graph");
 check("window_graph",v&&v->isVisible()&&!list->isVisible()&&!split->isVisible()&&v->width()>500);
 auto uid=[](obs_source_t*f){return QString::fromUtf8(obs_source_get_uuid(f));};
 auto control=[&](obs_source_t*f,const QString&key)->QWidget*{
  if(v)for(auto*i:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(i)){
   if(auto*w=p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(f)+"-"+key))return w;
  }return nullptr;
 };
 check("window_owner",control(first,"select")&&control(last,"select"));
 // The Output monitor must display the selected source after its filters,
 // not the scene or OBS program texture. Use deliberately distinct colors.
 auto outputControl=[&](const QString&name)->QWidget*{
  if(v)for(auto*i:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(i))
   if(auto*w=p->widget()->findChild<QWidget*>(name))return w;
  return nullptr;
 };
 auto *sourceSettings=obs_source_get_settings(source);
 obs_data_set_int(sourceSettings,"color",0xff0000ff);obs_source_update(source,sourceSettings);obs_data_release(sourceSettings);
 auto *previewToggle=qobject_cast<QToolButton*>(outputControl("aftermarket-graph-output-preview-toggle"));
 check("window_output_preview_toggle",previewToggle&&previewToggle->isChecked()&&outputControl("aftermarket-graph-output-preview"));
 wait(900);
 auto previewPixel=[&]{
  if(!nativePreview||!nativePreview->isVisible()||!nativePreview->screen())return QColor();
  const auto pix=nativePreview->screen()->grabWindow(0);
  const auto im=pix.toImage();
  const auto pt=nativePreview->mapToGlobal(nativePreview->rect().center())-nativePreview->screen()->geometry().topLeft();
  return im.rect().contains(pt)?im.pixelColor(pt):QColor{};
 };
 // Keep the output endpoint on screen.
 auto revealOutput=[&]{if(auto*w=outputControl("aftermarket-graph-output-preview"))
  for(auto*i:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(i);p&&p->widget()->isAncestorOf(w)){v->centerOn(p->sceneBoundingRect().center());break;}};
 revealOutput();wait(850);
 check("window_output_preview_native_identity",nativePreview&&nativePreview->isVisible()&&nativePreview->parentWidget()==v->viewport()&&dlg->findChild<QWidget*>("preview")==nativePreview);
 const auto nativeSize=nativePreview?nativePreview->size():QSize{};
 auto zoomPoint=v->viewport()->rect().center();
 QWheelEvent zoomOut(QPointF(zoomPoint),QPointF(v->viewport()->mapToGlobal(zoomPoint)),QPoint(),QPoint(0,-240),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
 QApplication::sendEvent(v->viewport(),&zoomOut);
 check("window_preview_zoom_pause",nativePreview&&!nativePreview->isVisible());
 wait(200);revealOutput();wait(250);
 check("window_output_preview_zoom",nativePreview&&nativePreview->isVisible()&&nativePreview->width()<nativeSize.width()&&nativePreview->parentWidget()==v->viewport());

 // Middle drag a small distance while the preview remains in bounds.
 auto dragPoint=v->viewport()->rect().center();
 auto mouse=[&](QEvent::Type type,QPoint at,Qt::MouseButton button,Qt::MouseButtons buttons){
  QMouseEvent event(type,QPointF(at),QPointF(v->viewport()->mapToGlobal(at)),button,buttons,Qt::NoModifier);
  QApplication::sendEvent(v->viewport(),&event);
 };
 mouse(QEvent::MouseButtonPress,dragPoint,Qt::MiddleButton,Qt::MiddleButton);
 mouse(QEvent::MouseMove,dragPoint+QPoint(16,12),Qt::NoButton,Qt::MiddleButton);wait(200);
 check("window_preview_drag_pause",nativePreview&&!nativePreview->isVisible());
 mouse(QEvent::MouseButtonRelease,dragPoint+QPoint(16,12),Qt::MiddleButton,Qt::NoButton);
 revealOutput();wait(400);
 check("window_preview_drag_resume",nativePreview&&nativePreview->isVisible());
 auto red=previewPixel();
 auto *filterSettings=obs_source_get_settings(first);
 obs_data_set_double(filterSettings,"hue_shift",120.);obs_source_update(first,filterSettings);obs_data_release(filterSettings);
 wait(850);auto shifted=previewPixel();
 check("window_output_preview_filtered",red.isValid()&&red.red()>180&&red.green()<70&&red.blue()<70&&shifted.isValid()&&shifted.red()<100&&(shifted.green()>150||shifted.blue()>150));
 obs_source_set_enabled(first,false);wait(850);
 auto bypassed=previewPixel();
 check("window_output_preview_bypass",bypassed.isValid()&&bypassed.red()>180&&bypassed.green()<70&&bypassed.blue()<70);
 obs_source_set_enabled(first,true);
 filterSettings=obs_source_get_settings(first);obs_data_set_double(filterSettings,"hue_shift",0.);obs_source_update(first,filterSettings);obs_data_release(filterSettings);
 wait(350);
 t->click();wait(350);
 check("window_output_preview_active_list",nativePreview&&nativePreview->parentWidget()==nativePreviewParent&&nativePreview->isVisible()&&nativePreview->minimumSize()==nativePreviewMinimum);
 t->click();wait(350);revealOutput();wait(350);
 check("window_output_preview_active_reopen",nativePreview&&nativePreview->parentWidget()==v->viewport()&&nativePreview->isVisible());
 previewToggle=qobject_cast<QToolButton*>(outputControl("aftermarket-graph-output-preview-toggle"));if(previewToggle)previewToggle->click();wait(300);
 check("window_output_preview_off",previewToggle&&!outputControl("aftermarket-graph-output-preview")&&nativePreview&&nativePreview->parentWidget()==nativePreviewParent&&!nativePreview->isVisible());
 t->click();wait(350);
 check("window_output_preview_list_restore",nativePreview&&nativePreview->parentWidget()==nativePreviewParent&&nativePreview->isVisible()&&nativePreview->minimumSize()==nativePreviewMinimum&&nativePreviewParent->layout()->indexOf(nativePreview)>=0);
 t->click();wait(350);

 auto*initialFree=graphAction(dlg,"aftermarket-native-filter-graph-free");
 check("window_free_default",initialFree&&initialFree->isChecked());
 // Native reorder assertions below deliberately exercise the automatic mode.
 if(initialFree&&initialFree->isChecked())initialFree->trigger();wait(180);

 auto node=[&](obs_source_t*f)->QWidget*{
  if(v)for(auto*i:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(i))
   if(p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(f)+"-select"))return p->widget();
  return nullptr;
 };
 auto*firstCard=node(first);
 auto*header=firstCard?firstCard->findChild<QWidget*>("aftermarket-graph-node-header"):nullptr;
 check("window_style_header",header&&header->height()>=24&&header->width()>=firstCard->width()-4);
 auto*title=qobject_cast<QPushButton*>(control(first,"select"));
 check("window_style_title",title&&title->styleSheet().contains("text-align: left")&&title->styleSheet().contains("background: transparent"));
 auto pixel=[&](QWidget*c,int y){return c?c->grab().toImage().pixelColor(7,y):QColor();};
 auto top=pixel(firstCard,12),lower=pixel(firstCard,firstCard?firstCard->height()-16:0);
 check("window_style_surfaces",top.isValid()&&lower.isValid()&&top!=lower);
 auto*lastTitle=qobject_cast<QPushButton*>(control(last,"select"));if(lastTitle)lastTitle->click();wait(120);
 check("window_style_selection",node(last)&&node(last)->property("amGraphSelected").toBool()&&node(first)&&!node(first)->property("amGraphSelected").toBool());
 if(title)title->click();wait(100);

 auto*spin=qobject_cast<QDoubleSpinBox*>(control(first,"property-gamma"));
 if(spin){spin->setValue(.35);QMetaObject::invokeMethod(spin,"editingFinished");}wait(350);
 check("window_edit",spin&&std::abs(gamma(first)-.35)<.01);
 auto*changedSettings=obs_source_get_settings(first);obs_data_set_double(changedSettings,"gamma",.62);obs_source_update(first,changedSettings);obs_data_release(changedSettings);
 bool staleWindowUndo=history(m,true);wait(850);
 auto*historyFeedback=dlg->findChild<QLabel*>("aftermarket-native-filter-graph-feedback");
 check("window_history_rejected",staleWindowUndo&&std::abs(gamma(first)-.62)<.01&&historyFeedback&&historyFeedback->text().contains("Undo skipped")&&historyFeedback->text().contains("settings changed"));
 changedSettings=obs_source_get_settings(first);obs_data_set_double(changedSettings,"gamma",.35);obs_source_update(first,changedSettings);obs_data_release(changedSettings);wait(450);

 auto*on=qobject_cast<QCheckBox*>(control(last,"enabled"));if(on)on->click();wait(350);
 check("window_bypass",on&&!obs_source_enabled(last));
 check("window_style_bypass",node(last)&&node(last)->property("amGraphBypassed").toBool());
 auto opacity=[&](obs_source_t*f){auto*w=node(f);auto*p=w?w->graphicsProxyWidget():nullptr;return p?p->opacity():-1.;};
 auto*disabledTitle=qobject_cast<QPushButton*>(control(last,"select"));if(disabledTitle)disabledTitle->click();wait(100);
 check("window_dim_bypassed",opacity(last)>.35&&opacity(last)<.75&&opacity(first)==1.&&node(last)->property("amGraphSelected").toBool());
 auto*reenable=qobject_cast<QCheckBox*>(control(last,"enabled"));if(reenable&&reenable->isEnabled())reenable->click();wait(350);
 check("window_dim_reenabled",reenable&&obs_source_enabled(last)&&opacity(last)==1.);
 obs_source_set_enabled(last,false);wait(450);
 check("window_dim_external",!obs_source_enabled(last)&&opacity(last)>.35&&opacity(last)<.75&&opacity(first)==1.);

 auto*select=qobject_cast<QPushButton*>(control(first,"select"));if(select)select->click();wait(200);
 QPushButton*native=nullptr;if(v)for(auto*i:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(i)){
  if(p->widget()->findChild<QWidget*>("aftermarket-graph-"+uid(first)+"-select"))for(auto*b:p->widget()->findChildren<QPushButton*>())if(b->text()=="Native Filters…")native=b;
 }
 if(native)native->click();wait(450);
 check("window_native_return",native&&!t->isChecked()&&list->isVisible()&&split->isVisible()&&list->currentItem()&&list->currentItem()->data(Qt::UserRole).value<OBSSource>()==first);
 t->click();wait(300);check("window_reopen",v&&v->isVisible()&&control(first,"property-gamma")&&std::abs(qobject_cast<QDoubleSpinBox*>(control(first,"property-gamma"))->value()-.35)<.01);
 // Test the actual wire gesture, not a direct reorder helper.
 auto*dir=graphAction(dlg,"aftermarket-native-filter-graph-direction");
 if(dir&&!dir->isChecked())dir->trigger();wait(250);
 auto port=[&](const QString&tag){if(v)for(auto*i:v->scene()->items())if(i->data(0).toString()==tag)return i;return static_cast<QGraphicsItem*>(nullptr);};
 auto*g=port("am-out:"+uid(last)),*h=port("am-in:"+uid(first));
 int originalFirst=obs_source_filter_get_index(source,first),originalLast=obs_source_filter_get_index(source,last);
 bool wired=false;
 if(g&&h){
  v->centerOn((g->sceneBoundingRect().center()+h->sceneBoundingRect().center())/2);
  auto a=v->mapFromScene(g->sceneBoundingRect().center()),b=v->mapFromScene(h->sceneBoundingRect().center());
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);QApplication::sendEvent(v->viewport(),&e);};
  wired=v->viewport()->rect().contains(a)&&v->viewport()->rect().contains(b);
  blog(LOG_INFO,"WINDOW_WIRE before=%d,%d points=%d,%d -> %d,%d viewport=%d,%d scale=%f inview=%d",originalFirst,originalLast,a.x(),a.y(),b.x(),b.y(),v->viewport()->width(),v->viewport()->height(),v->transform().m11(),wired);
  if(wired){send(QEvent::MouseButtonPress,a,Qt::LeftButton,Qt::LeftButton);blog(LOG_INFO,"WINDOW_WIRE opacity=%f",h->opacity());send(QEvent::MouseMove,b,Qt::NoButton,Qt::LeftButton);send(QEvent::MouseButtonRelease,b,Qt::LeftButton,Qt::NoButton);}
 }
 wait(450);blog(LOG_INFO,"WINDOW_WIRE after=%d,%d",obs_source_filter_get_index(source,first),obs_source_filter_get_index(source,last));check("window_wire",wired&&obs_source_filter_get_index(source,last)==originalFirst&&obs_source_filter_get_index(source,first)==originalLast);
 check("window_wire_undo",wired&&history(m,true)&&obs_source_filter_get_index(source,first)==originalFirst&&obs_source_filter_get_index(source,last)==originalLast);wait(450);
 // Drag the visible title itself, not the dedicated handle.
 auto titlePoint=[&](obs_source_t*f){
  auto*w=control(f,"select");
  if(w)for(auto*i:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(i))
   if(p->widget()->isAncestorOf(w))return p->mapToScene(p->subWidgetRect(w).center());
  return QPointF(-1,-1);
 };
 auto aScene=titlePoint(last),bScene=titlePoint(first);
 v->centerOn((aScene+bScene)/2);
 auto a=v->mapFromScene(aScene),b=v->mapFromScene(bScene);
 auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,QPointF(pos),QPointF(v->viewport()->mapToGlobal(pos)),button,buttons,Qt::NoModifier);QApplication::sendEvent(v->viewport(),&e);};
 // Drop on the far side of the target node, in either visual ordering.
 b+=QPoint(b.x()<a.x()?-125:125,0);
 blog(LOG_INFO,"TITLE_DRAG points=%d,%d -> %d,%d viewport=%d,%d",a.x(),a.y(),b.x(),b.y(),v->viewport()->width(),v->viewport()->height());
 if(v->viewport()->rect().contains(a)&&v->viewport()->rect().contains(b)){
  send(QEvent::MouseButtonPress,a,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,b,Qt::NoButton,Qt::LeftButton);send(QEvent::MouseButtonRelease,b,Qt::LeftButton,Qt::NoButton);
 }
 wait(450);
 bool dragged=obs_source_filter_get_index(source,first)==originalLast;
 check("window_title_drag",dragged);
 check("window_title_drag_undo",dragged&&history(m,true)&&obs_source_filter_get_index(source,first)==originalFirst);wait(300);
 // Free title drag must change geometry without changing native order.
 auto*free=graphAction(dlg,"aftermarket-native-filter-graph-free");
 auto*reset=graphAction(dlg,"aftermarket-native-filter-graph-reset");
 if(free&&!free->isChecked())free->trigger();wait(180);
 auto startTitle=titlePoint(first);v->centerOn(startTitle+QPointF(0,50));
 auto start=v->mapFromScene(startTitle),end=start+QPoint(0,76);
 if(v->viewport()->rect().contains(start)&&v->viewport()->rect().contains(end)){
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);
  send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);
 }
 wait(400);
 check("window_free_title",free&&std::abs(titlePoint(first).y()-startTitle.y())>45&&obs_source_filter_get_index(source,first)==originalFirst);
 if(reset)reset->trigger();if(free&&free->isChecked())free->trigger();wait(250);
 // Plain wheel zoom must work even over an embedded control without editing it.
 auto*fit=graphAction(dlg,"aftermarket-native-filter-graph-fit");
 auto*all=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-all");
 auto*toolbarOut=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-zoom-out");
 auto*toolbarIn=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-zoom-in");
 auto*zoomReadout=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-zoom-level");
 if(fit)fit->trigger();wait(100);
 check("window_toolbar_state",dir&&dir->isChecked()&&dir->text()=="Horizontal flow"&&zoomReadout&&zoomReadout->text()=="100%"&&toolbarOut&&toolbarIn&&toolbarOut->height()==toolbarIn->height()&&!fit->text().isEmpty());
 auto *addButton=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-add");
 auto themedAsset=[](QPushButton *button,const QString &asset){
  if(!button||button->icon().isNull()||!button->property("class").toString().contains("icon-"+asset))return false;
  const auto expected=QIcon("theme:icons/colorway/mingcute/normal/"+asset+".svg");
  if(qgetenv("GRAPH_TEST_THEME")=="com.myrqyry.Colorway.FluffyDark")
   return !expected.isNull()&&button->icon().pixmap(24,24).toImage()==expected.pixmap(24,24).toImage();
  return true;
 };
 check("window_toolbar_native_assets",themedAsset(toolbarOut,"minus")&&themedAsset(toolbarIn,"plus")&&themedAsset(addButton,"plus"));
 QList<QPushButton*> toolbarButtons;
 for(auto key:{"zoom-out","zoom-level","zoom-in","all","add","toggle"})
  if(auto *b=dlg->findChild<QPushButton*>(QString("aftermarket-native-filter-graph-")+key))toolbarButtons.append(b);
 auto *viewButton=dlg->findChild<QToolButton*>("aftermarket-native-filter-graph-view");
 bool viewMenu=viewButton&&viewButton->menu();
 for(const auto *name:{"fit","focus","direction","free","tidy","reset","overview","map","reload","remove"})
  viewMenu&=graphAction(dlg,QString("aftermarket-native-filter-graph-")+name)&&
   !graphAction(dlg,QString("aftermarket-native-filter-graph-")+name)->text().isEmpty();
 check("window_secondary_view_menu",viewMenu);
 bool roundRow=toolbarButtons.size()==6;
 const int y=toolbarOut?toolbarOut->mapToGlobal(toolbarOut->rect().center()).y():-1;
 for(auto *b:toolbarButtons){
  blog(LOG_INFO,"ROUND_BUTTON %s %dx%d y=%d icon=%d text=%s",b->objectName().toUtf8().constData(),b->width(),b->height(),b->mapToGlobal(b->rect().center()).y(),!b->icon().isNull(),b->text().toUtf8().constData());
  roundRow&=b->width()==b->height()&&b->height()>=24&&qAbs(b->mapToGlobal(b->rect().center()).y()-y)<=1&&
   !b->toolTip().isEmpty()&&(b==zoomReadout||(!b->icon().isNull()&&b->text().isEmpty()));
 }
 check("window_toolbar_round_single_row",roundRow);
 bool compact=roundRow;
 for(auto*b:toolbarButtons)compact&=b->height()<=36&&(b==zoomReadout||b->iconSize().width()*3>=b->width()*2);
 check("window_toolbar_dense_icons",compact);
 auto*separator=dlg->findChild<QWidget*>("aftermarket-native-filter-graph-separator");
 auto*fitAllButton=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-all");
 const int separatorY=separator?separator->mapToGlobal(separator->rect().center()).y():-1;
 check("window_toolbar_grouped",separator&&separator->isVisible()&&toolbarOut&&toolbarIn&&fitAllButton&&
   separator->mapToGlobal(QPoint(0,0)).x()>toolbarIn->mapToGlobal(toolbarIn->rect().topRight()).x()&&
   separator->mapToGlobal(QPoint(0,0)).x()<fitAllButton->mapToGlobal(QPoint(0,0)).x()&&qAbs(separatorY-y)<=2);
 // Sample painted surfaces rather than merely testing stylesheet strings.
 auto *sampleCard=node(first);
 auto cardImage=sampleCard?sampleCard->grab().toImage():QImage{};
 auto distance=[](QColor a,QColor b){return qAbs(a.red()-b.red())+qAbs(a.green()-b.green())+qAbs(a.blue()-b.blue());};
 bool contrast=false;
 if(!cardImage.isNull()){
  const auto pal=v->palette();
  const auto base=pal.color(QPalette::Base),window=pal.color(QPalette::Window);
  QColor canvas(qRound(window.red()*.65+base.red()*.35),qRound(window.green()*.65+base.green()*.35),qRound(window.blue()*.65+base.blue()*.35));
  const auto body=cardImage.pixelColor(4,cardImage.height()/2);
  const auto header=cardImage.pixelColor(5,12);
  blog(LOG_INFO,"CARD_CONTRAST canvas=%s body=%s header=%s",qPrintable(canvas.name()),qPrintable(body.name()),qPrintable(header.name()));
  contrast=distance(body,canvas)>=45&&distance(header,body)>=24;
 }
 check("window_node_surface_contrast",contrast);



 v->centerOn(titlePoint(first)+QPointF(0,120));
 const auto toolbarCenter=v->mapToScene(v->viewport()->rect().center());
 if(toolbarIn)toolbarIn->click();wait(100);
 check("window_toolbar_zoom_center",v->transform().m11()>1.1&&zoomReadout&&zoomReadout->text()=="120%"&&QLineF(toolbarCenter,v->mapToScene(v->viewport()->rect().center())).length()<5);
 if(toolbarOut)toolbarOut->click();wait(100);
 if(all)all->click();wait(100);
 check("window_toolbar_fit_all",all&&zoomReadout&&zoomReadout->text()==QString::number(qRound(v->transform().m11()*100))+"%"&&v->viewport()->rect().adjusted(-2,-2,2,2).contains(v->mapFromScene(v->scene()->sceneRect()).boundingRect()));
 if(zoomReadout)zoomReadout->click();wait(100);
 check("window_toolbar_actual_size",zoomReadout&&zoomReadout->text()=="100%"&&std::abs(v->transform().m11()-1.)<.01);
 auto wheel=[&](QPoint pt,int dy){QWheelEvent ev(QPointF(pt),QPointF(v->viewport()->mapToGlobal(pt)),QPoint(),QPoint(0,dy),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);QApplication::sendEvent(v->viewport(),&ev);};
 if(v&&fit)fit->trigger();wait(100);v->centerOn(titlePoint(first)+QPointF(0,95));
 auto wheelPos=v->mapFromScene(titlePoint(first)+QPointF(0,95));
 const auto beforeZoom=v->transform().m11();const auto beforePoint=v->mapToScene(wheelPos);const double beforeGamma=gamma(first);
 wheel(wheelPos,120);wait(100);
 check("window_wheel_zoom",v->transform().m11()>beforeZoom&&gamma(first)==beforeGamma&&QLineF(beforePoint,v->mapToScene(wheelPos)).length()<5);
 wheel(wheelPos,-120);wait(100);
 check("window_wheel_back",std::abs(v->transform().m11()-beforeZoom)<.01);
 // Real magnified viewport paints, rather than screenshots enlarged afterward.
 if(fit)fit->trigger();wait(80);
 QPointer<QWidget> zoomIdentity=control(first,"property-gamma");
 auto*zoomNode=node(first);
 auto*zoomProxy=zoomNode?zoomNode->graphicsProxyWidget():nullptr;
 v->centerOn(titlePoint(first));
 auto zoomAt=v->mapFromScene(titlePoint(first));
 wheel(zoomAt,600);wait(160);
 auto magnified=v->viewport()->grab().toImage();
 check("window_zoom_quality",zoomProxy&&zoomProxy->cacheMode()==QGraphicsItem::NoCache&&
  zoomProxy->flags().testFlag(QGraphicsItem::ItemUsesExtendedStyleOption)&&
  v->renderHints().testFlag(QPainter::SmoothPixmapTransform)&&v->renderHints().testFlag(QPainter::TextAntialiasing)&&
  v->transform().m11()>1.5&&!magnified.isNull());
 check("window_zoom_identity",zoomIdentity&&zoomIdentity==control(first,"property-gamma")&&gamma(first)==beforeGamma);
 magnified.save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/native-graph-magnified.png");

 if(all)all->click();wait(100);
 const auto fitCenter=v->mapToScene(v->viewport()->rect().center());auto panStart=v->viewport()->rect().center();auto panEnd=panStart+QPoint(55,45);
 send(QEvent::MouseButtonPress,panStart,Qt::MiddleButton,Qt::MiddleButton);
 send(QEvent::MouseMove,panEnd,Qt::NoButton,Qt::MiddleButton);
 send(QEvent::MouseButtonRelease,panEnd,Qt::MiddleButton,Qt::NoButton);wait(100);
 auto panDelta=v->mapToScene(v->viewport()->rect().center())-fitCenter;
 check("window_pan_fitted",panDelta.x()<-20&&panDelta.y()<-20&&gamma(first)==beforeGamma);
 // Free placement supports negative Y above the initial row; use actual viewport gesture.
 if(fit)fit->trigger();if(free&&!free->isChecked())free->trigger();wait(150);
 auto upOrigin=titlePoint(first);v->centerOn(upOrigin);auto panA=v->mapFromScene(upOrigin),panB=panA+QPoint(0,125);
 send(QEvent::MouseButtonPress,panA,Qt::MiddleButton,Qt::MiddleButton);send(QEvent::MouseMove,panB,Qt::NoButton,Qt::MiddleButton);send(QEvent::MouseButtonRelease,panB,Qt::MiddleButton,Qt::NoButton);
 auto upStart=v->mapFromScene(upOrigin),upEnd=upStart-QPoint(0,85);
 bool upInView=v->viewport()->rect().contains(upStart)&&v->viewport()->rect().contains(upEnd);
 if(upInView){send(QEvent::MouseButtonPress,upStart,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,upEnd,Qt::NoButton,Qt::LeftButton);send(QEvent::MouseButtonRelease,upEnd,Qt::LeftButton,Qt::NoButton);}wait(350);
 check("window_free_upward",upInView&&titlePoint(first).y()<upOrigin.y()-55&&obs_source_filter_get_index(source,first)==originalFirst&&v->scene()->sceneRect().top()<0);
 // Overview is a manipulation surface, not a read-only screenshot.
 // Use the user-facing wheel gesture (rather than a raw transform that
 // leaves automatic fit enabled).
 auto smallOrigin=titlePoint(first);
 v->centerOn(smallOrigin);
 wheel(v->mapFromScene(smallOrigin),-960);wait(100);
 smallOrigin=titlePoint(first);v->centerOn(smallOrigin);
 auto smallStart=v->mapFromScene(smallOrigin);
 // Pan down first so an upward drag is wholly within the viewport.
 auto smallPan=smallStart+QPoint(0,110);
 send(QEvent::MouseButtonPress,smallStart,Qt::MiddleButton,Qt::MiddleButton);
 send(QEvent::MouseMove,smallPan,Qt::NoButton,Qt::MiddleButton);
 send(QEvent::MouseButtonRelease,smallPan,Qt::MiddleButton,Qt::NoButton);
 smallStart=v->mapFromScene(smallOrigin);auto smallEnd=smallStart-QPoint(0,48);
 blog(LOG_INFO,"LOWZOOM before scale=%f start=%d,%d end=%d,%d viewport=%d,%d",v->transform().m11(),smallStart.x(),smallStart.y(),smallEnd.x(),smallEnd.y(),v->viewport()->width(),v->viewport()->height());
 send(QEvent::MouseButtonPress,smallStart,Qt::LeftButton,Qt::LeftButton);
 send(QEvent::MouseMove,smallEnd,Qt::NoButton,Qt::LeftButton);
 send(QEvent::MouseButtonRelease,smallEnd,Qt::LeftButton,Qt::NoButton);wait(350);
 blog(LOG_INFO,"LOWZOOM after scale=%f delta=%f native=%d gamma=%f",v->transform().m11(),titlePoint(first).y()-smallOrigin.y(),obs_source_filter_get_index(source,first),gamma(first));
 check("window_zoomed_out_drag",v->transform().m11()<.5&&titlePoint(first).y()<smallOrigin.y()-100&&obs_source_filter_get_index(source,first)==originalFirst&&gamma(first)==beforeGamma);
 // Blank canvas remains a panning surface even when everything fits.
 QPoint blank;
 for(int y=30;y<v->viewport()->height()-90&&blank.isNull();y+=20)
  for(int x=30;x<v->viewport()->width()-90;x+=20)
   if(v->items(QPoint(x,y)).isEmpty()){blank=QPoint(x,y);break;}
 const auto oldCenter=v->mapToScene(v->viewport()->rect().center());
 const auto oldFilter=titlePoint(first);
 const auto lowScale=v->transform().m11();
 if(!blank.isNull()){
  send(QEvent::MouseButtonPress,blank,Qt::LeftButton,Qt::LeftButton);
  send(QEvent::MouseMove,blank+QPoint(64,48),Qt::NoButton,Qt::LeftButton);
  send(QEvent::MouseButtonRelease,blank+QPoint(64,48),Qt::LeftButton,Qt::NoButton);wait(100);
 }
 const auto panChange=(v->mapToScene(v->viewport()->rect().center())-oldCenter)*lowScale;
 check("window_empty_canvas_pan",!blank.isNull()&&QLineF(panChange,QPointF(-64,-48)).length()<6&&titlePoint(first)==oldFilter&&gamma(first)==beforeGamma);
 // Move both actual endpoints by their bodies at overview zoom.
 auto moveEndpoint=[&](const QString &tag){
  auto *socket=port(tag);if(!socket)return false;
  const auto origin=socket->sceneBoundingRect().center();
  QGraphicsProxyWidget *endpoint=nullptr;
  for(auto*i:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(i)){
   if(p->sceneBoundingRect().adjusted(-3,-3,3,3).contains(origin)){endpoint=p;break;}
  }
  if(!endpoint)return false;
  const auto cardCenter=endpoint->sceneBoundingRect().center();
  v->centerOn(cardCenter);wait(100);
  const auto start=v->mapFromScene(cardCenter),end=start+QPoint(0,112);
  if(!v->viewport()->rect().contains(start)||!v->viewport()->rect().contains(end))return false;
  send(QEvent::MouseButtonPress,start,Qt::LeftButton,Qt::LeftButton);
  send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);wait(350);
  auto*updated=port(tag);
  return updated&&updated->sceneBoundingRect().center().y()>origin.y()+200&&obs_source_filter_get_index(source,first)==originalFirst&&obs_source_filter_get_index(source,last)==originalLast;
 };
 const auto originalInput=port("am-out:@source")->sceneBoundingRect().center();
 const auto originalOutput=port("am-in:@output")->sceneBoundingRect().center();
 check("window_move_input",moveEndpoint("am-out:@source"));
 check("window_move_output",moveEndpoint("am-in:@output"));
 const auto placedInput=port("am-out:@source")->sceneBoundingRect().center();
 const auto placedOutput=port("am-in:@output")->sceneBoundingRect().center();
 if(dir)dir->trigger();wait(180);if(dir)dir->trigger();wait(250);
 check("window_endpoint_positions_persist",placedInput!=originalInput&&placedOutput!=originalOutput&&QLineF(placedInput,port("am-out:@source")->sceneBoundingRect().center()).length()<2&&QLineF(placedOutput,port("am-in:@output")->sceneBoundingRect().center()).length()<2);
 if(reset)reset->trigger();wait(200);
 check("window_endpoint_reset",QLineF(originalInput,port("am-out:@source")->sceneBoundingRect().center()).length()<2&&QLineF(originalOutput,port("am-in:@output")->sceneBoundingRect().center()).length()<2);


 if(reset)reset->trigger();if(free&&free->isChecked())free->trigger();if(fit)fit->trigger();wait(200);
 // Native wire editing also works below the inline editor cutoff.
 v->resetTransform();v->scale(.35,.35);
 auto*smallOut=port("am-out:"+uid(last)),*smallIn=port("am-in:"+uid(first));
 bool smallWire=false;
 if(smallOut&&smallIn){
  v->centerOn((smallOut->sceneBoundingRect().center()+smallIn->sceneBoundingRect().center())/2);
  auto p=v->mapFromScene(smallOut->sceneBoundingRect().center()),q=v->mapFromScene(smallIn->sceneBoundingRect().center());
  if(v->viewport()->rect().contains(p)&&v->viewport()->rect().contains(q)){
   send(QEvent::MouseButtonPress,p,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseMove,q,Qt::NoButton,Qt::LeftButton);send(QEvent::MouseButtonRelease,q,Qt::LeftButton,Qt::NoButton);wait(400);
   smallWire=obs_source_filter_get_index(source,last)==originalFirst;
  }
 }
 check("window_zoomed_out_wire",smallWire);
 if(smallWire)history(m,true);wait(400);if(fit)fit->trigger();wait(100);
 // The map should operate only on viewport navigation.
 auto*mapButton=graphAction(dlg,"aftermarket-native-filter-graph-map");
 if(mapButton)mapButton->trigger();wait(150);
 auto*map=v->findChild<QWidget*>("aftermarket-graph-minimap");
 check("window_map_visible",map&&map->isVisible()&&mapButton->isChecked()&&v->viewport()->rect().contains(map->geometry()));
 v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());wait(80);
 auto beforeMap=v->mapToScene(v->viewport()->rect()).boundingRect();
 if(map){
  QPoint point(map->width()-12,map->height()/2);
  QMouseEvent press(QEvent::MouseButtonPress,QPointF(point),QPointF(map->mapToGlobal(point)),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
  QApplication::sendEvent(map,&press);
  QMouseEvent release(QEvent::MouseButtonRelease,QPointF(point),QPointF(map->mapToGlobal(point)),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
  QApplication::sendEvent(map,&release);
 }
 wait(100);
 check("window_map_pan",map&&v->mapToScene(v->viewport()->rect()).boundingRect().center().x()>beforeMap.center().x()+40&&obs_source_filter_get_index(source,first)==originalFirst);
 if(map)dlg->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/native-graph-minimap.png");
 if(mapButton)mapButton->trigger();wait(100);
 check("window_map_toggle",map&&!map->isVisible()&&!mapButton->isChecked());
 // Node title context removal must ask before altering membership.
 v->centerOn(titlePoint(first));
 QPoint titlePos=v->mapFromScene(titlePoint(first));
 QContextMenuEvent nodeContext(QContextMenuEvent::Mouse,titlePos,v->viewport()->mapToGlobal(titlePos));
 QApplication::sendEvent(v->viewport(),&nodeContext);wait(100);
 auto*nodeMenu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
 QAction*removeAction=nullptr;if(nodeMenu)for(auto*action:nodeMenu->actions())if(action->objectName()=="aftermarket-graph-menu-remove")removeAction=action;
 if(removeAction){removeAction->trigger();nodeMenu->close();}else if(nodeMenu)nodeMenu->close();wait(140);
 QPointer<QMessageBox> confirm;for(auto*w:QApplication::topLevelWidgets())if(auto*box=qobject_cast<QMessageBox*>(w);box&&box->isVisible())confirm=box;
 bool asked=confirm&&confirm->button(QMessageBox::No);
 if(asked)confirm->button(QMessageBox::No)->click();wait(200);
 blog(LOG_INFO,"REMOVE_CANCEL action=%d asked=%d closed=%d parent=%d",removeAction!=nullptr,asked,!confirm||!confirm->isVisible(),obs_filter_get_parent(first)==source);
 check("window_remove_cancel",removeAction&&asked&&(!confirm||!confirm->isVisible())&&obs_filter_get_parent(first)==source);
 auto titleAction=[&](obs_source_t*f,const QString&key){
  v->centerOn(titlePoint(f));const auto p=v->mapFromScene(titlePoint(f));
  QContextMenuEvent context(QContextMenuEvent::Mouse,p,v->viewport()->mapToGlobal(p));QApplication::sendEvent(v->viewport(),&context);wait(100);
  QPointer<QMenu> popup=qobject_cast<QMenu*>(QApplication::activePopupWidget());
  if(!popup)return false;
  for(auto*action:popup->actions())if(action->objectName()=="aftermarket-graph-menu-"+key){
   action->trigger();if(popup)popup->close();return true;
  }
  popup->close();return false;
 };
 const auto settingsBefore=obs_source_get_settings(first);const QByteArray beforeColor=obs_data_get_json(settingsBefore);obs_data_release(settingsBefore);
 const QColor custom("#af6fd1");
 bool colorAction=titleAction(first,"color");wait(150);
 QPointer<QColorDialog> colorDialog;for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QColorDialog*>(w);c&&c->isVisible())colorDialog=c;
 if(colorDialog){colorDialog->setCurrentColor(custom);colorDialog->accept();}wait(350);
 auto colorOf=[&]{auto*c=node(first);return c?c->property("amGraphColor").value<QColor>():QColor();};
 auto*settingsAfter=obs_source_get_settings(first);const QByteArray afterColor=obs_data_get_json(settingsAfter);obs_data_release(settingsAfter);
 check("window_color_set",colorAction&&colorOf()==custom&&beforeColor==afterColor);
 if(dir)dir->trigger();wait(250);
 check("window_color_orientation",colorOf()==custom);
 if(dir)dir->trigger();wait(250);
 t->click();wait(180);t->click();wait(300);
 check("window_color_reopen",colorOf()==custom);
 QFile store(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/home/.config/obs-studio/plugin_config/aftermarket/filter-graph-layouts.json");
 QByteArray colorBytes;if(store.open(QIODevice::ReadOnly)){colorBytes=store.readAll();store.close();}
 check("window_color_persisted",colorBytes.contains("filter-graph:v1:colors")&&colorBytes.contains(custom.name().toUtf8()));
 if(mapButton)mapButton->trigger();wait(150);
 dlg->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/native-graph-accent.png");
 if(mapButton)mapButton->trigger();wait(100);
 bool resetColor=titleAction(first,"color-reset");wait(300);
 check("window_color_reset",resetColor&&!colorOf().isValid());

 // Blank canvas context menu must open the same compatible-filter search.
 QPoint emptyPoint(-1,-1);
 for(int y=v->viewport()->height()-20;y>=10&&emptyPoint.x()<0;y-=10)
  for(int x=10;x<v->viewport()->width()-10;x+=10)
   if(v->items(QPoint(x,y)).isEmpty()){emptyPoint=QPoint(x,y);break;}
 blog(LOG_INFO,"WINDOW_BLANK point=%d,%d",emptyPoint.x(),emptyPoint.y());
 QContextMenuEvent ctx(QContextMenuEvent::Mouse,emptyPoint,v->viewport()->mapToGlobal(emptyPoint));
 QApplication::sendEvent(v->viewport(),&ctx);wait(150);
 auto*menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
 QAction*addAction=nullptr;if(menu)for(auto*a:menu->actions())if(a->objectName()=="aftermarket-graph-menu-add")addAction=a;
 check("window_context_add",emptyPoint.x()>=0&&addAction!=nullptr);
 if(addAction){menu->close();addAction->trigger();}wait(200);
 QPointer<QDialog> searchDialog;for(auto*w:QApplication::topLevelWidgets())if(auto*d=qobject_cast<QDialog*>(w);d&&d->isVisible()&&d->objectName()=="aftermarket-graph-filter-picker")searchDialog=d;
 auto*search=searchDialog?searchDialog->findChild<QLineEdit*>("aftermarket-graph-filter-search"):nullptr;
 auto*results=searchDialog?searchDialog->findChild<QListWidget*>("aftermarket-graph-filter-results"):nullptr;
 if(search)search->setText("color_filter_v2");wait(100);
 check("window_picker_search",results&&results->count()==1&&results->item(0)->data(Qt::UserRole).toString()=="color_filter_v2");
 if(search){QKeyEvent enter(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(search,&enter);}wait(450);
 int addedCount=0;obs_source_enum_filters(source,[](obs_source_t*,obs_source_t*,void*p){++*static_cast<int*>(p);},&addedCount);
 bool searchedAdd=addedCount==3;
 check("window_picker_add",searchedAdd&&history(m,true));wait(400);
 if(searchDialog&&searchDialog->isVisible())searchDialog->close();
 auto*add=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-add");
 if(add)add->click();wait(200);
 QInputDialog*pick=nullptr;for(auto*w:QApplication::topLevelWidgets())if(auto*i=qobject_cast<QInputDialog*>(w);i&&i->isVisible())pick=i;
 bool picked=pick!=nullptr;
 if(pick){auto*c=pick->findChild<QComboBox*>();if(c)for(int n=0;n<c->count();++n)if(c->itemText(n).contains("(color_filter_v2)")){c->setCurrentIndex(n);break;}pick->accept();}
 else for(auto*w:QApplication::topLevelWidgets())if(auto*d=qobject_cast<QDialog*>(w);d&&d->isVisible()&&d->objectName()=="aftermarket-graph-filter-picker"){
  if(auto*input=d->findChild<QLineEdit*>("aftermarket-graph-filter-search")){input->setText("color_filter_v2");QKeyEvent enter(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(input,&enter);picked=true;}break;
 }wait(550);
 int count=0;obs_source_enum_filters(source,[](obs_source_t*,obs_source_t*,void*p){++*static_cast<int*>(p);},&count);
 check("window_add",picked&&count==3);
 check("window_add_undo",picked&&history(m,true));wait(450);
 count=0;obs_source_enum_filters(source,[](obs_source_t*,obs_source_t*,void*p){++*static_cast<int*>(p);},&count);
 check("window_add_undo_count",count==2);
 if(v){
  dlg->resize(1450,900);wait(150);
  auto*all=dlg->findChild<QPushButton*>("aftermarket-native-filter-graph-all");if(all)all->click();wait(200);
  dlg->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/native-graph.png");
  const auto originalPixel=pixel(node(first),12);const auto old=v->palette();auto light=old;
  const bool wasLight=old.color(QPalette::Window).lightness()>140;
  light.setColor(QPalette::Window,QColor("#e6e8ec"));light.setColor(QPalette::Base,QColor("#ffffff"));
  light.setColor(QPalette::Button,QColor("#d6dae1"));light.setColor(QPalette::Text,QColor("#23252a"));
  light.setColor(QPalette::WindowText,QColor("#23252a"));light.setColor(QPalette::ButtonText,QColor("#23252a"));
  light.setColor(QPalette::Highlight,QColor("#3768a2"));light.setColor(QPalette::Mid,QColor("#9da4ad"));
  if(wasLight){
   light.setColor(QPalette::Window,QColor("#20232a"));light.setColor(QPalette::Base,QColor("#252934"));
   light.setColor(QPalette::Button,QColor("#353b48"));light.setColor(QPalette::Text,QColor("#e5e8ed"));
   light.setColor(QPalette::WindowText,QColor("#e5e8ed"));light.setColor(QPalette::ButtonText,QColor("#e5e8ed"));
   light.setColor(QPalette::Mid,QColor("#555e6c"));
  }
  v->setPalette(light);wait(450);auto changedPixel=pixel(node(first),12);
  const auto image=node(first)?node(first)->grab().toImage():QImage();
  int darkText=0;
  if(!image.isNull())for(int y=40;y<std::min(170,image.height());++y)for(int x=12;x<std::min(90,image.width());++x)
   if(wasLight?image.pixelColor(x,y).lightness()>185:image.pixelColor(x,y).lightness()<100)++darkText;
  check("window_style_palette",changedPixel.isValid()&&originalPixel.isValid()&&(wasLight?originalPixel.lightness()>changedPixel.lightness()+45:changedPixel.lightness()>originalPixel.lightness()+45)&&darkText>35);
  dlg->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/native-graph-light.png");
  v->setPalette(old);wait(250);
 }
 // Overview must collapse presentation only, keep sockets, and allow local expansion.
 auto*overview=graphAction(dlg,"aftermarket-native-filter-graph-overview");
 const int detailHeight=node(first)?node(first)->height():0;
 const int firstIndex=obs_source_filter_get_index(source,first),lastIndex=obs_source_filter_get_index(source,last);
 auto*detailType=qobject_cast<QLabel*>(control(first,"type"));
 check("window_node_order",detailType&&detailType->text().contains("Node 1 of 2")&&!control(first,"summary"));
 if(overview)overview->trigger();wait(250);
 auto*overviewType=qobject_cast<QLabel*>(control(first,"type"));
 auto*summaryLabel=qobject_cast<QLabel*>(control(first,"summary"));
 check("window_node_summary",overview&&overview->isChecked()&&summaryLabel&&summaryLabel->text().contains("Gamma")&&overviewType&&overviewType->text().contains("Node 1 of 2"));
 check("window_overview_compact",overview&&overview->isChecked()&&node(first)&&node(first)->height()<detailHeight&&!control(first,"property-gamma")&&!control(last,"property-gamma")&&port("am-in:"+uid(first))&&port("am-out:"+uid(last)));
 auto*fold=qobject_cast<QToolButton*>(control(first,"fold"));if(fold)fold->click();wait(250);
 check("window_overview_local_expand",fold&&control(first,"property-gamma")&&!control(last,"property-gamma")&&obs_source_filter_get_index(source,first)==firstIndex&&obs_source_filter_get_index(source,last)==lastIndex);
 if(overview)overview->trigger();wait(250);
 check("window_overview_restore",overview&&!overview->isChecked()&&control(first,"property-gamma")&&control(last,"property-gamma")&&!control(first,"summary"));
 // Header click rolls up; a drag from the same header pans instead.
 if(fit)fit->trigger();wait(100);
 v->centerOn(titlePoint(first));auto hp=v->mapFromScene(titlePoint(first));
 const int beforeFoldHeight=node(first)?node(first)->height():0;
 send(QEvent::MouseButtonPress,hp,Qt::MiddleButton,Qt::MiddleButton);send(QEvent::MouseButtonRelease,hp,Qt::MiddleButton,Qt::NoButton);wait(250);
 check("window_middle_header_fold",!control(first,"property-gamma")&&node(first)&&node(first)->height()<beforeFoldHeight&&control(last,"property-gamma")&&port("am-in:"+uid(first)));
 hp=v->mapFromScene(titlePoint(first));
 send(QEvent::MouseButtonPress,hp,Qt::MiddleButton,Qt::MiddleButton);send(QEvent::MouseButtonRelease,hp,Qt::MiddleButton,Qt::NoButton);wait(250);
 check("window_middle_header_unfold",control(first,"property-gamma")&&control(last,"property-gamma"));
 hp=v->mapFromScene(titlePoint(first));auto headerEnd=hp+QPoint(35,35);
 send(QEvent::MouseButtonPress,hp,Qt::MiddleButton,Qt::MiddleButton);send(QEvent::MouseMove,headerEnd,Qt::NoButton,Qt::MiddleButton);send(QEvent::MouseButtonRelease,headerEnd,Qt::MiddleButton,Qt::NoButton);wait(150);
 check("window_middle_header_drag",control(first,"property-gamma")&&obs_source_filter_get_index(source,first)==firstIndex);
 auto*slider=qobject_cast<QSlider*>(control(first,"slider-gamma"));
 auto*number=qobject_cast<QDoubleSpinBox*>(control(first,"property-gamma"));
 auto*shortLabel=qobject_cast<QLabel*>(control(first,"label-gamma"));
 auto*contrastControl=control(first,"property-contrast");
 auto*contrastCaption=control(first,"label-contrast");
 check("window_compact_slider",shortLabel&&slider&&number&&shortLabel->buddy()==number&&
   shortLabel->geometry().right()<slider->geometry().left()&&slider->geometry().right()<number->geometry().left()&&
   std::abs(shortLabel->geometry().center().y()-number->geometry().center().y())<5&&slider->width()>=80&&number->width()>=76);
 check("window_compact_slider_alignment",contrastControl&&contrastCaption&&shortLabel&&number&&
   contrastControl->geometry().left()==number->geometry().left()&&contrastCaption->geometry().left()==shortLabel->geometry().left());

 const double oldGamma=gamma(first);
 if(slider){slider->setSliderDown(true);slider->setSliderPosition(slider->minimum()+slider->maximum()/3);slider->setSliderDown(false);}wait(350);
 const double newGamma=gamma(first);
 check("window_native_slider_edit",slider&&number&&std::abs(newGamma-oldGamma)>.05&&std::abs(number->value()-newGamma)<.001);
 const bool sliderUndo=slider&&history(m,true);wait(500);
 check("window_native_slider_undo",sliderUndo&&std::abs(gamma(first)-oldGamma)<.001&&slider==control(first,"slider-gamma")&&number&&std::abs(number->value()-oldGamma)<.001);
 obs_source_filter_remove(source,last);wait(950);check("window_external_remove",!control(last,"select")&&control(first,"select"));
 auto*temporary=obs_source_create_private("color_filter_v2","Removal test",nullptr);
 obs_source_filter_add(source,temporary);const QString temporaryId=uid(temporary);wait(800);
 bool removal=titleAction(temporary,"remove");wait(150);
 QPointer<QMessageBox> removePrompt;for(auto*w:QApplication::topLevelWidgets())if(auto*box=qobject_cast<QMessageBox*>(w);box&&box->isVisible())removePrompt=box;
 if(removePrompt)if(auto*yes=removePrompt->button(QMessageBox::Yes))yes->click();wait(550);
 bool removed=removal&&obs_filter_get_parent(temporary)==nullptr&&!control(temporary,"select");
 check("window_remove_confirm",removed);
 if(obs_filter_get_parent(temporary)==source)obs_source_filter_remove(source,temporary);
 obs_source_release(temporary);temporary=nullptr;wait(100);
 bool undone=removed&&history(m,true);wait(550);
 OBSSourceAutoRelease restored=obs_get_source_by_uuid(temporaryId.toUtf8().constData());
 check("window_remove_undo",undone&&restored&&obs_filter_get_parent(restored)==source&&control(restored,"select"));
 if(restored&&obs_filter_get_parent(restored)==source)obs_source_filter_remove(source,restored);
 wait(350);

 obs_source_info actionInfo{};actionInfo.id="am_graph_action_fixture";actionInfo.type=OBS_SOURCE_TYPE_FILTER;actionInfo.output_flags=OBS_SOURCE_VIDEO;
 actionInfo.get_name=fixtureName;actionInfo.create=fixtureCreate;actionInfo.destroy=fixtureDestroy;actionInfo.get_properties=graphActionProps;obs_register_source(&actionInfo);
 auto *actionFilter=obs_source_create_private(actionInfo.id,"Action fixture",nullptr);
 if(actionFilter)obs_source_filter_add(source,actionFilter);wait(750);
 auto*actionButton=qobject_cast<QPushButton*>(control(actionFilter,"property-run_action"));
 auto*disabledAction=qobject_cast<QPushButton*>(control(actionFilter,"property-disabled_action"));
 check("window_action_buttons",actionButton&&actionButton->text()=="Run fixture action"&&actionButton->isEnabled()&&disabledAction&&!disabledAction->isEnabled()&&!control(actionFilter,"property-url_action"));
 if(actionButton){
  auto *proxy=node(actionFilter)->graphicsProxyWidget();
  const auto center=proxy->mapToScene(proxy->subWidgetRect(actionButton).center());
  if(fit)fit->trigger();v->centerOn(center);
  const auto pt=v->mapFromScene(center);
  send(QEvent::MouseButtonPress,pt,Qt::LeftButton,Qt::LeftButton);send(QEvent::MouseButtonRelease,pt,Qt::LeftButton,Qt::NoButton);wait(450);
 }
 check("window_action_callback",graphActionCalls==1&&control(actionFilter,"property-run_action"));
 if(actionFilter){obs_source_filter_remove(source,actionFilter);obs_source_release(actionFilter);}wait(500);

 obs_source_info largeInfo{};largeInfo.id="am_graph_large_fixture";largeInfo.type=OBS_SOURCE_TYPE_FILTER;largeInfo.output_flags=OBS_SOURCE_VIDEO;
 largeInfo.get_name=fixtureName;largeInfo.create=fixtureCreate;largeInfo.destroy=fixtureDestroy;largeInfo.get_properties=graphLargeProps;obs_register_source(&largeInfo);
 auto *largeFilter=obs_source_create_private(largeInfo.id,"Large property fixture",nullptr);
 if(largeFilter){obs_source_filter_add(source,largeFilter);wait(800);}
 auto showAll=[&](){
  auto*card=node(largeFilter);if(!card)return static_cast<QPushButton*>(nullptr);
  for(auto*b:card->findChildren<QPushButton*>())if(b->text().startsWith("Show all"))return b;
  return static_cast<QPushButton*>(nullptr);
 };
 auto*showAllButton=showAll();
 check("window_large_form_show_all",largeFilter&&showAllButton);
 if(showAllButton){showAllButton->click();wait(650);}
 auto largeNode=node(largeFilter);
 auto*scroll=largeNode?largeNode->findChild<QScrollArea*>("aftermarket-graph-"+uid(largeFilter)+"-form-scroll"):nullptr;
 auto*firstSetting=qobject_cast<QSpinBox*>(control(largeFilter,"property-setting_0"));
 auto*lastSetting=qobject_cast<QSpinBox*>(control(largeFilter,"property-setting_39"));
 const int largeCardHeight=largeNode?largeNode->height():0;
 check("window_large_form_bounded",scroll&&scroll->verticalScrollBar()->maximum()>0&&scroll->widget()->height()>scroll->viewport()->height()&&largeCardHeight>0&&largeCardHeight<650&&firstSetting&&lastSetting);
 check("window_large_form_small_unchanged",node(first)&&!node(first)->findChild<QScrollArea*>("aftermarket-graph-"+uid(first)+"-form-scroll"));
 if(scroll&&largeNode&&firstSetting){
  auto *bar=scroll->verticalScrollBar();bar->setValue(0);
  auto *proxy=largeNode->graphicsProxyWidget();
  const auto center=proxy?proxy->mapToScene(proxy->subWidgetRect(scroll).center()):QPointF();
  v->centerOn(center);
  const auto point=v->mapFromScene(center);
  const auto beforeZoom=v->transform().m11();
  if(v->viewport()->rect().contains(point)){
   QWheelEvent wheelScroll(QPointF(point),QPointF(v->viewport()->mapToGlobal(point)),QPoint(),QPoint(0,-120),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
   QApplication::sendEvent(v->viewport(),&wheelScroll);
  }
  wait(150);
  check("window_large_form_wheel_scroll",bar->value()>0&&std::abs(v->transform().m11()-beforeZoom)<.001&&firstSetting->value()==0);
  bar->setValue(bar->maximum());QApplication::processEvents();wait(80);
  const auto topLeft=lastSetting->mapTo(scroll->viewport(),QPoint(0,0));
  check("window_large_form_reachable",scroll->viewport()->rect().intersects(QRect(topLeft,lastSetting->size())));
 }
 if(largeFilter){obs_source_filter_remove(source,largeFilter);obs_source_release(largeFilter);}wait(850);

 dlg->resize(300,700);wait(650);
 auto*compactFirst=node(first);
 auto*compactSlider=qobject_cast<QSlider*>(control(first,"slider-gamma"));
 auto*compactNumber=qobject_cast<QDoubleSpinBox*>(control(first,"property-gamma"));
 auto*compactCaption=qobject_cast<QLabel*>(control(first,"label-gamma"));
 blog(LOG_INFO,"COMPACT_WIDTH dialog=%d viewport=%d card=%d slider=%d number=%d",dlg->width(),v?v->viewport()->width():0,compactFirst?compactFirst->width():0,compactSlider?compactSlider->width():0,compactNumber?compactNumber->width():0);
 check("window_compact_width",v&&v->viewport()->width()<285&&compactFirst&&compactFirst->width()<=230&&
   compactSlider&&compactNumber&&compactCaption&&
   compactCaption->geometry().center().y()<compactSlider->geometry().center().y()&&
   compactSlider->geometry().right()<compactNumber->geometry().left()&&
   compactNumber->geometry().right()<=compactFirst->width()&&std::abs(gamma(first)-oldGamma)<.001);
 dlg->resize(1100,740);wait(650);
 auto*regularFirst=node(first);
 check("window_compact_restore",regularFirst&&regularFirst->width()>250&&control(first,"property-gamma")&&std::abs(gamma(first)-oldGamma)<.001);
 t->click();wait(400);check("window_list_restored",list->isVisible()&&split->isVisible()&&list->count()==1&&separator&&!separator->isVisible());
 dlg->close();wait(350);obs_frontend_open_source_filters(other);wait(650);
 QDialog*next=nullptr;for(auto*w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicFilters")&&w->isVisible())next=qobject_cast<QDialog*>(w);
 auto*nextToggle=next?next->findChild<QPushButton*>("aftermarket-native-filter-graph-toggle"):nullptr;
 if(nextToggle)nextToggle->click();wait(300);
 auto*nextView=next?next->findChild<QGraphicsView*>("aftermarket-filter-graph"):nullptr;
 bool empty=nextView&&nextView->isVisible();if(nextView)for(auto*i:nextView->scene()->items())if(i->data(0).toString()=="am-drag:"+uid(first))empty=false;
 check("window_empty_other",empty);
 finish();
}
// Native edit benchmark, run in an isolated OBS process for each binary.
// Measures edit dispatch plus two GUI event-drain passes, not paint latency.
static void benchmarkProbe(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*d=m?m->findChild<QDockWidget*>("aftermarket-source-inspector-dock"):nullptr;
 auto*scene=obs_frontend_get_current_scene();
 auto*source=obs_source_create("color_source_v3","Benchmark source",nullptr,nullptr);
 auto*item=scene&&source?obs_scene_add(obs_scene_from_source(scene),source):nullptr;
 QList<obs_source_t*> filters;
 auto finish=[&]{
  if(source)obs_source_remove(source);
  for(auto*f:filters)obs_source_release(f);
  if(source)obs_source_release(source);
  if(scene)obs_source_release(scene);
  if(m)m->close();
 };
 if(!d||!item){check("benchmark_setup",false);finish();return;}
 for(int i=0;i<10;++i){
  auto*f=obs_source_create_private("color_filter_v2",QString("Benchmark %1").arg(i).toUtf8().constData(),nullptr);
  if(!f){check("benchmark_setup",false);finish();return;}
  filters.append(f);obs_source_filter_add(source,f);
 }
 obs_sceneitem_select(item,true);
 d->show();d->raise();wait(1100);
 auto*t=d->findChild<QPushButton*>("aftermarket-inspect-filter-graph-toggle");
 if(t&&!t->isChecked())t->click();wait(350);
 auto*v=d->findChild<QGraphicsView*>("aftermarket-filter-graph");
 auto control=[&](obs_source_t*f)->QDoubleSpinBox*{
  const auto name="aftermarket-graph-"+QString::fromUtf8(obs_source_get_uuid(f))+"-property-gamma";
  if(v)for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
   if(auto*c=p->widget()->findChild<QDoubleSpinBox*>(name))return c;
  return nullptr;
 };
 if(!v||!v->isVisible()||!control(filters.first())||!control(filters.last())){
  check("benchmark_setup",false);finish();return;
 }
 check("benchmark_setup",true);
 QList<double> times;int retained=0;bool ok=true;
 for(int i=0;i<25;++i){
  auto*c=control(filters.first());
  QPointer<QDoubleSpinBox> neighbor=control(filters.last());
  if(!c||!neighbor){ok=false;break;}
  const double value=i%2?.25:.5;
  QElapsedTimer timer;timer.start();
  c->setValue(value);QMetaObject::invokeMethod(c,"editingFinished");
  QApplication::processEvents(QEventLoop::AllEvents);
  QApplication::processEvents(QEventLoop::AllEvents);
  const double elapsed=timer.nsecsElapsed()/1e6;
  auto*updated=control(filters.first());
  if(!updated||std::abs(updated->value()-value)>.001||std::abs(gamma(filters.first())-value)>.001){ok=false;break;}
  if(i>=5){times.append(elapsed);if(neighbor&&neighbor==control(filters.last()))++retained;}
  wait(20);
 }
 std::sort(times.begin(),times.end());
 check("benchmark_edits",ok&&times.size()==20);
 if(times.size()==20)blog(LOG_INFO,"GRAPHBENCH samples=%d median_ms=%.3f p95_ms=%.3f neighbor_retained=%d",int(times.size()),(times[9]+times[10])/2,times[18],retained);
 finish();
}
static void sourceTabsProbe(){
 auto *m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *scene=obs_frontend_get_current_scene();
 auto *source=obs_source_create("color_source_v3","Tabbed source fixture",nullptr,nullptr);
 auto *other=obs_source_create("color_source_v3","Other tabbed source",nullptr,nullptr);
 if(scene&&source&&other){obs_scene_add(obs_scene_from_source(scene),source);obs_scene_add(obs_scene_from_source(scene),other);}
 auto window=[](const char*type)->QDialog*{
  for(auto*w:QApplication::topLevelWidgets())if(w->isVisible()&&w->inherits(type))return qobject_cast<QDialog*>(w);
  return nullptr;
 };
 auto tabs=[](QDialog *d){return d?d->findChild<QTabBar*>("aftermarket-source-editor-tabs"):nullptr;};
 obs_frontend_open_source_properties(source);wait(650);
 QPointer<QDialog> properties=window("OBSBasicProperties");
 auto *p=tabs(properties);
 check("tabs_properties",p&&p->count()==2&&p->currentIndex()==0&&properties->windowTitle().contains("Tabbed source fixture"));
 if(p)p->setCurrentIndex(1);wait(650);
 QPointer<QDialog> filters=window("OBSBasicFilters");
 auto *f=tabs(filters);
 check("tabs_filters",f&&f->currentIndex()==1&&filters->windowTitle().contains("Tabbed source fixture")&&!window("OBSBasicProperties"));
 if(f)f->setCurrentIndex(0);wait(650);
 properties=window("OBSBasicProperties");p=tabs(properties);
 check("tabs_roundtrip",p&&p->currentIndex()==0&&properties->windowTitle().contains("Tabbed source fixture")&&!window("OBSBasicFilters"));
 // Trigger the native dirty-close confirmation and cancel tab switching.
 if(properties&&p){
  OBSDataAutoRelease d=obs_source_get_settings(source);obs_data_set_int(d,"color",0xff00ff00);obs_source_update(source,d);
  QTimer::singleShot(200,qApp,[]{for(auto*w:QApplication::topLevelWidgets())if(auto*b=qobject_cast<QMessageBox*>(w);b&&b->isVisible())if(auto*c=b->button(QMessageBox::Cancel))c->click();});
  p->setCurrentIndex(1);wait(750);
 }
 check("tabs_cancel",properties&&properties->isVisible()&&tabs(properties)&&tabs(properties)->currentIndex()==0&&!window("OBSBasicFilters"));
 if(properties&&tabs(properties)){
  QTimer::singleShot(200,qApp,[]{for(auto*w:QApplication::topLevelWidgets())if(auto*b=qobject_cast<QMessageBox*>(w);b&&b->isVisible())if(auto*c=b->button(QMessageBox::Save))c->click();});
  tabs(properties)->setCurrentIndex(1);wait(750);
 }
 filters=window("OBSBasicFilters");
 check("tabs_save",filters&&tabs(filters)&&tabs(filters)->currentIndex()==1&&filters->windowTitle().contains("Tabbed source fixture")&&!window("OBSBasicProperties"));
 OBSDataAutoRelease saved=obs_source_get_settings(source);
 check("tabs_settings_preserved",obs_data_get_int(saved,"color")==0xff00ff00);
 if(filters&&tabs(filters)){
  obs_frontend_open_source_properties(other);wait(350);
  auto*otherProperties=window("OBSBasicProperties");
  QTimer::singleShot(200,qApp,[]{for(auto*w:QApplication::topLevelWidgets())if(auto*b=qobject_cast<QMessageBox*>(w);b&&b->isVisible())if(auto*c=b->button(QMessageBox::Ok))c->click();});
  tabs(filters)->setCurrentIndex(0);wait(650);
  check("tabs_other_source_preserved",filters&&filters->isVisible()&&tabs(filters)->currentIndex()==1&&otherProperties&&otherProperties==window("OBSBasicProperties")&&otherProperties->windowTitle().contains("Other tabbed source"));
  if(otherProperties)otherProperties->close();wait(250);
 }else check("tabs_other_source_preserved",false);

 if(filters){
  auto *toggle=filters->findChild<QPushButton*>("aftermarket-native-filter-graph-toggle");
  if(toggle)toggle->click();wait(350);
  auto *v=filters->findChild<QGraphicsView*>("aftermarket-filter-graph");
  bool preview=false;
  if(v)for(auto*i:v->scene()->items())if(auto*proxy=qgraphicsitem_cast<QGraphicsProxyWidget*>(i))
   if(auto*button=proxy->widget()->findChild<QToolButton*>("aftermarket-graph-output-preview-toggle"))preview=button->isChecked()&&proxy->widget()->findChild<QLabel*>("aftermarket-graph-output-preview");
  check("tabs_graph_preview_default",preview);
 }else check("tabs_graph_preview_default",false);
 // Close fixtures through native buttons; no test touches the user's OBS.
 for(auto*w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicProperties")&&w->isVisible()){
  auto*d=w->findChild<QDialogButtonBox*>();if(d&&d->button(QDialogButtonBox::Ok))d->button(QDialogButtonBox::Ok)->click();
 }else if(w->inherits("OBSBasicFilters")&&w->isVisible())w->close();
 wait(350);
 if(source)obs_source_release(source);if(other)obs_source_release(other);if(scene)obs_source_release(scene);if(m)m->close();
}
static void run(){
 if(qgetenv("PRESET_SOURCE_TABS")=="1"){sourceTabsProbe();return;}
 if(qgetenv("PRESET_BENCHMARK")=="1"){benchmarkProbe();return;}
 if(qgetenv("PRESET_NATIVE_WINDOW")=="1"){nativeWindowProbe();return;}

 if(qgetenv("PRESET_SIDECHAIN")=="builder"){builderSidechainProbe();return;}
 if(qgetenv("PRESET_SIDECHAIN")=="1"){sidechainProbe();return;}

 if(qgetenv("PRESET_AUX")=="1"){auxiliaryProbe();return;}
 if(qgetenv("PRESET_MODULATION")=="1"){modulationProbe();return;}

 const auto restart=qgetenv("PRESET_RESTART");
 if(restart=="seed"||restart=="read"){restartProbe(restart=="seed");return;}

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
 auto*gammaLabel=control?control->parentWidget()->findChild<QLabel*>(QString("aftermarket-graph-%1-label-gamma").arg(QString::fromUtf8(obs_source_get_uuid(a)))):nullptr;
 auto*gammaSlider=qobject_cast<QSlider*>(find("slider-gamma"));
 check("compact_gamma_label",gammaLabel&&gammaLabel->buddy()==control&&gammaSlider&&gammaSlider->width()>=80&&
  gammaLabel->geometry().right()<gammaSlider->geometry().left()&&gammaSlider->geometry().right()<control->geometry().left()&&
  std::abs(gammaLabel->geometry().center().y()-control->geometry().center().y())<5);
 auto*contrastControl=find("property-contrast");
 auto*contrastLabel=qobject_cast<QLabel*>(find("label-contrast"));
 const int nextGap=control&&contrastControl?contrastControl->geometry().top()-control->geometry().bottom()-1:-1;
 check("tight_graph_caption_gap",nextGap>=3&&nextGap<=8&&contrastLabel&&gammaLabel&&contrastLabel->geometry().left()==gammaLabel->geometry().left());



 QPointer<QDoubleSpinBox> gammaIdentity=control;
 QPointer<QWidget> otherIdentity=findFor(b,"property-gamma");
 QGraphicsProxyWidget *originalProxy=nullptr;
 for(auto*item:v->scene()->items())if(auto*proxy=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
  if(control&&proxy->widget()->findChild<QWidget*>(control->objectName()))originalProxy=proxy;
 QPointer<QGraphicsProxyWidget> proxyIdentity=originalProxy;
 if(control){control->setValue(.42);QMetaObject::invokeMethod(control,"editingFinished");}
 wait(300);check("native_setting",std::abs(gamma(a)-.42)<.001&&std::abs(gamma(b))<.001);
 check("value_edit_identity",gammaIdentity&&gammaIdentity==find("property-gamma")&&otherIdentity&&otherIdentity==findFor(b,"property-gamma")&&proxyIdentity&&proxyIdentity->widget()->findChild<QWidget*>(gammaIdentity->objectName())==gammaIdentity);

 check("setting_undo",history(m,true)&&std::abs(gamma(a))<.001);
 check("setting_redo",history(m,false)&&std::abs(gamma(a)-.42)<.001);
 wait(950);
 check("undo_redo_identity",gammaIdentity&&gammaIdentity==find("property-gamma")&&std::abs(gammaIdentity->value()-.42)<.001);
 auto*feedback=d->findChild<QLabel*>("aftermarket-inspect-feedback");
 check("history_success_visible",feedback&&feedback->text().contains("Redo applied"));
 auto*externalUndo=obs_source_get_settings(a);obs_data_set_double(externalUndo,"gamma",.63);obs_source_update(a,externalUndo);obs_data_release(externalUndo);
 bool staleUndo=history(m,true);wait(950);
 check("history_stale_undo_visible",staleUndo&&std::abs(gamma(a)-.63)<.001&&feedback&&feedback->text().contains("Undo skipped")&&feedback->text().contains("settings changed"));
 bool staleRedo=history(m,false);wait(950);
 check("history_stale_redo_visible",staleRedo&&std::abs(gamma(a)-.63)<.001&&feedback&&feedback->text().contains("Redo skipped"));
 externalUndo=obs_source_get_settings(a);obs_data_set_double(externalUndo,"gamma",.42);obs_source_update(a,externalUndo);obs_data_release(externalUndo);

 wait(950);
 auto*repeat=qobject_cast<QDoubleSpinBox*>(find("property-gamma"));
 QPointer<QDoubleSpinBox> repeatIdentity=repeat;
 if(repeat){repeat->setValue(0.);QMetaObject::invokeMethod(repeat,"editingFinished");}
 wait(300);const bool returnedToInitial=std::abs(gamma(a))<.001&&repeatIdentity&&repeatIdentity==find("property-gamma");
 if(repeatIdentity){repeatIdentity->setValue(.42);QMetaObject::invokeMethod(repeatIdentity,"editingFinished");}
 wait(300);check("repeat_edit_identity",returnedToInitial&&repeatIdentity&&repeatIdentity==find("property-gamma")&&std::abs(gamma(a)-.42)<.001);
 auto*enabled=qobject_cast<QCheckBox*>(find("enabled"));
 if(enabled)enabled->click();wait(300);check("native_bypass",enabled&&!obs_source_enabled(a));
 check("bypass_undo",history(m,true)&&obs_source_enabled(a));
 wait(950);
 auto*select=qobject_cast<QPushButton*>(find("select"));
 if(select)select->click();
 auto*up=d->findChild<QPushButton*>("aftermarket-inspect-filter-up");
 auto*down=d->findChild<QPushButton*>("aftermarket-inspect-filter-down");
 QPointer<QWidget> orderA=findFor(a,"property-gamma"),orderB=findFor(b,"property-gamma");
 int old=obs_source_filter_get_index(s,a);
 if(select&&up&&down){if(old==0)up->click();else down->click();}
 wait(250);check("native_order",select&&obs_source_filter_get_index(s,a)!=old);
 check("order_undo",history(m,true)&&obs_source_filter_get_index(s,a)==old);
 wait(900);
 check("chain_reorder_identity",orderA&&orderA==findFor(a,"property-gamma")&&orderB&&orderB==findFor(b,"property-gamma"));
 QPointer<QWidget> addNeighbor=findFor(a,"property-gamma");
 auto *dynamic=obs_source_create_private(info.id,"Dynamic graph",nullptr);
 obs_source_filter_add(s,dynamic);wait(950);
 auto *extra=qobject_cast<QCheckBox*>(findFor(dynamic,"property-extra"));
 check("dynamic_hidden",extra&&!findFor(dynamic,"property-amount"));
 check("chain_add_identity",addNeighbor&&addNeighbor==findFor(a,"property-gamma"));
 QPointer<QWidget> schemaNeighbor=findFor(a,"property-gamma"),schemaTitle=findFor(dynamic,"select");
 auto proxyFor=[&](QWidget *child)->QGraphicsProxyWidget*{
  if(!child||!v)return nullptr;
  for(auto*item:v->scene()->items())if(auto*p=qgraphicsitem_cast<QGraphicsProxyWidget*>(item))
   if(p->widget()&&(p->widget()==child||p->widget()->isAncestorOf(child)))return p;
  return nullptr;
 };
 QPointer<QGraphicsProxyWidget> schemaProxy=proxyFor(schemaTitle);
 auto socketCenter=[&](const QString &tag){
  for(auto*item:v->scene()->items())if(item->data(0).toString()==tag)return item->sceneBoundingRect().center();
  return QPointF(-1,-1);
 };
 const auto outputBefore=socketCenter("am-in:@output");
 // A marker is stronger than pointer equality: a deleted graphics item can
 // be allocated again at the same address.
 auto socketItem=[&](const QString &tag)->QGraphicsItem*{
  if(v)for(auto*item:v->scene()->items())if(item->data(0).toString()==tag)return item;
  return nullptr;
 };
 auto edgeIntoOutput=[&]()->QGraphicsPathItem*{
  const auto target=socketCenter("am-in:@output");
  if(v)for(auto*item:v->scene()->items())if(auto*path=qgraphicsitem_cast<QGraphicsPathItem*>(item)){
   if(path->zValue()!=-1||path->path().isEmpty())continue;
   if(QLineF(path->mapToScene(path->path().currentPosition()),target).length()<1.)return path;
  }
  return nullptr;
 };
 auto *beforeSocket=socketItem("am-in:@output");
 auto *beforeEdge=edgeIntoOutput();
 auto *beforeGrip=socketItem("am-drag:"+QString::fromUtf8(obs_source_get_uuid(dynamic)));
 if(beforeSocket)beforeSocket->setData(99,"socket-survived");
 if(beforeEdge)beforeEdge->setData(99,"edge-survived");
 if(beforeGrip)beforeGrip->setData(99,"grip-survived");

 const auto heightBefore=schemaProxy?schemaProxy->sceneBoundingRect().height():0.;

 if(extra)extra->click();wait(350);
 auto*amount=qobject_cast<QSpinBox*>(findFor(dynamic,"property-amount"));
 check("dynamic_reveal",amount&&amount->isVisible());
 check("dynamic_form_identity",schemaNeighbor&&schemaNeighbor==findFor(a,"property-gamma")&&schemaTitle&&schemaTitle==findFor(dynamic,"select")&&schemaProxy&&schemaProxy==proxyFor(schemaTitle));
 const auto outputAfter=socketCenter("am-in:@output");
 const auto nodeOutput=socketCenter("am-out:"+QString::fromUtf8(obs_source_get_uuid(dynamic)));
 check("dynamic_form_reflow",schemaProxy&&schemaProxy->sceneBoundingRect().height()>heightBefore&&outputBefore.y()>=0&&outputAfter.y()>outputBefore.y()&&std::abs(nodeOutput.y()-schemaProxy->sceneBoundingRect().bottom())<1.);
 auto *afterSocket=socketItem("am-in:@output");
 auto *afterEdge=edgeIntoOutput();
 auto *afterGrip=socketItem("am-drag:"+QString::fromUtf8(obs_source_get_uuid(dynamic)));
 check("reflow_socket_reused",afterSocket&&afterSocket->data(99).toString()=="socket-survived");
 check("reflow_edge_reused",afterEdge&&afterEdge->data(99).toString()=="edge-survived");
 check("reflow_grip_reused",afterGrip&&afterGrip->data(99).toString()=="grip-survived");


 QPointer<QSpinBox> amountIdentity=amount;
 if(amount){amount->setValue(7);QMetaObject::invokeMethod(amount,"editingFinished");}wait(300);
 auto*data=obs_source_get_settings(dynamic);check("group_setting",obs_data_get_int(data,"amount")==7);obs_data_release(data);
 check("integer_edit_identity",amountIdentity&&amountIdentity==findFor(dynamic,"property-amount")&&amountIdentity->value()==7);

 auto*mode=qobject_cast<QComboBox*>(findFor(dynamic,"property-mode"));
 auto*modeLabel=qobject_cast<QLabel*>(findFor(dynamic,"label-mode"));
 check("compact_mode_row",mode&&modeLabel&&modeLabel->geometry().right()<mode->geometry().left()&&std::abs(modeLabel->geometry().center().y()-mode->geometry().center().y())<5);
 auto*longLabel=qobject_cast<QLabel*>(findFor(dynamic,"label-long_slider"));
 auto*longSlider=qobject_cast<QSlider*>(findFor(dynamic,"slider-long_slider"));
 auto*longSpin=qobject_cast<QSpinBox*>(findFor(dynamic,"property-long_slider"));
 check("long_slider_stacked",longLabel&&longSlider&&longSpin&&longLabel->buddy()==longSpin&&
  longLabel->geometry().bottom()<longSlider->geometry().top()&&longSlider->width()>=80&&
  longSpin->width()>=longSpin->minimumSizeHint().width()&&longSlider->geometry().right()<longSpin->geometry().left());

 QPointer<QComboBox> modeIdentity=mode;
 if(mode){mode->setCurrentIndex(1);QMetaObject::invokeMethod(mode,"activated",Q_ARG(int,1));}wait(300);
 data=obs_source_get_settings(dynamic);check("list_setting",QString::fromUtf8(obs_data_get_string(data,"mode"))=="b");obs_data_release(data);
 check("list_edit_identity",modeIdentity&&modeIdentity==findFor(dynamic,"property-mode"));
 QPointer<QCheckBox> ordinary=qobject_cast<QCheckBox*>(findFor(dynamic,"property-ordinary"));
 QPointer<QLineEdit> single=qobject_cast<QLineEdit*>(findFor(dynamic,"property-single"));
 if(ordinary)ordinary->click();wait(300);
 if(single){single->setText("Second");QMetaObject::invokeMethod(single,"editingFinished");}wait(300);
 data=obs_source_get_settings(dynamic);
 check("bool_text_edit_identity",ordinary&&ordinary==findFor(dynamic,"property-ordinary")&&single&&single==findFor(dynamic,"property-single")&&obs_data_get_bool(data,"ordinary")&&QString::fromUtf8(obs_data_get_string(data,"single"))=="Second");
 obs_data_release(data);
 // A dialog opened after an in-place edit gets the new revision; an
 // external mutation after opening must still invalidate that dialog.
 auto *staleSwatch=qobject_cast<QPushButton*>(findFor(dynamic,"property-tint"));
 if(staleSwatch)staleSwatch->click();wait(100);
 QPointer<QColorDialog> stalePicker;
 for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QColorDialog*>(w);c&&c->isVisible())stalePicker=c;
 data=obs_source_get_settings(dynamic);obs_data_set_int(data,"amount",8);obs_source_update(dynamic,data);obs_data_release(data);
 wait(950);
 const bool hadStalePicker=bool(stalePicker);
 if(stalePicker){stalePicker->setCurrentColor(QColor(255,0,0,255));stalePicker->accept();}wait(300);
 data=obs_source_get_settings(dynamic);
 check("stale_modal_refused",hadStalePicker&&obs_data_get_int(data,"tint")==0x80402010&&obs_data_get_int(data,"amount")==8);
 obs_data_release(data);

 // Stale settings edit and undo must not overwrite another editor.
 auto*stale=qobject_cast<QDoubleSpinBox*>(find("property-gamma"));
 auto*external=obs_source_get_settings(a);obs_data_set_double(external,"gamma",.81);obs_source_update(a,external);obs_data_release(external);
 if(stale){stale->setValue(.12);QMetaObject::invokeMethod(stale,"editingFinished");}
 wait(300);check("stale_setting_refused",std::abs(gamma(a)-.81)<.001);
 // A real canvas gets substantially more room in graph mode.
 check("graph_focus_space",v&&v->height()>180);
 auto*direction=graphAction(d,"aftermarket-filter-graph-direction");
 if(direction)direction->trigger();wait(250);
 check("horizontal_layout",v&&direction&&v->sceneRect().width()>1000);
 d->setFloating(true);d->resize(1100,700);wait(300);
 auto *toolbar=d->findChild<QScrollArea*>("aftermarket-graph-toolbar-scroll");
 auto *toolbarToggle=d->findChild<QPushButton*>("aftermarket-inspect-filter-graph-toggle");
 auto *viewButton=d->findChild<QToolButton*>("aftermarket-filter-graph-view");
 auto *toolbarSeparator=d->findChild<QWidget*>("aftermarket-filter-graph-separator");
 auto *zoomInButton=d->findChild<QPushButton*>("aftermarket-filter-graph-zoom-in");
 auto *fitAllButton=d->findChild<QPushButton*>("aftermarket-filter-graph-fit-all");
 check("toolbar_grouped",toolbarSeparator&&toolbarSeparator->isVisible()&&zoomInButton&&fitAllButton&&
   toolbarSeparator->mapToGlobal(QPoint(0,0)).x()>zoomInButton->mapToGlobal(zoomInButton->rect().topRight()).x()&&
   toolbarSeparator->mapToGlobal(QPoint(0,0)).x()<fitAllButton->mapToGlobal(QPoint(0,0)).x());
 auto checkToolbar=[&]{
  if(!toolbar||!toolbarToggle||!toolbar->widget()->isAncestorOf(toolbarToggle))return false;
  if(!viewButton||!viewButton->isVisible()||!viewButton->menu())return false;
  auto buttons=toolbar->widget()->findChildren<QPushButton*>();
  if(buttons.size()>5)return false;
  const int y=toolbarToggle->mapToGlobal(toolbarToggle->rect().center()).y();
  for(auto *b:buttons)if(b->width()!=b->height()||b->height()<24||qAbs(b->mapToGlobal(b->rect().center()).y()-y)>1)return false;
  return true;
 };
 bool wideRow=checkToolbar();
 d->resize(420,700);wait(300);
 const bool narrowRow=checkToolbar();
 bool viewMenu=viewButton&&viewButton->menu();
 for(const auto *name:{"fit-node","focus","direction","free","tidy","reset","overview","map","reload"})
  viewMenu&=graphAction(d,QString("aftermarket-filter-graph-")+name)&&
   !graphAction(d,QString("aftermarket-filter-graph-")+name)->text().isEmpty();
 check("toolbar_view_menu",viewMenu);
 bool lastVisible=toolbar&&toolbarToggle&&toolbar->viewport()->rect().contains(toolbarToggle->mapTo(toolbar->viewport(),toolbarToggle->rect().center()));
 blog(LOG_INFO,"GRAPH_TOOLBAR_DOCK width=%d wide=%d narrow=%d last=%d",d->width(),wideRow,narrowRow,lastVisible);
 check("toolbar_single_row_overflow",wideRow&&narrowRow&&lastVisible);
 if(toolbar)toolbar->horizontalScrollBar()->setValue(0);
 d->resize(1100,700);wait(300);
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
 bool lit=false,dimmed=false,typed=false;
 bool wired=wire("am-out:"+uid(last),"am-in:"+uid(first),[&]{
  auto*valid=port("am-in:"+uid(first)),*bad=port("am-out:"+uid(first)),*self=port("am-in:"+uid(last));
  lit=valid&&valid->opacity()>.9;
  dimmed=bad&&self&&bad->opacity()<.6&&self->opacity()<.6;
  typed=valid&&valid->data(1).toUInt()==OBS_SOURCE_VIDEO&&!port("am-out:@source:audio");
 });wait(350);
 check("wire_compatible_highlight",wired&&lit);
 check("wire_incompatible_dim",wired&&dimmed);
 check("wire_video_type",typed);
 bool restored=true;for(auto*item:v->scene()->items())if(item->data(0).toString().startsWith("am-in:")||item->data(0).toString().startsWith("am-out:"))restored&=item->opacity()>.9;
 check("wire_highlight_reset",restored);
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
 QPointer<QPushButton> tintIdentity=swatch;
 QPointer<QWidget> modalNeighbor=findFor(dynamic,"property-amount");

 if(swatch)swatch->click();wait(100);
 QColorDialog*picker=nullptr;for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QColorDialog*>(w);c&&c->isVisible())picker=c;
 check("color_picker",picker&&picker->testOption(QColorDialog::ShowAlphaChannel));
 if(picker){picker->setCurrentColor(QColor(17,34,51,68));picker->accept();}wait(300);
 data=obs_source_get_settings(dynamic);check("color_native_abgr",obs_data_get_int(data,"tint")==0x44332211);obs_data_release(data);
 check("color_button_identity",tintIdentity&&tintIdentity==findFor(dynamic,"property-tint")&&tintIdentity->text()=="#44112233"&&!tintIdentity->icon().isNull()&&modalNeighbor&&modalNeighbor==findFor(dynamic,"property-amount"));
 bool undone=picker&&history(m,true);data=obs_source_get_settings(dynamic);check("color_undo",undone&&obs_data_get_int(data,"tint")==0x80402010);obs_data_release(data);
 wait(950);
 swatch=qobject_cast<QPushButton*>(findFor(dynamic,"property-tint"));if(swatch)swatch->click();wait(100);
 QColorDialog*cancel=nullptr;for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QColorDialog*>(w);c&&c->isVisible())cancel=c;
 check("color_reopen_after_undo",cancel&&cancel->currentColor()==QColor(16,32,64,128)&&tintIdentity&&tintIdentity==swatch&&tintIdentity->text()=="#80102040");
 if(cancel){cancel->setCurrentColor(QColor(255,0,0,0));cancel->reject();}wait(250);
 data=obs_source_get_settings(dynamic);check("color_cancel",cancel&&obs_data_get_int(data,"tint")==0x80402010);obs_data_release(data);

 auto*caption=qobject_cast<QPushButton*>(findFor(dynamic,"property-caption"));
 QPointer<QPushButton> captionIdentity=caption;
 if(caption)caption->click();wait(100);
 QInputDialog*textDialog=nullptr;for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QInputDialog*>(w);c&&c->isVisible())textDialog=c;
 check("multiline_editor",textDialog&&textDialog->findChild<QPlainTextEdit*>()&&!findFor(dynamic,"property-password"));
 QTextDocument labelText;
 if(textDialog)labelText.setHtml(textDialog->labelText());
 check("multiline_label",textDialog&&Qt::mightBeRichText(textDialog->labelText())&&labelText.toPlainText()=="A & B <1>");

 if(textDialog){textDialog->setTextValue("First line\nSecond line");textDialog->accept();}wait(300);
 data=obs_source_get_settings(dynamic);check("multiline_native",QString::fromUtf8(obs_data_get_string(data,"caption"))=="First line\nSecond line");obs_data_release(data);
 check("multiline_button_identity",captionIdentity&&captionIdentity==findFor(dynamic,"property-caption")&&captionIdentity->text()=="First line Second line");
 if(captionIdentity&&captionIdentity==findFor(dynamic,"property-caption"))captionIdentity->click();wait(100);
 QInputDialog *reopenedText=nullptr;
 for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QInputDialog*>(w);c&&c->isVisible())reopenedText=c;
 check("multiline_reopen_latest",reopenedText&&reopenedText->textValue()=="First line\nSecond line");
 if(reopenedText)reopenedText->reject();wait(100);
 bool textUndo=textDialog&&history(m,true);data=obs_source_get_settings(dynamic);
 check("multiline_undo",textUndo&&QString::fromUtf8(obs_data_get_string(data,"caption"))=="Initial");obs_data_release(data);wait(950);
 const QString root=QString::fromUtf8(qgetenv("PRESET_ROOT"));
 const QString dirPath=root+"/fixture-directory";QDir().mkpath(dirPath);
 const QString filePath=root+"/fixture.txt";{QFile f(filePath);if(f.open(QIODevice::WriteOnly))f.write("fixture");}
 auto openPath=[&](const char*key){
  if(auto*b=qobject_cast<QPushButton*>(findFor(dynamic,key)))b->click();
  wait(150);for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QFileDialog*>(w);c&&c->isVisible())return c;
  return static_cast<QFileDialog*>(nullptr);
 };
 auto readString=[&](const char*key){auto*d=obs_source_get_settings(dynamic);QString v=QString::fromUtf8(obs_data_get_string(d,key));obs_data_release(d);return v;};
 QPointer<QPushButton> fileIdentity=qobject_cast<QPushButton*>(findFor(dynamic,"property-file"));
 auto*fileDialog=openPath("property-file");
 check("file_picker",fileDialog&&fileDialog->fileMode()==QFileDialog::ExistingFile&&fileDialog->nameFilters().contains("Text (*.txt)"));
 if(fileDialog){
  QPointer<QFileDialog> guard(fileDialog);
  fileDialog->setDirectory(root);wait(350);fileDialog->selectFile("fixture.txt");
  if(auto*edit=fileDialog->findChild<QLineEdit*>("fileNameEdit"))edit->setText(filePath);
  wait(100);QMetaObject::invokeMethod(fileDialog,"accept");wait(250);
  if(guard&&guard->isVisible())guard->reject();
 }wait(350);
 check("file_setting",readString("file")==filePath);
 check("file_button_identity",fileIdentity&&fileIdentity==findFor(dynamic,"property-file")&&fileIdentity->text()=="fixture.txt");

 check("file_undo",fileDialog&&history(m,true)&&readString("file").isEmpty());wait(950);
 QPointer<QPushButton> dirIdentity=qobject_cast<QPushButton*>(findFor(dynamic,"property-directory"));
 auto*dirDialog=openPath("property-directory");
 check("directory_picker",dirDialog&&dirDialog->fileMode()==QFileDialog::Directory);
 if(dirDialog){
  QPointer<QFileDialog> guard(dirDialog);
  if(auto*edit=dirDialog->findChild<QLineEdit*>("fileNameEdit"))edit->setText("fixture-directory");
  wait(100);QMetaObject::invokeMethod(dirDialog,"accept");wait(250);
  if(guard&&guard->isVisible())guard->reject();
 }wait(350);
 check("directory_setting",readString("directory")==dirPath);wait(950);
 check("directory_button_identity",dirIdentity&&dirIdentity==findFor(dynamic,"property-directory")&&dirIdentity->text()=="fixture-directory");
 dirDialog=openPath("property-directory");if(dirDialog)dirDialog->reject();wait(200);
 check("directory_cancel",dirDialog&&readString("directory")==dirPath);
 QPointer<QPushButton> fontIdentity=qobject_cast<QPushButton*>(findFor(dynamic,"property-font"));
 if(auto*b=qobject_cast<QPushButton*>(findFor(dynamic,"property-font")))b->click();wait(150);
 QFontDialog*fontDialog=nullptr;for(auto*w:QApplication::topLevelWidgets())if(auto*c=qobject_cast<QFontDialog*>(w);c&&c->isVisible())fontDialog=c;
 check("font_picker",fontDialog!=nullptr);
 if(fontDialog){QFont chosen("DejaVu Sans",18);chosen.setBold(true);fontDialog->setCurrentFont(chosen);fontDialog->accept();}wait(350);
 data=obs_source_get_settings(dynamic);auto*font=obs_data_get_obj(data,"font");
 check("font_native",font&&obs_data_get_int(font,"size")==18&&(obs_data_get_int(font,"flags")&OBS_FONT_BOLD)&&QString::fromUtf8(obs_data_get_string(font,"face")).contains("DejaVu"));
 obs_data_release(font);obs_data_release(data);
 check("font_button_identity",fontIdentity&&fontIdentity==findFor(dynamic,"property-font")&&fontIdentity->text().contains("DejaVu")&&fontIdentity->text().endsWith(" 18")&&modalNeighbor&&modalNeighbor==findFor(dynamic,"property-amount"));
 bool fontUndo=fontDialog&&history(m,true);data=obs_source_get_settings(dynamic);
 check("font_undo",fontUndo&&!obs_data_has_user_value(data,"font"));obs_data_release(data);wait(950);
 // Free placement changes geometry, never OBS processing order.
 auto*free=graphAction(d,"aftermarket-filter-graph-free");
 auto*reset=graphAction(d,"aftermarket-filter-graph-reset");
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
 if(free)free->trigger();wait(200);
 QPointF original=position(first);int nativeBefore=obs_source_filter_get_index(s,first);
 bool moved=free&&relocate(first,QPointF(30,85));wait(350);
 QPointF placed=position(first);
 check("free_move",moved&&QLineF(original,placed).length()>60);
 check("free_native_unchanged",moved&&obs_source_filter_get_index(s,first)==nativeBefore);
 if(t)t->click();wait(150);if(t)t->click();wait(350);
 check("free_reopen",moved&&QLineF(placed,position(first)).length()<2);
 if(direction)direction->trigger();wait(250);if(direction)direction->trigger();wait(250);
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
 auto*focusNode=graphAction(d,"aftermarket-filter-graph-focus");
 if(fitAll)fitAll->click();wait(200);
 bool fits=v&&fitAll&&v->viewport()->rect().adjusted(-2,-2,2,2).contains(v->mapFromScene(v->sceneRect()).boundingRect());
 check("fit_all",fits);
 auto*chosen=qobject_cast<QPushButton*>(findFor(first,"select"));
 if(chosen)chosen->click();
 if(focusNode)focusNode->trigger();wait(200);
 const auto focusedPoint=v->mapFromScene(position(first));
 blog(LOG_INFO,"GRAPH_FOCUS viewport=%dx%d grip=%d,%d scale=%f",v->viewport()->width(),v->viewport()->height(),focusedPoint.x(),focusedPoint.y(),v->transform().m11());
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
 if(auto*fit=graphAction(d,"aftermarket-filter-graph-fit-node"))fit->trigger();wait(150);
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
 auto*tidy=graphAction(d,"aftermarket-filter-graph-tidy");
 if(tidy)tidy->trigger();wait(350);
 check("tidy_overlap",overlapWire&&overlapped&&tidy&&!rectFor(first).intersects(rectFor(last)));
 check("tidy_pinned",tidy&&QLineF(placed,position(first)).length()<2&&obs_source_filter_get_index(s,last)==prior);
 check("tidy_persisted",tidy&&persisted().contains(uid(last)));
 if(overlapWire)history(m,true);wait(950);

 if(v)v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->minimum());
 // Capture the actual non-linear layout before resetting it.
 if(v)v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/graph-free.png");

 // Reset returns geometry to the native order without editing it.
 if(reset)reset->trigger();wait(300);
 check("free_reset",moved&&reset&&QLineF(original,position(first)).length()<2&&obs_source_filter_get_index(s,first)==nativeBefore);
 check("free_reset_persisted",persisted().isEmpty());
 if(free&&free->isChecked())free->trigger();wait(200);
 // At overview scale embedded controls are protected: double-click to focus a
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
 check("overview_controls_protected",overviewSafe);
 check("overview_doubleclick_focus",overviewFocus);
 d->resize(1100,700);wait(250);
 if(auto*fit=graphAction(d,"aftermarket-filter-graph-fit-node"))fit->trigger();wait(150);

 if(v){v->horizontalScrollBar()->setValue(v->horizontalScrollBar()->maximum()/2);v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/graph-horizontal.png");}
 // Use an actual async-capable input with sync and async filters.
 obs_source_info inputInfo{};inputInfo.id="am_graph_async_input";inputInfo.type=OBS_SOURCE_TYPE_INPUT;inputInfo.output_flags=OBS_SOURCE_ASYNC_VIDEO|OBS_SOURCE_AUDIO;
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
 obs_source_info audioInfo=info;audioInfo.id="am_graph_audio_filter";audioInfo.output_flags=OBS_SOURCE_AUDIO;
 audioInfo.filter_audio=[](void*,obs_audio_data*d){return d;};obs_register_source(&audioInfo);
 auto*audio=obs_source_create_private(audioInfo.id,"Audio only",nullptr);obs_source_filter_add(mixed,audio);wait(950);
 auto*audioPort=port("am-out:"+uid(audio)),*sourceAudio=port("am-out:@source:audio");
 check("dynamic_audio_ports",audioPort&&audioPort->data(1).toUInt()==OBS_SOURCE_AUDIO&&sourceAudio&&sourceAudio->data(1).toUInt()==OBS_SOURCE_AUDIO&&port("am-in:@output:audio"));
 auto*audioSocket=qgraphicsitem_cast<QGraphicsEllipseItem*>(port("am-out:"+uid(audio)));
 auto*videoSocket=qgraphicsitem_cast<QGraphicsEllipseItem*>(port("am-out:"+uid(sync)));
 check("typed_socket_color",audioSocket&&videoSocket&&audioSocket->brush().color()!=videoSocket->brush().color()&&audioSocket->rect().width()>=12&&videoSocket->rect().width()>=12);

 // Different media types must not be connectable even when the category matches.
 int audioBefore=obs_source_filter_get_index(mixed,audio),videoBefore=obs_source_filter_get_index(mixed,sync);
 if(v){
  auto*a=port("am-out:"+uid(audio)),*b=port("am-in:"+uid(sync));
  if(a&&b)v->centerOn((a->sceneBoundingRect().center()+b->sceneBoundingRect().center())/2);
 }
 bool mediaDim=false;
 bool mediaWire=wire("am-out:"+uid(audio),"am-in:"+uid(sync),[&]{auto*p=port("am-in:"+uid(sync));mediaDim=p&&p->opacity()<.6;});
 wait(350);
 check("wire_media_refused",mediaWire&&mediaDim&&obs_source_filter_get_index(mixed,audio)==audioBefore&&obs_source_filter_get_index(mixed,sync)==videoBefore);
 auto removedId=uid(audio);obs_source_filter_remove(mixed,audio);obs_source_release(audio);wait(950);
 check("dynamic_audio_removed",!port("am-out:"+removedId)); // source-owned port remains, removed node must disappear

 obs_sceneitem_select(item2,false);obs_sceneitem_select(i,true);
 obs_sceneitem_remove(item2);obs_source_remove(mixed);obs_source_release(sync);obs_source_release(async);obs_source_release(mixed);wait(950);
 if(direction)direction->trigger();wait(250);
 check("vertical_layout",v&&v->sceneRect().width()<400);
 QPointer<QWidget> removeNeighbor=findFor(a,"property-gamma"),removedControl=findFor(dynamic,"select");
 const bool hadRemoved=bool(removedControl);
 obs_source_filter_remove(s,dynamic);obs_source_release(dynamic);wait(950);
 check("chain_remove_identity",hadRemoved&&!removedControl&&removeNeighbor&&removeNeighbor==findFor(a,"property-gamma"));
 check("external_remove",v&&v->sceneRect().height()>0);
 if(v)v->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/graph.png");
 if(t)t->click();wait(150);
 check("list_restored",v&&!v->isVisible());
 obs_source_remove(s);obs_source_release(a);obs_source_release(b);obs_source_release(s);m->close();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(3500,qApp,run);}
bool obs_module_load(){
 const QString root=QString::fromUtf8(qgetenv("PRESET_ROOT"));
 if(!root.startsWith("/tmp/am-filter-graph.")||qgetenv("HOME")!=(root+"/home").toUtf8()||
    qgetenv("XDG_CONFIG_HOME")!=(root+"/home/.config").toUtf8()||qgetenv("DISPLAY")==":0"){
  blog(LOG_ERROR,"Filter graph probe refused non-isolated profile");return false;
 }
 obs_frontend_add_event_callback(event,nullptr);return true;
}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
