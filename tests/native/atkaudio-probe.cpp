#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QLineEdit>
#include <QListWidget>
#include <QDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QMouseEvent>
#include <QProcess>
#include <QTest>
OBS_DECLARE_MODULE()
static void check(const char*n,bool pass){blog(pass?LOG_INFO:LOG_ERROR,"ATKCHECK %s=%d",n,pass);}
static QString windows(){
 QProcess proc;proc.start("xwininfo",{"-root","-tree"});if(!proc.waitForFinished(2000))return {};
 return QString::fromUtf8(proc.readAllStandardOutput());
}
static void run(){
 auto*m=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 auto*field=m->findChild<QLineEdit*>("aftermarket-command-center");
 auto*owner=obs_source_create("ffmpeg_source","Companion audio fixture",nullptr,nullptr);
 auto*filter=owner?obs_source_create_private("atkaudio_plugin_host2","Companion VST fixture",nullptr):nullptr;
 if(filter)obs_source_filter_add(owner,filter);
 auto*props=filter?obs_source_properties(filter):nullptr;
 auto*button=props?obs_properties_get(props,"open_filter_graph"):nullptr;
 check("installed_graph_instance",owner&&filter&&obs_filter_get_parent(filter)==owner&&button&&obs_property_get_type(button)==OBS_PROPERTY_BUTTON);
 if(props)obs_properties_destroy(props);
 if(!owner||!filter||!field){if(filter)obs_source_release(filter);if(owner)obs_source_release(owner);m->close();return;}
 m->resize(1500,900);QTest::qWait(250);
 auto before=windows();
 auto search=[&](){
  auto p=field->rect().center();QMouseEvent ev(QEvent::MouseButtonPress,p,field->mapToGlobal(p),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(field,&ev);
  auto*popup=m->findChild<QDialog*>("aftermarket-command-popup");
  auto*input=popup?popup->findChild<QLineEdit*>("aftermarket-command-input"):nullptr;
  if(!input||!popup->isVisible())return false;
  input->setText("/Open atkAudio filter graph");
  auto*results=popup->findChild<QListWidget*>("aftermarket-command-results");
  if(!results||results->count()!=1)return false;
  QMetaObject::invokeMethod(input,"returnPressed",Qt::DirectConnection);
  QTest::qWait(200);return true;
 };
 check("command_discovered",search());
 auto*confirm=m->findChild<QMessageBox*>("aftermarket-command-confirm");
 check("explicit_confirmation",confirm&&confirm->isVisible());
 if(confirm)confirm->button(QMessageBox::No)->click();
 QTest::qWait(350);
 check("decline_no_editor",windows()==before||!windows().contains("PluginHost2",Qt::CaseInsensitive));
 check("command_rediscovered",search());
 confirm=m->findChild<QMessageBox*>("aftermarket-command-confirm");
 if(confirm)confirm->button(QMessageBox::Yes)->click();
 QTest::qWait(1300);
 auto after=windows();
 blog(LOG_INFO,"ATKDETAIL X11 before:\n%s",qPrintable(before));
 blog(LOG_INFO,"ATKDETAIL X11 after:\n%s",qPrintable(after));
 // Match actual JUCE window title from the installed module, not a status label.
 bool editor=after.contains("PluginHost2",Qt::CaseInsensitive)&&!before.contains("PluginHost2",Qt::CaseInsensitive);
 check("editor_window",editor);
 // Close through the reviewed native property action, not keyboard/window guessing.
 props=obs_source_properties(filter);
 if(auto*close=props?obs_properties_get(props,"close_filter_graph"):nullptr)if(obs_property_get_type(close)==OBS_PROPERTY_BUTTON)obs_property_button_clicked(close,filter);
 if(props)obs_properties_destroy(props);
 obs_source_filter_remove(owner,filter);obs_source_release(filter);obs_source_release(owner);
 QTest::qWait(300);m->close();
}
static void event(obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(4500,qApp,run);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
