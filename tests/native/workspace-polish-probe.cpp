#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QDialogButtonBox>
#include <QStackedWidget>
#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QTabWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QSplitter>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QListWidget>
#include <QLabel>
#include <QSpinBox>
#include <QTimer>
#include <QPointer>
#include <QCursor>
#include <QKeyEvent>
#include <QImage>
#include "button-shape-audit.h"
OBS_DECLARE_MODULE()
static QMainWindow *mainWindow;
static QPointer<QDialog> workspace;
static QPointer<QTabWidget> tabs;
static int tab=0,pass=0;
static bool fit=true,context=true,footer=true;
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"WORKCHECK %s=%d",key,ok);}
static void finish(){if(workspace)workspace->close();mainWindow->close();}
static QLabel *pickBanner(){
 for(auto *w:QApplication::topLevelWidgets())
    if(w->objectName()=="aftermarket-pick-countdown")return qobject_cast<QLabel*>(w);
 return nullptr;
}
static void next(){
 if(!workspace||!tabs){check("workspace_missing",false);finish();return;}
 auto *page=tabs->currentWidget();
 auto *toolbar=workspace->findChild<QWidget*>("augment-workspace-toolbar");
 auto *options=workspace->findChild<QWidget*>("augment-workspace-menu-options");
 auto *apply=workspace->findChild<QPushButton*>("augment-gradient-apply");
 context&=toolbar&&options&&toolbar->isVisible()==(tab<=2)&&options->isVisible()==(tab==0);
 footer&=apply&&apply->isVisible()==(tab==1||tab==2);
 int horizontal=0,vertical=0;
 for(auto *area:page->findChildren<QScrollArea*>())if(area->isVisible()){
    horizontal=qMax(horizontal,area->horizontalScrollBar()->maximum());
    vertical=qMax(vertical,area->verticalScrollBar()->maximum());
 }
 if(auto *area=qobject_cast<QScrollArea*>(page)){
    horizontal=qMax(horizontal,area->horizontalScrollBar()->maximum());
    vertical=qMax(vertical,area->verticalScrollBar()->maximum());
 }
 fit&=horizontal==0;
 blog(LOG_INFO,"WORKDETAIL %s %dx%d h=%d v=%d",qPrintable(tabs->tabText(tab)),workspace->width(),workspace->height(),horizontal,vertical);
 if(pass==0)auditButtons(workspace,QString::number(tab));
 if(pass==0)workspace->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/"+QString::number(tab)+".png");
 if(++tab<tabs->count()){tabs->setCurrentIndex(tab);QTimer::singleShot(180,qApp,next);return;}
 if(pass++==0){tab=0;workspace->resize(640,480);tabs->setCurrentIndex(tab);QTimer::singleShot(200,qApp,next);return;}
 check("all_tabs_fit_width",fit);
 check("contextual_toolbar",context);
 check("contextual_apply",footer);
 tabs->setCurrentIndex(2);
 auto *colors=workspace->findChild<QLineEdit*>("augment-gradient-colors");
 auto *preview=workspace->findChild<QWidget*>("augment-gradient-preview");
 auto *useTheme=workspace->findChild<QPushButton*>("augment-gradient-use-theme");
 if(!colors||!preview||!useTheme){check("preview_missing",false);finish();return;}
 const auto initial=preview->grab().toImage();
 colors->setText("#ff0000, #0000ff");QApplication::processEvents();
 check("draft_preview",preview->property("validPalette").toBool()&&preview->grab().toImage()!=initial&&apply->isEnabled());
 useTheme->click();QApplication::processEvents();
 check("theme_reset",colors->text().isEmpty()&&preview->property("validPalette").toBool()&&!apply->isEnabled());
 tabs->setCurrentIndex(0);
 auto *pick=workspace->findChild<QPushButton*>("augment-pick");
 auto delay=workspace->findChildren<QSpinBox*>();
 for(auto *spin:delay)if(spin->suffix()==" s"&&spin->minimum()==2)spin->setValue(2);
 QMenu *menu=nullptr;
 for(auto *action:mainWindow->menuBar()->actions())if(action->menu()&&action->text().contains("File",Qt::CaseInsensitive)){menu=action->menu();break;}
 if(!menu||!pick){check("native_menu_capture",false);finish();return;}
 pick->click();
 auto *banner=pickBanner();
 check("capture_countdown",banner&&banner->isVisible()&&!workspace->isVisible()&&
       banner->text().contains("2s")&&banner->windowFlags().testFlag(Qt::WindowTransparentForInput)&&
       banner->windowFlags().testFlag(Qt::WindowDoesNotAcceptFocus));
 QTimer::singleShot(1250,qApp,[]{
    auto *banner=pickBanner();
    check("capture_countdown_ticks",banner&&banner->isVisible()&&banner->text().contains("1s"));
 });
 QTimer::singleShot(250,qApp,[menu]{
    menu->popup(mainWindow->mapToGlobal(QPoint(20,35)));
    QTimer::singleShot(200,qApp,[menu]{
       for(auto *action:menu->actions())if(action->isVisible()&&!action->isSeparator()){
          QCursor::setPos(menu->mapToGlobal(menu->actionGeometry(action).center()));break;
       }
    });
 });
 QTimer::singleShot(2700,qApp,[menu]{
    menu->hide();
    auto *list=workspace->findChild<QListWidget*>("augment-actions");
    check("native_menu_capture",workspace->isVisible()&&list&&list->count()>0&&!pickBanner());
    workspace->resize(820,590);
    if(!list||!list->count()){finish();return;}
    const int count=list->count();
    const QString first=list->item(0)->text();
    auto *pick=workspace->findChild<QPushButton*>("augment-pick");
    if(!pick){finish();return;}
    pick->click();
    QTimer::singleShot(250,qApp,[menu,count,first]{
        menu->popup(mainWindow->mapToGlobal(QPoint(20,35)));
        QTimer::singleShot(150,qApp,[menu,count,first]{
            QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
            QApplication::sendEvent(menu,&escape);
            menu->hide();
            auto *list=workspace->findChild<QListWidget*>("augment-actions");
            check("capture_escape_preserves_target",workspace->isVisible()&&!pickBanner()&&list&&list->count()==count&&list->item(0)->text()==first);
            QTimer::singleShot(2100,qApp,[count,first]{
                auto *list=workspace->findChild<QListWidget*>("augment-actions");
                check("capture_cancel_no_late_capture",workspace->isVisible()&&!pickBanner()&&list&&list->count()==count&&list->item(0)->text()==first);
                workspace->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/menu-captured.png");
                finish();
            });
        });
    });
 });
}
static void start(){
 mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *cueAction=mainWindow->findChild<QAction*>("aftermarket-tools-cue-deck");
 if(cueAction&&cueAction->isEnabled())cueAction->trigger();
 auto *cueWorkspace=mainWindow->findChild<QDialog*>("aftermarket-inspector");
 auto *cueTabs=cueWorkspace?cueWorkspace->findChild<QTabWidget*>("augment-workspace"):nullptr;
 check("cue_navigation",cueAction&&cueWorkspace&&cueWorkspace->isVisible()&&cueTabs&&
       cueTabs->currentWidget()->objectName()=="aftermarket-cue-deck-manager");
 auto *action=mainWindow->findChild<QAction*>("aftermarket-tools-workspace");
 if(!action){check("workspace_action",false);finish();return;}
 action->trigger();
 QTimer::singleShot(500,qApp,[]{
    workspace=mainWindow->findChild<QDialog*>("aftermarket-inspector");
    tabs=workspace?workspace->findChild<QTabWidget*>("augment-workspace"):nullptr;
    check("workspace_tabs",workspace&&tabs&&tabs->count()==7);
    if(!workspace||!tabs){finish();return;}
    workspace->resize(820,590);tabs->setCurrentIndex(2);
    auto *link=workspace->findChild<QPushButton*>("augment-workspace-settings-link");
    auto *colors=workspace->findChild<QLineEdit*>("augment-gradient-colors");
    auto *useTheme=workspace->findChild<QPushButton*>("augment-gradient-use-theme");
    if(!link||!colors||!useTheme){check("native_settings_navigation",false);finish();return;}
    colors->setText("#ff0000, #0000ff");
    QTimer::singleShot(350,qApp,[]{
        QDialog *settings=nullptr;
        for(auto *widget:QApplication::allWidgets())
            if(widget->isVisible()&&widget->objectName()=="OBSBasicSettings")
                settings=qobject_cast<QDialog*>(widget);
        auto *nav=settings?settings->findChild<QListWidget*>("listWidget"):nullptr;
        auto *pages=settings?settings->findChild<QStackedWidget*>("settingsPages"):nullptr;
        auto *category=settings?settings->findChild<QTabWidget*>("aftermarket-settings-tabs"):nullptr;
        check("native_settings_navigation",nav&&nav->currentItem()&&nav->currentItem()->text()=="Aftermarket"&&
              pages&&pages->currentWidget()->objectName()=="aftermarket-native-settings"&&
              category&&category->tabText(category->currentIndex())=="Gradients");
        if(settings){
            auto *buttons=settings->findChild<QDialogButtonBox*>("buttonBox");
            if(buttons&&buttons->button(QDialogButtonBox::Cancel))buttons->button(QDialogButtonBox::Cancel)->click();
            else settings->reject();
        }
    });
    link->click();
    QTimer::singleShot(600,qApp,[colors,useTheme]{
        check("settings_navigation_preserves_draft",colors->text()=="#ff0000, #0000ff");
        useTheme->click();
        tabs->setCurrentIndex(0);
        QTimer::singleShot(200,qApp,next);
    });
 });
}
static void ev(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1500,qApp,start);}
bool obs_module_load(){obs_frontend_add_event_callback(ev,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(ev,nullptr);}
