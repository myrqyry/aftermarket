#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QToolButton>
#include <QMenu>
#include <QTimer>
#include <QCursor>
#include <QImage>
#include <QPointer>
#include <QDialog>
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
OBS_DECLARE_MODULE()
static const char *fixtureName(void*){return "Hover fixture audio";}
static void *fixtureCreate(obs_data_t*,obs_source_t*s){return s;}
static void fixtureDestroy(void*){}
static QMainWindow *mainWindow;
static QPointer<QDockWidget> dock;
static QPointer<QToolButton> button;
static QImage idle,hovered;
static QRect geometry;
static QString title;
static int stage=0;
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"HOVERCHECK %s=%d",key,ok);}
static QImage pixels(){return dock&&button?dock->grab(button->geometry()).toImage():QImage{};}
// System-installed third-party plugins may open their own update window
// despite OBS --no-updater. Dismiss only that unrelated dialog in this
// disposable host; do not modify the user's installed plugin or settings.
static bool dismissPluginUpdate(){
 for(auto *w:QApplication::topLevelWidgets())
   if(w->isVisible()&&w->objectName()=="PluginUpdate"&&QString(w->metaObject()->className())=="PluginUpdate"){
     if(auto *dialog=qobject_cast<QDialog*>(w))dialog->reject();else w->close();
     blog(LOG_INFO,"HOVERDETAIL dismissed unrelated PluginUpdate dialog");
     return true;
   }
 return false;
}
static void clickPointer(){
 auto *display=XOpenDisplay(nullptr);if(!display)return;
 XTestFakeButtonEvent(display,1,True,CurrentTime);
 XTestFakeButtonEvent(display,1,False,CurrentTime);
 XFlush(display);XCloseDisplay(display);
}
static void next(){
 if(dismissPluginUpdate()){
    QTimer::singleShot(300,qApp,next);return;
 }
 if(!dock||!button){check("missing_dock_button",false);mainWindow->close();return;}
 const QByteArray prefix=dock->objectName().toUtf8()+"_";
 auto verify=[&](const char *key,bool ok){check((prefix+key).constData(),ok);};
 switch(stage++){
 case 0:
   button->clearFocus();
   QCursor::setPos(dock->mapToGlobal(QPoint(10,dock->widget()->geometry().top()+20)));
   break;
 case 1:
   idle=pixels();geometry=button->geometry();title=dock->windowTitle();
   QCursor::setPos(dock->mapToGlobal(QPoint(10,geometry.center().y())));
   break;
 case 2:
   hovered=pixels();
   dock->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/"+dock->objectName()+"-hover.png");
   verify("header_hover",!idle.isNull()&&hovered!=idle);
   verify("stable_title_geometry",button->geometry()==geometry&&dock->windowTitle()==title&&button->isVisible());
   QCursor::setPos(button->mapToGlobal(button->rect().center()));
   break;
 case 3:
   verify("button_hover",QApplication::widgetAt(QCursor::pos())==button&&button->underMouse()&&pixels()!=idle);
   clickPointer();
   break;
 case 4:
   verify("pointer_click_opens",button->menu()->isVisible());
   button->menu()->hide();
   button->clearFocus();
   QCursor::setPos(dock->mapToGlobal(QPoint(10,dock->widget()->geometry().top()+20)));
   break;
 case 5:
   verify("body_hides",pixels()==idle);
   button->menu()->popup(button->mapToGlobal(QPoint(0,button->height())));
   break;
 case 6:
   verify("open_menu_reveals",button->menu()->isVisible()&&pixels()!=idle);
   button->menu()->hide();
   QCursor::setPos(dock->mapToGlobal(QPoint(10,dock->widget()->geometry().top()+25)));
   break;
 case 7:
   verify("closed_menu_hides",pixels()==idle);
   button->setFocus(Qt::TabFocusReason);
   break;
 case 8:
   verify("keyboard_reveals",button->hasFocus()&&pixels()!=idle);
   button->clearFocus();
   if(dock->objectName()=="sourcesDock"){
     dock=mainWindow->findChild<QDockWidget*>("mixerDock");
     button=dock?dock->findChild<QToolButton*>("aftermarket-mixer-more",Qt::FindDirectChildrenOnly):nullptr;
     // OBS may expose the generic header overflow when the specialized
     // one is unavailable at this dock geometry. Test the actual visible
     // control, not a hidden accessory; the specialized path has its own
     // dock-title-icons fixture.
     if(!button||!button->isVisible())
       button=dock?dock->findChild<QToolButton*>("aftermarket-dock-more",Qt::FindDirectChildrenOnly):nullptr;
     check("mixer_visible_overflow",button&&button->isVisible()&&button->menu());
     blog(LOG_INFO,"HOVERDETAIL mixer overflow=%s",button?qPrintable(button->objectName()):"missing");
     if(!button){mainWindow->close();return;}
     stage=0;
   }else{mainWindow->close();return;}
   break;
 }
 QTimer::singleShot(250,qApp,next);
}
static void start(){
 if(!qEnvironmentVariableIsEmpty("HOVER_THEME_FILE"))check("soft_touch_theme_loaded",qApp->styleSheet().contains("/* colorway-soft-touch-v1:"));
 mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 mainWindow->resize(1400,820);mainWindow->move(40,40);
 auto *sceneSource=obs_frontend_get_current_scene();
 auto *scene=sceneSource?obs_scene_from_source(sceneSource):nullptr;
 if(scene){
   auto *source=obs_source_create("am_hover_fixture_audio","Hover fixture",nullptr,nullptr);
   if(source){obs_scene_add(scene,source);obs_source_release(source);}
 }
 if(sceneSource)obs_source_release(sceneSource);
 if(auto *mixer=mainWindow->findChild<QDockWidget*>("mixerDock")){
   mixer->show();mixer->raise();mainWindow->resizeDocks({mixer},{350},Qt::Horizontal);
 }

 dock=mainWindow->findChild<QDockWidget*>("sourcesDock");
 if(dock){dock->show();dock->raise();button=dock->findChild<QToolButton*>("aftermarket-dock-more",Qt::FindDirectChildrenOnly);}
 check("sources_native",dock&&button&&button->isVisible()&&button->menu());
 if(!dock||!button){mainWindow->close();return;}
 next();
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1800,qApp,start);}
bool obs_module_load(){obs_source_info info={};info.id="am_hover_fixture_audio";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;info.get_name=fixtureName;info.create=fixtureCreate;info.destroy=fixtureDestroy;obs_register_source(&info);obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
