#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QMenu>
#include <QToolButton>
#include <QPushButton>
#include <QListWidget>
#include <QTabWidget>
#include <QTimer>
#include <QEventLoop>
#include <QMouseEvent>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QPointer>
#include <QSlider>
#include <QScrollArea>
#include <QLabel>
#include <QBoxLayout>
OBS_DECLARE_MODULE()
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"LAYOUTCHECK %s=%d",key,ok);}
static void wait(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
static void toggle(QDockWidget*d){
 const QPointF p(12,6);
 QMouseEvent e(QEvent::MouseButtonRelease,p,d->mapToGlobal(p.toPoint()),Qt::MiddleButton,Qt::NoButton,Qt::NoModifier);
 QApplication::sendEvent(d,&e);
}
static bool unlock(QDockWidget*d){
 auto*b=d->findChild<QToolButton*>("aftermarket-dock-more");
 auto*m=b?b->menu():nullptr;
 if(!m)return false;
 m->popup(d->mapToGlobal(QPoint(20,20)));wait(80);
 auto*a=m->findChild<QAction*>("aftermarket-dock-unlock-dimensions");
 const bool available=a&&a->isEnabled();if(available)a->trigger();m->close();wait(150);return available;
}
static void probe(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*scenes=m?m->findChild<QDockWidget*>("scenesDock"):nullptr;
 auto*sources=m?m->findChild<QDockWidget*>("sourcesDock"):nullptr;
 auto finish=[&]{if(m){if(auto*w=m->findChild<QDialog*>("aftermarket-inspector"))w->close();m->close();}};
 if(!m||!scenes||!sources){check("setup",false);finish();return;}
 m->resize(1450,820);
 m->addDockWidget(Qt::LeftDockWidgetArea,sources);sources->show();scenes->show();wait(500);
 const int lockedWidth=scenes->minimumWidth();
 check("setup",scenes->property("aftermarket-dimensions-locked").toBool()&&lockedWidth==scenes->maximumWidth());
 toggle(sources);wait(350);
 check("collapsed",sources->widget()&&sources->widget()->isHidden());
 auto*action=m->findChild<QAction*>("aftermarket-tools-workspace");
 if(action)action->trigger();wait(300);
 auto*w=m->findChild<QDialog*>("aftermarket-inspector");
 auto*t=w?w->findChild<QTabWidget*>("augment-workspace"):nullptr;
 auto*page=w?w->findChild<QWidget*>("aftermarket-dock-layouts-page"):nullptr;
 auto*list=page?page->findChild<QListWidget*>("aftermarket-layout-list"):nullptr;
 auto button=[&](const QString &name)->QPushButton*{
  if(page)for(auto*b:page->findChildren<QPushButton*>())if(b->text()==name)return b;
  return nullptr;
 };
 auto*save=button("Save current…");auto*load=button("Switch to layout");auto*undo=button("Undo switch");
 check("workspace",t&&page&&list&&save&&load&&undo);
 if(!t||!page||!list||!save||!load||!undo){finish();return;}
 for(int i=0;i<t->count();++i)if(t->tabText(i).contains("Dock layouts"))t->setCurrentIndex(i);
 QString layoutName="Native locked layout";
 QTimer dialogDriver;dialogDriver.setInterval(70);
 QObject::connect(&dialogDriver,&QTimer::timeout,qApp,[&]{
  if(auto*d=qobject_cast<QInputDialog*>(QApplication::activeModalWidget())){d->setTextValue(layoutName);d->accept();}
  else if(auto*d=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))d->accept();
 });
 dialogDriver.start();save->click();dialogDriver.stop();wait(150);
 QFile file(qEnvironmentVariable("PRESET_ROOT")+"/home/.config/obs-studio/plugin_config/aftermarket/dock-layouts.json");
 QJsonObject row;if(file.open(QIODevice::ReadOnly)){auto root=QJsonDocument::fromJson(file.readAll()).object();auto rows=root.value("layouts").toArray();if(!rows.isEmpty())row=rows.first().toObject();}
 const auto extras=row.value("extras").toObject();
 check("saved_extras",list->count()==1&&extras.value("locks").toObject().value("scenesDock").toArray()==QJsonArray{360,0}&&extras.value("collapsed").toArray().contains("sourcesDock"));
 toggle(sources);wait(350);
 const bool unlocked=unlock(scenes);
 check("changed",unlocked&&sources->widget()->isVisible()&&!scenes->property("aftermarket-dimensions-locked").toBool());
 if(list->count()!=1){finish();return;}
 list->setCurrentRow(0);dialogDriver.start();load->click();dialogDriver.stop();wait(350);
 check("restored",scenes->minimumWidth()==lockedWidth&&scenes->maximumWidth()==lockedWidth&&sources->widget()->isHidden()&&undo->isEnabled());
 dialogDriver.start();undo->click();dialogDriver.stop();wait(350);
 check("undone",!scenes->property("aftermarket-dimensions-locked").toBool()&&sources->widget()->isVisible()&&!undo->isEnabled());
 obs_frontend_set_preview_program_mode(true);wait(350);
 QPointer<QWidget> original=m->centralWidget();
 QPointer<QWidget> preview=original?original->findChild<QWidget*>("preview"):nullptr;
 QPointer<QWidget> canvas=original?original->findChild<QWidget*>("canvasEditor"):nullptr;
 auto *previewToggle=w->findChild<QPushButton*>("augment-preview-toggle");
 check("preview_setup",original&&preview&&canvas&&previewToggle&&obs_frontend_preview_program_mode_active());
 if(!original||!preview||!previewToggle){finish();return;}
 for(int i=0;i<t->count();++i)if(t->tabText(i)=="Panels")t->setCurrentIndex(i);
 previewToggle->click();wait(350);
 auto*dock=m->findChild<QDockWidget*>("aftermarket-preview-dock");
 auto*program=dock?dock->findChild<QToolButton*>("aftermarket-studio-program"):nullptr;
 if(program)program->click();wait(200);
 blog(LOG_INFO,"LAYOUTDETAIL dock=%d central=%d mode=%d preview_identity=%d",bool(dock),dock&&dock->widget()==original,program&&program->isChecked(),preview&&original&&original->findChild<QWidget*>("preview")==preview);
 check("preview_docked",dock&&dock->widget()==original&&program&&program->isChecked()&&original&&original->findChild<QWidget*>("canvasEditor")==canvas&&preview&&original->findChild<QWidget*>("preview")==preview);
 if(!dock||!program){finish();return;}
 m->addDockWidget(Qt::TopDockWidgetArea,dock);wait(200);
 for(int i=0;i<t->count();++i)if(t->tabText(i).contains("Dock layouts"))t->setCurrentIndex(i);
 layoutName="Native docked program";
 dialogDriver.start();save->click();dialogDriver.stop();wait(150);
 check("preview_saved",list->count()==2);
 if(list->count()!=2){finish();return;}
 auto switchRow=[&](int row){list->setCurrentRow(row);dialogDriver.start();load->click();dialogDriver.stop();wait(300);};
 switchRow(0);
 check("preview_fixed",!m->findChild<QDockWidget*>("aftermarket-preview-dock")&&m->centralWidget()==original&&original&&original->findChild<QWidget*>("canvasEditor")==canvas&&preview&&original->findChild<QWidget*>("preview")==preview&&obs_frontend_preview_program_mode_active());
 dialogDriver.start();undo->click();dialogDriver.stop();wait(300);
 dock=m->findChild<QDockWidget*>("aftermarket-preview-dock");
 program=dock?dock->findChild<QToolButton*>("aftermarket-studio-program"):nullptr;
 check("preview_undo",dock&&dock->widget()==original&&program&&program->isChecked()&&m->dockWidgetArea(dock)==Qt::TopDockWidgetArea);
 switchRow(0);switchRow(1);
 dock=m->findChild<QDockWidget*>("aftermarket-preview-dock");
 program=dock?dock->findChild<QToolButton*>("aftermarket-studio-program"):nullptr;
 check("preview_restore",dock&&dock->widget()==original&&program&&program->isChecked()&&m->dockWidgetArea(dock)==Qt::TopDockWidgetArea&&obs_frontend_preview_program_mode_active());
 switchRow(0);
 // Exercise the real native Studio fader, not a second transition slider.
 QPointer<QSlider> fader;
 for(auto *slider:original->findChildren<QSlider*>())
  if(slider->property("class").toString()=="slider-tbar"){fader=slider;break;}
 QPointer<QLabel> pvTitle=original->findChild<QLabel*>("previewLabel");
 auto *canvasLayout=qobject_cast<QBoxLayout*>(canvas->layout());
 QPointer<QLabel> pgTitle=canvasLayout&&canvasLayout->count()>0&&canvasLayout->itemAt(canvasLayout->count()-1)->widget()?
  canvasLayout->itemAt(canvasLayout->count()-1)->widget()->findChild<QLabel*>():nullptr;
 const int minWidth=fader?fader->minimumWidth():-1;
 const int pvIndent=pvTitle?pvTitle->indent():-1,pgIndent=pgTitle?pgTitle->indent():-1;
 auto *faderParent=fader?fader->parentWidget():nullptr;
 for(int i=0;i<t->count();++i)if(t->tabText(i)=="Panels")t->setCurrentIndex(i);
 previewToggle->click();wait(350);
 dock=m->findChild<QDockWidget*>("aftermarket-preview-dock");
 if(dock){dock->setFloating(true);wait(200);dock->resize(1180,690);wait(350);}
 auto *both=dock?dock->findChild<QToolButton*>("aftermarket-studio-both"):nullptr;
 if(both)both->click();wait(250);
 auto *strip=dock?dock->findChild<QScrollArea*>("aftermarket-studio-transition-strip"):nullptr;
 auto *jump=dock?dock->findChild<QToolButton*>("aftermarket-studio-fader"):nullptr;
 check("vj_wide",strip&&strip->widgetResizable()&&fader&&fader->parentWidget()==faderParent&&fader->minimumWidth()>=220&&fader->width()>=220&&pvTitle&&pgTitle&&pvTitle->findChild<QWidget*>("aftermarket-studio-role-tally")&&pgTitle->findChild<QWidget*>("aftermarket-studio-role-tally")&&pvTitle->indent()>=10&&pgTitle->indent()>=10);
 auto roleColor=[](QLabel *label){
  auto *mark=label?label->findChild<QWidget*>("aftermarket-studio-role-tally"):nullptr;
  auto image=mark?mark->grab().toImage():QImage();
  return image.isNull()?QColor():image.pixelColor(image.width()/2,image.height()/2);
 };
 const auto pvColor=roleColor(pvTitle),pgColor=roleColor(pgTitle);
 check("vj_role_pixels",pvColor.isValid()&&pgColor.isValid()&&pvColor.green()>pvColor.red()+20&&pgColor.red()>pgColor.green()+20);
 const int beforeJump=fader?fader->value():-1;
 if(jump)jump->click();wait(100);
 check("vj_fader_access",jump&&jump->isVisible()&&fader&&strip&&strip->viewport()->rect().contains(fader->mapTo(strip->viewport(),fader->rect().center()))&&fader->value()==beforeJump);
 auto *firstScene=obs_frontend_get_current_scene();
 auto *secondScene=obs_scene_create("VJ deck target");
 if(secondScene)obs_frontend_set_current_preview_scene(obs_scene_get_source(secondScene));wait(250);
 if(dock)dock->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/studio-vj-wide.png");
 if(fader&&secondScene){fader->setValue(fader->maximum());QMetaObject::invokeMethod(fader,"sliderReleased");wait(550);}
 auto *programScene=obs_frontend_get_current_scene();
 check("vj_native_transition",fader&&secondScene&&programScene==obs_scene_get_source(secondScene)&&fader->value()==0);
 if(programScene)obs_source_release(programScene);
 auto *contextToggle=m->findChild<QAction*>("toggleContextBar");
 const bool contextVisible=contextToggle&&contextToggle->isChecked();
 if(contextVisible){contextToggle->trigger();wait(200);}
 if(dock){dock->resize(600,650);wait(350);}
 check("vj_compact_restore",fader&&fader->minimumWidth()==minWidth&&strip&&!strip->widgetResizable()&&pvTitle&&pvTitle->indent()==pvIndent&&!pvTitle->findChild<QWidget*>("aftermarket-studio-role-tally")&&pgTitle&&pgTitle->indent()==pgIndent&&!pgTitle->findChild<QWidget*>("aftermarket-studio-role-tally")&&jump&&!jump->isVisible());
 previewToggle->click();wait(350);
 if(contextVisible&&contextToggle&&!contextToggle->isChecked())contextToggle->trigger();
 check("vj_fixed_restore",m->centralWidget()==original&&fader&&fader->parentWidget()==faderParent&&fader->minimumWidth()==minWidth&&pvTitle&&pvTitle->indent()==pvIndent&&!pvTitle->findChild<QWidget*>("aftermarket-studio-role-tally")&&pgTitle&&pgTitle->indent()==pgIndent&&!pgTitle->findChild<QWidget*>("aftermarket-studio-role-tally"));
 obs_frontend_set_preview_program_mode(false);wait(200);
 if(firstScene){obs_frontend_set_current_scene(firstScene);obs_source_release(firstScene);}
 if(secondScene)obs_scene_release(secondScene);


 finish();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(4000,qApp,probe);}
bool obs_module_load(){
 const auto root=qEnvironmentVariable("PRESET_ROOT");
 if(!root.startsWith("/tmp/am-dock-layout-fidelity.")||qEnvironmentVariable("HOME")!=root+"/home"||qEnvironmentVariable("XDG_CONFIG_HOME")!=root+"/home/.config")return false;
 obs_frontend_add_event_callback(event,nullptr);return true;
}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
