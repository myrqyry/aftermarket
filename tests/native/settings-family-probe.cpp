#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QAction>
#include <QListWidget>
#include <QStackedWidget>
#include <QTabWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QGroupBox>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QTimer>
#include <QTest>
#include <QDir>
#include <QFile>
OBS_DECLARE_MODULE()
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"FAMILY_SETTINGS %s=%d",name,ok);}
static QMainWindow *window=nullptr;
static void inspect(){
 QDialog *dialog=nullptr;
 for(auto *w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicSettings")&&w->isVisible())dialog=qobject_cast<QDialog*>(w);
 if(!dialog){check("native_dialog",false);window->close();return;}
 auto *nav=dialog->findChild<QListWidget*>("listWidget");auto *stack=dialog->findChild<QStackedWidget*>("settingsPages");
 auto am=nav->findItems("Aftermarket",Qt::MatchExactly),lab=nav->findItems("Live Latent Lab",Qt::MatchExactly);
 check("native_entries",am.size()==1&&lab.size()==1&&nav->count()==stack->count());
 if(am.size()!=1||lab.size()!=1){dialog->reject();window->close();return;}
 check("distinct_custom_icons",!am.first()->icon().isNull()&&!lab.first()->icon().isNull()&&am.first()->icon().pixmap(16,16).toImage()!=lab.first()->icon().pixmap(16,16).toImage());
 nav->setCurrentItem(lab.first());auto *tabs=qobject_cast<QTabWidget*>(stack->currentWidget());
 check("shared_lab_tabs",tabs&&tabs->count()==2);
 if(!tabs||tabs->count()!=2){dialog->reject();window->close();return;}
 bool fit=true,groups=true,icons=true,paths=true;
 for(int width:{1040,780}){
   dialog->resize(width,620);
   for(int i=0;i<tabs->count();++i){tabs->setCurrentIndex(i);QTest::qWait(100);
     auto *page=tabs->widget(i);auto *scroll=page->findChild<QScrollArea*>();
     fit&=scroll&&scroll->horizontalScrollBar()->maximum()==0;
     groups&=page->findChildren<QGroupBox*>().size()>=2;
     icons&=!tabs->tabIcon(i).isNull();
     paths&=page->findChild<QLineEdit*>("models")&&page->findChild<QLineEdit*>("runtimes");
     blog(LOG_INFO,"FAMILY_DETAIL %s width=%d viewport=%d horizontal=%d groups=%d",qPrintable(tabs->tabText(i)),dialog->width(),scroll?scroll->viewport()->width():0,scroll?scroll->horizontalScrollBar()->maximum():-1,int(page->findChildren<QGroupBox*>().size()));
     if(width==1040)dialog->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/"+tabs->tabText(i)+".png");
   }
 }
 check("lab_no_horizontal_overflow",fit);check("native_resource_groups",groups);check("lab_tab_icons",icons);check("native_path_controls",paths);
 nav->setCurrentItem(am.first());QTest::qWait(100);auto *after=stack->currentWidget()->findChild<QTabWidget*>("aftermarket-settings-tabs");
 bool amIcons=after&&after->count()==6;if(after)for(int i=0;i<after->count();++i)amIcons&=!after->tabIcon(i).isNull();
 check("aftermarket_tab_icons",amIcons);
 nav->setCurrentItem(lab.first());auto *apply=dialog->findChild<QDialogButtonBox*>("buttonBox")->button(QDialogButtonBox::Apply);
 bool clean=!apply->isEnabled();check("clean_on_open",clean);
 dialog->reject();QTimer::singleShot(250,qApp,[]{window->close();});
}
static void start(){window=static_cast<QMainWindow*>(obs_frontend_get_main_window());auto *action=window->findChild<QAction*>("action_Settings");if(!action){check("native_action",false);window->close();return;}QTimer::singleShot(800,qApp,inspect);action->trigger();}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,start);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
