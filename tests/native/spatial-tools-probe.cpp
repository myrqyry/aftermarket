#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QToolButton>
#include <QLabel>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QTimer>
#include <QAction>
#include <QImage>
OBS_DECLARE_MODULE()
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"SPATIALCHECK %s=%d",name,ok);}
static void mouse(QWidget *w,QEvent::Type type,QPointF p){
    QMouseEvent event(type,p,w->mapToGlobal(p.toPoint()),type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(w,&event);
}
static void probe(){
    auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    auto *preview=main->findChild<QWidget*>("preview");
    auto *region=main->findChild<QToolButton*>("aftermarket-spatial-region");
    auto *edit=main->findChild<QToolButton*>("aftermarket-spatial-edit");
    auto *arrow=main->findChild<QToolButton*>("aftermarket-spatial-arrow");
    auto *undo=main->findChild<QToolButton*>("aftermarket-spatial-undo");
    auto *toggle=main->findChild<QAction*>("toggleContextBar");
    check("tools",preview&&region&&edit&&arrow&&undo&&toggle&&edit->isChecked());
    if(!preview||!region||!edit||!arrow||!undo||!toggle){main->close();return;}
    main->activateWindow();toggle->setChecked(true);
    QTimer::singleShot(350,qApp,[=]{
        check("fitted_ready",region->isEnabled());
        region->click();
        const auto c=QPointF(preview->rect().center());
        const auto a=c-QPointF(25,20),b=c+QPointF(25,20);
        mouse(preview,QEvent::MouseButtonPress,a);
        mouse(preview,QEvent::MouseMove,b);
        mouse(preview,QEvent::MouseButtonRelease,b);
        auto *layer=preview->findChild<QWidget*>("aftermarket-spatial-private-layer");
        check("region",region->isChecked()&&undo->isEnabled()&&layer);
        check("private_surface",layer&&layer->windowFlags().testFlag(Qt::WindowTransparentForInput)&&layer->windowFlags().testFlag(Qt::WindowDoesNotAcceptFocus));
        if(layer){
            const auto im=layer->grab().toImage();
            check("rendered_region",im.pixelColor(c.toPoint()).alpha()>0&&im.pixelColor(QPoint(2,2)).alpha()==0);
        }else check("rendered_region",false);
        arrow->click();mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,b);
        undo->click();check("undo_arrow",undo->isEnabled());
        undo->click();check("undo_region",!undo->isEnabled());
        QKeyEvent esc(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
        QApplication::sendEvent(preview,&esc);check("native_edit",edit->isChecked());
        region->click();mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,b);
        toggle->setChecked(false);check("hide_resets",edit->isChecked()&&!undo->isEnabled());
        toggle->setChecked(true);main->close();
    });
}
static void frontend(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(3000,qApp,probe);}
bool obs_module_load(void){obs_frontend_add_event_callback(frontend,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
