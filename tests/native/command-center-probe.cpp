#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QMenuBar>
#include <QMenu>
#include <QTableWidget>
#include <QEventLoop>
#include <QAction>
#include <QLineEdit>
#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QAbstractButton>
#include <QDialog>
#include <QMessageBox>
#include <QDockWidget>
#include <QTimer>
#include <QMouseEvent>
#include <QInputMethodEvent>
#include <QPointer>
#include <QPlainTextEdit>
#include <QKeyEvent>
#include <QScreen>
#include <QWindow>
#include <memory>
#include <functional>
OBS_DECLARE_MODULE()
static QMainWindow *mainWindow=nullptr;
static QPointer<QLineEdit> field,input;
static QPointer<QDialog> popup;
static QPointer<QDockWidget> dock;
static obs_source_t *source=nullptr,*second=nullptr;
static obs_sceneitem_t *item=nullptr,*other=nullptr;
static obs_hotkey_id hotkey=OBS_INVALID_HOTKEY_ID;
static int fired=0;
static void check(const char *name,bool pass){blog(pass?LOG_INFO:LOG_ERROR,"COMMANDCHECK %s=%d",name,pass);}
static void key(void*,obs_hotkey_id,obs_hotkey_t*,bool pressed){if(pressed)++fired;}
static bool open(const QString &query){
 if(!field||!field->isVisible())return false;
 const auto p=field->rect().center();
 QMouseEvent press(QEvent::MouseButtonPress,p,field->mapToGlobal(p),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
 QApplication::sendEvent(field,&press);
 popup=mainWindow->findChild<QDialog*>("aftermarket-command-popup");
 input=popup?popup->findChild<QLineEdit*>("aftermarket-command-input"):nullptr;
 if(!input||!popup->isVisible())return false;
 input->setText(query);
 auto *list=popup->findChild<QListWidget*>("aftermarket-command-results");
 return list&&list->count()>=1;
}
static void enter(){if(input)QMetaObject::invokeMethod(input,"returnPressed",Qt::DirectConnection);}
static QString heading(){
 auto *label=dock?dock->findChild<QLabel*>("aftermarket-inspect-name"):nullptr;
 return label?label->text():QString{};
}
static void probe(){
 mainWindow=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto *bar=mainWindow->menuBar();mainWindow->resize(1450,820);
 field=bar->findChild<QLineEdit*>("aftermarket-command-center");
 dock=mainWindow->findChild<QDockWidget*>("aftermarket-source-inspector-dock");
 auto *sceneSource=obs_frontend_get_current_scene();auto *scene=obs_scene_from_source(sceneSource);
 obs_data_t *settings=obs_data_create();obs_data_set_int(settings,"width",320);obs_data_set_int(settings,"height",180);
 source=obs_source_create("color_source_v3","CommandProbeUniqueAlpha",settings,nullptr);
 second=obs_source_create("color_source_v3","CommandProbeUniqueBeta",settings,nullptr);
 obs_data_release(settings);
 if(scene&&source&&second){item=obs_scene_add(scene,source);other=obs_scene_add(scene,second);if(item)obs_sceneitem_select(item,true);}
 obs_source_release(sceneSource);
 QTimer::singleShot(700,qApp,[]{
  check("field_and_dock",field&&field->isVisible()&&dock&&item&&other);
  if(!field||!dock||!item||!other){mainWindow->close();return;}
  auto *detail=dock->findChild<QLabel*>("aftermarket-inspect-detail");
  check("inspector_empty_guidance",detail&&detail->text().contains("Sources list")&&detail->text().contains("@")&&detail->text().contains("Command Center"));
  auto *bar=mainWindow->menuBar();bool gap=true;
  for(auto *a:bar->actions())if(a->isVisible())gap&=!bar->actionGeometry(a).intersects(field->geometry());
  check("no_menu_overlap",gap);
  check("launcher_fits_bar",bar->rect().contains(field->geometry()));
  bar->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/menubar.png");
  bool guidance=open("workspace");
  auto *results=popup?popup->findChild<QListWidget*>("aftermarket-command-results"):nullptr;
  auto *inspect=popup?popup->findChild<QPushButton*>("aftermarket-command-inspect-keys"):nullptr;
  bool commandRow=false;
  if(results)for(int i=0;i<results->count();++i)
   if(results->item(i)->flags()&Qt::ItemIsEnabled)commandRow|=results->item(i)->text().contains("Workspace");
  check("unprefixed_combined",guidance&&results&&results->count()>=2&&results->item(0)->text()=="Commands & Hotkeys"&&commandRow&&(!inspect||!inspect->isVisible()));
  QKeyEvent tab(QEvent::KeyPress,Qt::Key_Tab,Qt::NoModifier);QApplication::sendEvent(input,&tab);
  check("guidance_switches_without_running",input&&input->text()=="/workspace"&&results&&results->count()>0&&results->item(0)->text().contains("Workspace")&&fired==0);
  if(popup)popup->reject();
  check("source_query",open("@CommandProbeUniqueAlpha"));
  if(popup)popup->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/command-popup.png");
  check("typing_no_effect",!dock->isVisible()&&fired==0);
  enter();
 });
 QTimer::singleShot(1300,qApp,[]{
  check("source_inspected",dock&&dock->isVisible()&&heading()=="CommandProbeUniqueAlpha");
  // Reproduce the dismissed popup, focused launcher and moved OBS window.
  if(popup)popup->reject();
  field->setFocus();
  mainWindow->move(mainWindow->pos()+QPoint(12,18));
  QInputMethodEvent update;
  QApplication::sendEvent(field,&update);
  check("move_does_not_reopen",popup&&!popup->isVisible());
  mainWindow->resize(mainWindow->width()-20,mainWindow->height());
  QInputMethodEvent preedit("a",{});
  QApplication::sendEvent(field,&preedit);
  check("preedit_does_not_reopen",popup&&!popup->isVisible());
  QInputMethodEvent commit;commit.setCommitString("@CommandProbeUniqueAlpha");
  QApplication::sendEvent(field,&commit);
  check("committed_text_opens",popup&&popup->isVisible()&&input&&input->text()=="@CommandProbeUniqueAlpha");
  if(popup)popup->reject();
  obs_sceneitem_select(item,false);obs_sceneitem_select(other,true);
 });
 QTimer::singleShot(2200,qApp,[]{
  check("pin_stable",heading()=="CommandProbeUniqueAlpha");
  auto *pin=dock?dock->findChild<QPushButton*>("aftermarket-inspect-pin"):nullptr;
  if(pin)pin->click();
 });
 QTimer::singleShot(3100,qApp,[]{
  check("follows_selection",heading()=="CommandProbeUniqueBeta");
  auto *transform=dock?dock->findChild<QLabel*>("aftermarket-inspect-transform"):nullptr;
  check("scene_item_context",transform&&transform->text().contains("Position"));
  check("hotkey_query",open("/CommandProbe unique callback"));enter();
 });
 QTimer::singleShot(3600,qApp,[]{
  auto *prompt=mainWindow->findChild<QMessageBox*>("aftermarket-command-confirm");
  check("hotkey_confirmation",prompt&&prompt->isVisible()&&fired==0);
  if(prompt)prompt->button(QMessageBox::No)->click();
 });
 QTimer::singleShot(4100,qApp,[]{
  check("decline_no_execution",fired==0);
  check("hotkey_query_again",open("/CommandProbe unique callback"));enter();
 });
 QTimer::singleShot(4700,qApp,[]{
  auto *prompt=mainWindow->findChild<QMessageBox*>("aftermarket-command-confirm");
  if(prompt)prompt->button(QMessageBox::Yes)->click();
 });
 QTimer::singleShot(5400,qApp,[]{
  check("hotkey_executes_once",fired==1);
  obs_source_remove(second);obs_source_release(second);second=nullptr;
 });
 QTimer::singleShot(6300,qApp,[]{
  // A busy native OBS event loop may deliver the inspector refresh and
  // queued command callback later than a fixed wall-clock timer.
  auto *removedTimer=new QTimer(qApp);
  removedTimer->setInterval(100);
  auto attempts=std::make_shared<int>(0);
  QObject::connect(removedTimer,&QTimer::timeout,qApp,[removedTimer,attempts]{
   if(++*attempts<80 && heading()=="CommandProbeUniqueBeta")return;
   removedTimer->stop();removedTimer->deleteLater();
   check("removed_target_cleared",heading()!="CommandProbeUniqueBeta");
   check("property_query",open("@CommandProbeUniqueAlpha"));
   auto *inspect=popup?popup->findChild<QPushButton*>("aftermarket-command-inspect-keys"):nullptr;
   if(inspect&&inspect->isEnabled())inspect->click();
   auto *schemaTimer=new QTimer(qApp);
   schemaTimer->setInterval(100);
   auto schemaAttempts=std::make_shared<int>(0);
   QObject::connect(schemaTimer,&QTimer::timeout,qApp,[schemaTimer,schemaAttempts]{
    if(++*schemaAttempts<80 && !mainWindow->findChild<QDialog*>("aftermarket-property-schema"))return;
    schemaTimer->stop();schemaTimer->deleteLater();
    auto *dialog=mainWindow->findChild<QDialog*>("aftermarket-property-schema");
    auto *body=dialog?dialog->findChild<QPlainTextEdit*>():nullptr;
    check("property_schema_live",dialog&&dialog->isVisible()&&body&&body->isReadOnly()&&
        body->toPlainText().contains("width [integer]")&&body->toPlainText().contains("320"));
    if(dialog)dialog->close();
    // A standalone plugin dialog opened by a floating dock control should
    // remain a native transient of that dock, not of the OBS main monitor.
    QDialog host(mainWindow);host.resize(300,180);host.show();
    auto *trigger=new QPushButton("Open plugin dialog",&host);trigger->show();
    const auto point=trigger->rect().center();
    QMouseEvent press(QEvent::MouseButtonPress,point,trigger->mapToGlobal(point),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(trigger,&press);
    QDialog orphan;orphan.resize(220,100);orphan.show();QApplication::processEvents();
    check("plugin_dialog_transient",orphan.windowHandle()&&orphan.windowHandle()->transientParent()==host.windowHandle()&&!orphan.parentWidget());
    check("plugin_dialog_on_host_screen",host.screen()->availableGeometry().contains(orphan.frameGeometry()));
    orphan.close();host.close();

    auto *anchor=mainWindow->findChild<QAction*>("aftermarket-tools");
    auto *rhythm=mainWindow->findChild<QAction*>("aftermarket-tools-rhythm-triggers");
    QMenu *tools=nullptr;
    for(auto *menu:mainWindow->findChildren<QMenu*>())
      if(anchor&&menu->actions().contains(anchor)){tools=menu;break;}
    int aftermarketCount=0;
    if(tools)for(auto *action:tools->actions())
      if(action->text().remove('&').startsWith("Aftermarket",Qt::CaseInsensitive))++aftermarketCount;
    check("single_aftermarket_tools_entry",tools&&aftermarketCount==1&&anchor->menu()&&rhythm&&anchor->menu()->actions().contains(rhythm));
    auto inspectRhythm=[](const std::function<void()> &launch){
      bool opened=false;
      QEventLoop loop;
      QTimer watcher;watcher.setInterval(50);
      QObject::connect(&watcher,&QTimer::timeout,&loop,[&]{
        auto *editor=mainWindow->findChild<QDialog*>("aftermarket-rhythm-triggers");
        if(!editor||!editor->isVisible())return;
        auto *grid=editor->findChild<QTableWidget*>();
        opened=grid&&grid->rowCount()==7&&grid->columnCount()==5;
        editor->reject();loop.quit();
      });
      QTimer::singleShot(2500,&loop,&QEventLoop::quit);
      watcher.start();launch();loop.exec();
      return opened;
    };
    if(obs_get_module("jkps")){
     check("rhythm_tools_opens",rhythm&&rhythm->isEnabled()&&inspectRhythm([rhythm]{rhythm->trigger();}));
     check("rhythm_command_opens",inspectRhythm([]{if(open("/rhythm cue triggers"))enter();}));
    }else{
     check("rhythm_tools_hidden",rhythm&&!rhythm->isVisible()&&!rhythm->isEnabled());
     bool hiddenCommand=false;
     if(open("/rhythm cue triggers")){
       auto *results=popup?popup->findChild<QListWidget*>("aftermarket-command-results"):nullptr;
       hiddenCommand=results&&results->count()==1&&!(results->item(0)->flags()&Qt::ItemIsEnabled)&&
          results->item(0)->text().contains("No matching commands");
       if(popup)popup->reject();
     }
     check("rhythm_command_hidden",hiddenCommand);
    }
    if(mainWindow)mainWindow->grab().save(QString::fromUtf8(qgetenv("PRESET_ROOT"))+"/command-center.png");
    if(source){obs_source_remove(source);obs_source_release(source);source=nullptr;}
    mainWindow->close();
   });
   schemaTimer->start();
  });
  removedTimer->start();
 });
}
static void frontend(enum obs_frontend_event e,void*){
 if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(4000,qApp,probe);
}
bool obs_module_load(void){
 hotkey=obs_hotkey_register_frontend("commandprobe.unique","CommandProbe unique callback",key,nullptr);
 obs_frontend_add_event_callback(frontend,nullptr);return true;
}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);if(hotkey!=OBS_INVALID_HOTKEY_ID)obs_hotkey_unregister(hotkey);}
