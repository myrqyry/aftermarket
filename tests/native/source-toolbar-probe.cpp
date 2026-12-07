#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QBoxLayout>
#include <QAction>
#include <QPushButton>
#include <QTimer>

OBS_DECLARE_MODULE()
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"TOOLBARCHECK %s=%d",name,ok);}
static void probe(){
    auto *main=static_cast<QMainWindow*>(obs_frontend_get_main_window());
    auto *root=main->centralWidget();
    auto *canvas=root?root->findChild<QWidget*>("canvasEditor",Qt::FindDirectChildrenOnly):nullptr;
    auto *bar=root?root->findChild<QWidget*>("contextContainer",Qt::FindDirectChildrenOnly):nullptr;
    auto *layout=root?qobject_cast<QBoxLayout*>(root->layout()):nullptr;
    auto *toggle=main->findChild<QAction*>("toggleContextBar");
    auto *properties=bar?bar->findChild<QPushButton*>("sourcePropertiesButton"):nullptr;
    auto *filters=bar?bar->findChild<QPushButton*>("sourceFiltersButton"):nullptr;
    auto *preview=canvas?canvas->findChild<QWidget*>("preview"):nullptr;
    check("native_widgets",bar&&canvas&&layout&&toggle&&properties&&filters&&preview);
    if(!bar||!canvas||!layout||!toggle||!properties||!filters||!preview){main->close();return;}
    toggle->setChecked(true);
    layout->activate();
    check("above_preview",layout->indexOf(bar)<layout->indexOf(canvas)&&bar->isVisible()&&bar->geometry().bottom()<canvas->geometry().top());
    toggle->setChecked(false);
    check("native_hide",bar->isHidden());
    toggle->setChecked(true);
    check("native_show",bar->isVisible()&&bar->findChild<QPushButton*>("sourcePropertiesButton")==properties);
    obs_frontend_set_preview_program_mode(true);
    QTimer::singleShot(400,qApp,[=]{
        check("studio_order",layout->indexOf(bar)<layout->indexOf(canvas)&&bar->findChild<QPushButton*>("sourceFiltersButton")==filters&&canvas->findChild<QWidget*>("preview")==preview);
        obs_frontend_set_preview_program_mode(false);
        QTimer::singleShot(300,qApp,[=]{
            check("ordinary_preview",layout->indexOf(bar)<layout->indexOf(canvas)&&bar->isVisible());
            main->close();
        });
    });
}
static void frontend(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(3000,qApp,probe);}
bool obs_module_load(void){obs_frontend_add_event_callback(frontend,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
