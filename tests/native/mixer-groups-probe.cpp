#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QToolButton>
#include <QMenu>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QAction>
#include <QDial>
#include <QSpinBox>
#include <QSlider>
#include <QMessageBox>
#include <QMouseEvent>
#include <QTimer>
#include <cmath>
OBS_DECLARE_MODULE()
static QMainWindow *mainWindow;
static obs_source_t *a,*b,*c;
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"GROUPCHECK %s=%d",name,ok);}
static const char *name(void*){return "Group fixture audio";}
static void *create(obs_data_t*,obs_source_t*s){return s;}
static void destroy(void*){}
static QAction *find(QMenu *menu,const QString &name){
 if(!menu)return nullptr;
 for(auto *action:menu->actions())if(action->objectName()==name)return action;
 return nullptr;
}
static bool history(bool undo){
 auto *action=mainWindow->findChild<QAction*>(undo?"actionMainUndo":"actionMainRedo");
 if(!action||!action->isEnabled())return false;
 action->trigger();return true;
}
static QMenu *groupMenu(){
 auto *button=mainWindow->findChild<QToolButton*>("aftermarket-mixer-more");
 if(!button||!button->menu())return nullptr;
 auto *m=button->menu();
 QMetaObject::invokeMethod(m,"aboutToShow",Qt::DirectConnection);
 auto *action=find(m,"aftermarket-audio-groups");
 return action?action->menu():nullptr;
}
static QMenu *namedGroup(){
 auto *m=groupMenu();
 if(m)for(auto *a:m->actions())if(a->text()=="Fixture group")return a->menu();
 return nullptr;
}
static bool trigger(QMenu *menu,const char *name){
 auto *a=find(menu,name);if(!a||!a->isEnabled())return false;a->trigger();return true;
}
static bool gain(obs_source_t *s,double v){return std::abs(obs_source_get_volume(s)-v)<.001;}
static void probe(){
 mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *sceneSource=obs_frontend_get_current_scene();
 auto *scene=obs_scene_from_source(sceneSource);
 a=obs_source_create("am_group_fixture","Group A",nullptr,nullptr);
 b=obs_source_create("am_group_fixture","Group B",nullptr,nullptr);
 c=obs_source_create("am_group_fixture","Not grouped",nullptr,nullptr);
 if(!scene||!a||!b||!c){check("setup",false);mainWindow->close();return;}
 for(auto *s:{a,b,c})obs_scene_add(scene,s);
 obs_source_release(sceneSource);
 obs_source_set_volume(a,.25f);obs_source_set_volume(b,.5f);obs_source_set_volume(c,.33f);
 obs_source_set_muted(b,true);
 QTimer::singleShot(1800,qApp,[]{
  auto *m=groupMenu();check("menu",m!=nullptr);
  if(!m){mainWindow->close();return;}
  check("new_group",trigger(m,"aftermarket-audio-group-new"));
  QTimer::singleShot(300,qApp,[]{
   auto *dialog=mainWindow->findChild<QDialog*>("aftermarket-audio-group-editor");
   check("editor",dialog!=nullptr);
   if(!dialog){mainWindow->close();return;}
   auto *name=dialog->findChild<QLineEdit*>("aftermarket-audio-group-name");
   auto *list=dialog->findChild<QListWidget*>("aftermarket-audio-group-members");
   if(name)name->setText("Fixture group");
   if(list)for(int i=0;i<list->count();++i){
    auto *item=list->item(i);item->setCheckState(item->text().startsWith("Group ")?Qt::Checked:Qt::Unchecked);
   }
   auto *box=dialog->findChild<QDialogButtonBox*>();
   if(box&&box->button(QDialogButtonBox::Ok))box->button(QDialogButtonBox::Ok)->click();
   QTimer::singleShot(250,qApp,[]{
    check("saved_group",namedGroup()!=nullptr);
    obs_source_set_name(a,"Renamed group A");
    check("mute",trigger(namedGroup(),"aftermarket-group-mute")&&obs_source_muted(a)&&obs_source_muted(b)&&!obs_source_muted(c));
    check("mute_undo",history(true)&&!obs_source_muted(a)&&obs_source_muted(b)&&!obs_source_muted(c));
    check("mute_redo",history(false)&&obs_source_muted(a)&&obs_source_muted(b));
    check("unmute",trigger(namedGroup(),"aftermarket-group-unmute")&&!obs_source_muted(a)&&!obs_source_muted(b));
    check("relative_gain",trigger(namedGroup(),"aftermarket-group-gain-up")&&gain(a,.25*std::pow(10.,3./20.))&&gain(b,.5*std::pow(10.,3./20.))&&gain(c,.33));
    check("gain_undo",history(true)&&gain(a,.25)&&gain(b,.5)&&gain(c,.33));
    check("gain_redo",history(false)&&gain(a,.25*std::pow(10.,3./20.)));
    // External mutation makes the entire batch stale, so neither member is overwritten.
    obs_source_set_volume(a,.1f);
    const float old=obs_source_get_volume(b);
    check("stale_undo",history(true)&&gain(a,.1)&&gain(b,old));
    QTimer::singleShot(1200,qApp,[]{
    QWidget *control=nullptr;
    for(auto *w:mainWindow->findChildren<QWidget*>("aftermarket-source-adjustments"))
      if(w->property("aftermarket-source-uuid").toString()==QString::fromUtf8(obs_source_get_uuid(a)))control=w;
    auto *offset=control?control->findChild<QDial*>("aftermarket-offset-dial"):nullptr;
    check("sync_dial",offset!=nullptr);
    if(offset){
      obs_source_set_sync_offset(a,1234567);
      offset->setSliderDown(true);
      offset->setValue(10);offset->setValue(30);offset->setValue(60);
      offset->setSliderDown(false);
      check("sync_drag",obs_source_get_sync_offset(a)==60000000);
      check("sync_drag_undo",history(true)&&obs_source_get_sync_offset(a)==1234567);
      check("sync_drag_redo",history(false)&&obs_source_get_sync_offset(a)==60000000);
      obs_source_set_sync_offset(a,77000000);
      check("sync_stale_undo",history(true)&&obs_source_get_sync_offset(a)==77000000);
    }

    auto *pan=control?control->findChild<QDial*>("aftermarket-pan-dial"):nullptr;
    check("pan_dial",pan&&pan->isEnabled());
    if(pan&&pan->isEnabled()){
      obs_source_set_balance_value(a,.423f);
      pan->setSliderDown(true);pan->setValue(20);pan->setValue(70);pan->setSliderDown(false);
      check("pan_drag",std::abs(obs_source_get_balance_value(a)-.7)<.0001);
      check("pan_undo",history(true)&&std::abs(obs_source_get_balance_value(a)-.423)<.0001);
      check("pan_redo",history(false)&&std::abs(obs_source_get_balance_value(a)-.7)<.0001);
    }
    mainWindow->resize(1450,820);
    QTimer::singleShot(300,qApp,[]{
      auto *field=mainWindow->findChild<QLineEdit*>("aftermarket-command-center");
      if(!field||!field->isVisible()){check("command_field",false);mainWindow->close();return;}
      const auto pt=field->rect().center();
      QMouseEvent press(QEvent::MouseButtonPress,pt,field->mapToGlobal(pt),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
      QApplication::sendEvent(field,&press);
      auto *popup=mainWindow->findChild<QDialog*>("aftermarket-command-popup");
      auto *input=popup?popup->findChild<QLineEdit*>("aftermarket-command-input"):nullptr;
      auto *list=popup?popup->findChild<QListWidget*>("aftermarket-command-results"):nullptr;
      check("command_field",popup&&popup->isVisible()&&input&&list);
      if(!input||!list){mainWindow->close();return;}
      input->setText("/Fixture group Mute channels");
      int row=-1;for(int i=0;i<list->count();++i)if(list->item(i)->text().startsWith("Mute channels"))row=i;
      check("group_command_discovered",row>=0);
      if(row<0){mainWindow->close();return;}list->setCurrentRow(row);
      QMetaObject::invokeMethod(input,"returnPressed",Qt::DirectConnection);
      auto *confirm=mainWindow->findChild<QMessageBox*>("aftermarket-command-confirm");
      check("group_command_confirmation",confirm&&confirm->isVisible()&&!obs_source_muted(a));
      if(confirm)confirm->button(QMessageBox::Yes)->click();
      QTimer::singleShot(250,qApp,[]{
        check("group_command_applied",obs_source_muted(a)&&obs_source_muted(b)&&!obs_source_muted(c));
        check("group_command_undo",history(true)&&!obs_source_muted(a)&&!obs_source_muted(b));
        mainWindow->close();
      });
    });
    });
   });
  });
 });
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1500,qApp,probe);}
bool obs_module_load(){
 obs_source_info info{};info.id="am_group_fixture";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_AUDIO;info.get_name=name;info.create=create;info.destroy=destroy;obs_register_source(&info);
 obs_frontend_add_event_callback(event,nullptr);return true;
}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);for(auto *s:{a,b,c})if(s)obs_source_release(s);}
