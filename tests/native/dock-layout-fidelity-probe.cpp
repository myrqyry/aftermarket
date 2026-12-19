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
#include <QScreen>
#include <QImage>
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
 if(qEnvironmentVariableIsSet("STUDIO_REOPEN")){
  check("restart_no_dock_or_studio",m&&!obs_frontend_preview_program_mode_active()&&
        !m->findChild<QDockWidget*>("aftermarket-preview-dock"));
  if(!m)return;
  m->resize(1450,920);
  obs_frontend_set_preview_program_mode(true);wait(450);
  auto *root=m->centralWidget();
  auto *pip=root?root->findChild<QToolButton*>("aftermarket-studio-pip"):nullptr;
  auto *preview=root?root->findChild<QWidget*>("previewContainer"):nullptr;
  QWidget *program=nullptr;
  if(root)for(auto *w:root->findChildren<QWidget*>())
   if(w->property("aftermarket-studio-pip").toBool()){program=w;break;}
  check("restart_mode",pip&&pip->isVisible()&&pip->isChecked());
  QRect bounds;
  if(preview&&preview->parentWidget())
   bounds=preview->geometry().intersected(preview->parentWidget()->contentsRect()).adjusted(8,8,-8,-8);
  const QRect inset=program?program->geometry():QRect{};
  blog(LOG_INFO,"REOPEN_INSET position=%d,%d size=%d,%d bounds=%d,%d %d,%d",
       inset.x(),inset.y(),inset.width(),inset.height(),bounds.x(),bounds.y(),bounds.width(),bounds.height());
  check("restart_inset",bounds.isValid()&&inset.isValid()&&bounds.contains(inset)&&
        inset.left()==bounds.left()&&inset.bottom()==bounds.bottom()&&inset.width()<bounds.width()&&inset.height()<bounds.height());
  obs_frontend_set_preview_program_mode(false);wait(150);m->close();return;
 }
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
 auto *fixedPip=original->findChild<QToolButton*>("aftermarket-studio-pip");
 auto *fixedAuto=original->findChild<QToolButton*>("aftermarket-studio-auto");
 check("fixed_toolbar",fixedPip&&fixedPip->isVisible()&&fixedAuto&&fixedAuto->isChecked()&&
       m->centralWidget()==original&&!m->findChild<QDockWidget*>("aftermarket-preview-dock"));
 auto *fixedLayout=qobject_cast<QBoxLayout*>(canvas->layout());
 QPointer<QWidget> fixedPane=fixedLayout&&fixedLayout->count()?fixedLayout->itemAt(fixedLayout->count()-1)->widget():nullptr;
 if(fixedPip)fixedPip->click();wait(250);
 auto *fixedPreview=original->findChild<QWidget*>("previewContainer");
 check("fixed_pip",fixedPip&&fixedPip->isChecked()&&fixedPane&&fixedPreview&&
       fixedPane->parentWidget()==canvas&&fixedLayout&&fixedLayout->indexOf(fixedPane)<0&&
       fixedPreview->geometry().contains(fixedPane->geometry())&&m->centralWidget()==original);
 if(fixedAuto)fixedAuto->click();wait(250);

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
 auto *faderParent=fader?fader->parentWidget():nullptr;
 for(int i=0;i<t->count();++i)if(t->tabText(i)=="Panels")t->setCurrentIndex(i);
 previewToggle->click();wait(350);
 dock=m->findChild<QDockWidget*>("aftermarket-preview-dock");
 if(dock){dock->setFloating(true);wait(200);dock->resize(1180,690);dock->move(80,70);wait(350);}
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
 auto addColor=[](obs_scene_t*scene,uint32_t color,const char*name){
  if(!scene)return;
  obs_video_info vi{};if(!obs_get_video_info(&vi))return;
  auto*d=obs_data_create();obs_data_set_int(d,"color",color);obs_data_set_int(d,"width",vi.base_width);obs_data_set_int(d,"height",vi.base_height);
  auto*src=obs_source_create_private("color_source_v3",name,d);obs_data_release(d);
  if(src){obs_scene_add(scene,src);obs_source_release(src);}
 };
 addColor(firstScene?obs_scene_from_source(firstScene):nullptr,0xff0000ff,"Program red");
 if(firstScene){obs_frontend_set_current_preview_scene(firstScene);wait(150);obs_frontend_preview_program_trigger_transition();wait(650);}
 addColor(secondScene,0xff00ff00,"Preview green");
 if(secondScene)obs_frontend_set_current_preview_scene(obs_scene_get_source(secondScene));wait(500);
 auto*pip=dock?dock->findChild<QToolButton*>("aftermarket-studio-pip"):nullptr;
 auto*pgPane=pgTitle?pgTitle->parentWidget():nullptr;
 auto*pvPane=pvTitle?pvTitle->parentWidget():nullptr;
 auto*programMode=dock?dock->findChild<QToolButton*>("aftermarket-studio-program"):nullptr;
 if(programMode)programMode->click();wait(150);
 if(pip)pip->click();wait(450);
 auto*sameProgram=obs_frontend_get_current_scene();auto*samePreview=obs_frontend_get_current_preview_scene();
 check("pip_geometry",pip&&pip->isChecked()&&pvPane&&pgPane&&pvPane->isVisible()&&pgPane->isVisible()&&pgPane->parentWidget()==canvas&&canvasLayout->indexOf(pgPane)<0&&pvPane->geometry().contains(pgPane->geometry())&&pvPane->width()>canvas->width()*.85&&pgPane->width()<pvPane->width()*.5);
 check("pip_scene_isolation",sameProgram==firstScene&&secondScene&&samePreview==obs_scene_get_source(secondScene));
 if(sameProgram)obs_source_release(sameProgram);if(samePreview)obs_source_release(samePreview);
 if(dock){dock->move(80,70);dock->raise();}wait(350);
 const auto capture=dock&&dock->screen()?dock->screen()->grabWindow(0).toImage():QImage{};
 capture.save(qEnvironmentVariable("PRESET_ROOT")+"/studio-pip-screen.png");
 auto pixel=[&](QWidget*widget,QPoint pos){
   if(!widget||capture.isNull())return QColor();
   auto local=widget->mapToGlobal(pos)-dock->screen()->geometry().topLeft();
   return capture.rect().contains(local)?capture.pixelColor(local):QColor();
 };
 auto red=pixel(pgPane,pgPane?pgPane->rect().center():QPoint{});
 auto green=pixel(preview,preview?QPoint(preview->width()/3,preview->height()/2):QPoint{});
 blog(LOG_INFO,"PIPPIX red=%d,%d,%d green=%d,%d,%d",red.red(),red.green(),red.blue(),green.red(),green.green(),green.blue());
 check("pip_native_pixels",red.red()>150&&red.green()<80&&green.green()>150&&green.red()<80);
 const QRect oldInset=pgPane?pgPane->geometry():QRect{};
 if(pgTitle&&pgPane&&pvPane){
  const QPoint from=pgTitle->rect().center(),global=pgTitle->mapToGlobal(from);
  const QPoint end=global+QPoint(-pgPane->x(),pvPane->height());
  auto send=[&](QEvent::Type type,QPoint pos,Qt::MouseButton button,Qt::MouseButtons buttons){QMouseEvent e(type,QPointF(pgTitle->mapFromGlobal(pos)),QPointF(pos),button,buttons,Qt::NoModifier);QApplication::sendEvent(pgTitle,&e);};
  send(QEvent::MouseButtonPress,global,Qt::LeftButton,Qt::LeftButton);
  send(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton);
  send(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton);
  wait(150);
 }
 check("pip_drag",pgPane&&pvPane&&pgPane->x()<oldInset.x()&&pgPane->y()>oldInset.y()&&pvPane->geometry().contains(pgPane->geometry()));

 // Native Program remains the same widget and transition controls are live.
 if(both)both->click();wait(350);
 check("pip_restore",pgPane&&canvasLayout->indexOf(pgPane)>=0&&pgPane->parentWidget()==canvas&&pvPane&&pvPane->isVisible()&&pgPane->isVisible());

 if(dock)dock->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/studio-vj-wide.png");
 if(fader&&secondScene){fader->setValue(fader->maximum());QMetaObject::invokeMethod(fader,"sliderReleased");wait(550);}
 auto *programScene=obs_frontend_get_current_scene();
 check("vj_native_transition",fader&&secondScene&&programScene==obs_scene_get_source(secondScene)&&fader->value()==0);
 if(programScene)obs_source_release(programScene);
 auto *contextToggle=m->findChild<QAction*>("toggleContextBar");
 const bool contextVisible=contextToggle&&contextToggle->isChecked();
 if(contextVisible){contextToggle->trigger();wait(200);}
 if(dock){dock->resize(600,650);wait(350);}
 check("vj_compact_restore",fader&&fader->minimumWidth()<220&&strip&&!strip->widgetResizable()&&pvTitle&&!pvTitle->findChild<QWidget*>("aftermarket-studio-role-tally")&&pgTitle&&!pgTitle->findChild<QWidget*>("aftermarket-studio-role-tally")&&jump&&!jump->isVisible());
 previewToggle->click();wait(350);
 if(contextVisible&&contextToggle&&!contextToggle->isChecked())contextToggle->trigger();
 check("vj_fixed_restore",m->centralWidget()==original&&fader&&fader->parentWidget()==faderParent&&
       both&&both->isVisible()&&both->isChecked()&&!m->findChild<QDockWidget*>("aftermarket-preview-dock")&&
       original->findChildren<QWidget*>("aftermarket-studio-toolbar").size()==1);
 w->hide();m->raise();
 if(firstScene)obs_frontend_set_current_preview_scene(firstScene);wait(300);
 if(pip)pip->click();wait(350);
 const auto fixedCapture=m->screen()->grabWindow(0).toImage();
 auto fixedPixel=[&](QWidget *widget,QPoint at){
  if(!widget)return QColor();
  auto point=widget->mapToGlobal(at)-m->screen()->geometry().topLeft();
  return fixedCapture.rect().contains(point)?fixedCapture.pixelColor(point):QColor();
 };
 const auto fixedProgram=fixedPixel(pgPane,pgPane?pgPane->rect().center():QPoint{});
 const auto fixedEditing=fixedPixel(preview,preview?preview->rect().center():QPoint{});
 fixedCapture.save(qEnvironmentVariable("PRESET_ROOT")+"/studio-fixed-pip-screen.png");
 blog(LOG_INFO,"FIXEDPIX program=%d,%d,%d editing=%d,%d,%d",fixedProgram.red(),fixedProgram.green(),fixedProgram.blue(),fixedEditing.red(),fixedEditing.green(),fixedEditing.blue());
 check("fixed_native_pixels",fixedProgram.green()>150&&fixedProgram.red()<80&&fixedEditing.red()>150&&fixedEditing.green()<80);
 if(fader&&firstScene){fader->setValue(fader->maximum());QMetaObject::invokeMethod(fader,"sliderReleased");wait(550);}
 auto *fixedAfterTransition=obs_frontend_get_current_scene();
 check("fixed_native_transition",fixedAfterTransition&&fixedAfterTransition==firstScene&&fader&&fader->value()==0);
 if(fixedAfterTransition)obs_source_release(fixedAfterTransition);
 w->show();
 for(int i=0;i<t->count();++i)if(t->tabText(i).contains("Dock layouts"))t->setCurrentIndex(i);
 layoutName="Native fixed PiP";
 dialogDriver.start();save->click();dialogDriver.stop();wait(150);
 if(both)both->click();wait(100);
 if(list->count()==3)switchRow(2);
 check("fixed_preset",list->count()==3&&pip&&pip->isChecked()&&m->centralWidget()==original&&
       !m->findChild<QDockWidget*>("aftermarket-preview-dock"));
 w->hide();

 obs_frontend_set_preview_program_mode(false);wait(250);
 check("fixed_studio_exit",fixedPip&&!fixedPip->isVisible()&&preview&&preview->isVisible()&&
       original->findChildren<QScrollArea*>("aftermarket-studio-transition-strip").isEmpty());
 obs_frontend_set_preview_program_mode(true);wait(400);
 check("fixed_studio_reenter",fixedPip&&fixedPip->isVisible()&&fixedPip->isChecked()&&
       original->findChildren<QScrollArea*>("aftermarket-studio-transition-strip").size()==1);
 // Persist this explicit toolbar choice on the stock fixed preview.
 // The lower-left position came from a real drag earlier in this session.
 if(fixedPip)fixedPip->click();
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
