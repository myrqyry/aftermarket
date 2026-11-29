#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QToolBar>
#include <QToolButton>
#include <QAbstractButton>
#include <QMenu>
#include <QTimer>
#include <QTest>
#include <QStackedWidget>
#include <QDialog>
#include <QPointer>
#include <QLabel>
OBS_DECLARE_MODULE()
static void check(const char*n,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"FOOTCHECK %s=%d",n,ok);}
static const char *name(void*){return "Footer fixture audio";}
static void *create(obs_data_t*,obs_source_t*s){return s;}
static void destroy(void*){}
static void run(){
 auto*main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*dock=main->findChild<QDockWidget*>("mixerDock");
 if(!dock){check("dock",false);main->close();return;}
 auto *sceneSource=obs_frontend_get_current_scene();
 auto *scene=sceneSource?obs_scene_from_source(sceneSource):nullptr;
 if(scene){
  for(const char *label:{"Voice","Media","Music"}){
   auto *source=obs_source_create("am_footer_fixture_audio",label,nullptr,nullptr);
   if(source){obs_scene_add(scene,source);obs_source_release(source);}
  }
 }
 if(sceneSource)obs_source_release(sceneSource);
 dock->show();dock->raise();main->resizeDocks({dock},{280},Qt::Horizontal);QTest::qWait(1200);
 auto *stack=dock->findChild<QStackedWidget*>("aftermarket-dock-pages");
 auto *row=dock->findChild<QWidget*>("aftermarket-audiobus-controls");
 auto *native=stack?stack->widget(0):nullptr;
 if(native)for(auto*bar:native->findChildren<QToolBar*>()){
  blog(LOG_INFO,"FOOTDETAIL toolbar %s parent=%s visible=%d",qPrintable(bar->objectName()),qPrintable(bar->parentWidget()->metaObject()->className()),bar->isVisible());
  for(auto*b:bar->findChildren<QAbstractButton*>(QString(),Qt::FindDirectChildrenOnly))
   blog(LOG_INFO,"FOOTDETAIL button class=%s id=%s text=%s tooltip=%s visible=%d",b->metaObject()->className(),qPrintable(b->objectName()),qPrintable(b->text()),qPrintable(b->toolTip()),b->isVisible());
  for(auto*a:bar->actions())blog(LOG_INFO,"FOOTDETAIL action %s %s",qPrintable(a->objectName()),qPrintable(a->text()));
 }
 if(native)for(auto*m:native->findChildren<QMenu*>()){
 blog(LOG_INFO,"FOOTDETAIL menu %s parent=%s title=%s actions=%d",qPrintable(m->objectName()),m->parent()->metaObject()->className(),qPrintable(m->title()),int(m->actions().size()));
 for(auto*a:m->actions())blog(LOG_INFO,"FOOTDETAIL native action %s %s",qPrintable(a->objectName()),qPrintable(a->text()));
 for(auto*b:m->findChildren<QAbstractButton*>())blog(LOG_INFO,"FOOTDETAIL native control %s %s",qPrintable(b->objectName()),qPrintable(b->text()));
 }
 check("footer_controls",row&&row->findChild<QToolButton*>("aftermarket-mixer-layout")&&row->findChild<QToolButton*>("aftermarket-mixer-advanced"));
 bool hidden=true;if(native)for(auto*bar:native->findChildren<QToolBar*>())hidden&=!bar->isVisible();
 check("no_upper_toolbar",native&&hidden);
 auto *layout=row?row->findChild<QToolButton*>("aftermarket-mixer-layout"):nullptr;
 auto *advanced=row?row->findChild<QToolButton*>("aftermarket-mixer-advanced"):nullptr;
 auto *fallback=row?row->findChild<QToolButton*>("aftermarket-mixer-footer-more"):nullptr;
 auto *header=dock->findChild<QToolButton*>("aftermarket-mixer-more",Qt::FindDirectChildrenOnly);
 auto *generic=dock->findChild<QToolButton*>("aftermarket-dock-more",Qt::FindDirectChildrenOnly);
 check("native_action_identity",layout&&advanced&&layout->defaultAction()&&advanced->defaultAction()&&layout->defaultAction()->objectName()=="actionMixerToolbarToggleLayout"&&advanced->defaultAction()->objectName()=="actionMixerToolbarAdvAudio");
 bool themed=layout&&advanced&&native;
 if(themed){
   for(auto *proxy:{layout,advanced}){
     QToolButton *original=nullptr;
     for(auto *bar:native->findChildren<QToolBar*>())
       for(auto *b:bar->findChildren<QToolButton*>(QString(),Qt::FindDirectChildrenOnly))
         if(b->defaultAction()&&b->defaultAction()==proxy->defaultAction())original=b;
     const auto expected=original?original->property("class"):QVariant();
     themed&=original&&expected.isValid()&&proxy->property("class")==expected;
     blog(LOG_INFO,"FOOTDETAIL theme class %s proxy=%s native=%s",qPrintable(proxy->objectName()),qPrintable(proxy->property("class").toString()),qPrintable(expected.toString()));
   }
 }
 check("native_theme_classes",themed);
 auto *active=header&&header->isVisible()?header:generic;
 check("header_options",active&&active->isVisible()&&header&&active->menu()==header->menu()&&fallback&&fallback->isHidden());
 if(active&&active->menu()){
   auto *menu=active->menu();menu->popup(active->mapToGlobal(QPoint(0,active->height())));QTest::qWait(100);
   QAction *options=nullptr;bool hiddenAction=false;
   for(auto*a:menu->actions()){
     if(a->objectName()=="aftermarket-native-mixer-options")options=a;
     hiddenAction|=a->text().contains("hidden",Qt::CaseInsensitive);
   }
   if(options)QTest::mouseClick(menu,Qt::LeftButton,Qt::NoModifier,menu->actionGeometry(options).center());
   QTest::qWait(150);
   auto *original=qobject_cast<QMenu*>(QApplication::activePopupWidget());
   bool nativeControls=false;
   blog(LOG_INFO,"FOOTDETAIL options entry=%d popup=%s parent=%s original=%d",bool(options),original?original->metaObject()->className():"none",original&&original->parent()?original->parent()->metaObject()->className():"none",original&&original!=menu);
   if(original&&original!=menu&&native&&native->findChildren<QMenu*>().contains(original))
      for(auto*b:original->findChildren<QAbstractButton*>())
        nativeControls|=b->text()=="Show hidden sources";
   check("native_options_reachable",hiddenAction&&options&&nativeControls);
   if(original)original->hide();menu->hide();
 }else check("native_options_reachable",false);
 auto *h=dock->findChild<QWidget*>("hVolumeWidgets");
 auto *v=dock->findChild<QWidget*>("vVolumeWidgets");
 bool populated=false;
 if(native)for(auto*w:native->findChildren<QWidget*>())populated|=w->inherits("VolumeControl")||w->inherits("VolControl");
 check("populated_fixture",populated&&h&&v);
 const bool wasHorizontal=h&&h->isVisible();
 if(layout)QTest::mouseClick(layout,Qt::LeftButton);
 QTest::qWait(250);
 check("native_layout_click",h&&v&&h->isVisible()!=wasHorizontal);
 if(layout)QTest::mouseClick(layout,Qt::LeftButton);
 QTest::qWait(250);
 if(advanced)QTest::mouseClick(advanced,Qt::LeftButton);
 QTest::qWait(250);
 QPointer<QDialog> adv;
 for(auto*w:QApplication::topLevelWidgets())if(w->isVisible()){
  blog(LOG_INFO,"FOOTDETAIL window class=%s title=%s",w->metaObject()->className(),qPrintable(w->windowTitle()));
  if(w->inherits("OBSAdvAudio")||w->windowTitle().contains("Advanced Audio Properties",Qt::CaseInsensitive))adv=qobject_cast<QDialog*>(w);
 }
 check("advanced_properties_click",bool(adv));
 if(adv)adv->close();
 QTest::qWait(150);
 if(row)row->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/footer.png");
 dock->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/mixer.png");
 dock->setFloating(true);QTest::qWait(250);
 bool hiddenFloating=bool(native);if(native)for(auto*bar:native->findChildren<QToolBar*>())hiddenFloating&=!bar->isVisible();
 blog(LOG_INFO,"FOOTDETAIL floating=%d dock=%d row=%d fallback=%d hidden=%d header=%d generic=%d",dock->isFloating(),dock->isVisible(),row&&row->isVisible(),fallback&&fallback->isVisible(),hiddenFloating,header&&header->isVisible(),generic&&generic->isVisible());
 check("floating_single_row",fallback&&fallback->isVisible()&&hiddenFloating);
 main->close();
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1500,qApp,run);}
bool obs_module_load(){obs_source_info info={};info.id="am_footer_fixture_audio";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;info.get_name=name;info.create=create;info.destroy=destroy;obs_register_source(&info);obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
