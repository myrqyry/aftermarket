#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QAction>
#include <QMenu>
#include <QListWidget>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTabBar>
#include <QCursor>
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
#include <QImage>
#include <QStyleOptionViewItem>
#include <QPainter>
OBS_DECLARE_MODULE()
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"FAMILY_SETTINGS %s=%d",name,ok);}
static QMainWindow *window=nullptr;
static bool tabInkMatches(QTabWidget *tabs){
 bool ok=true;auto *bar=tabs->tabBar();
 for(int i=0;i<tabs->count();++i){
  tabs->setCurrentIndex(i);QCursor::setPos(tabs->currentWidget()->mapToGlobal(tabs->currentWidget()->rect().center()));QTest::qWait(100);
  const auto rect=bar->tabRect(i);
  if(!bar->rect().contains(rect)){ok=false;continue;}
  const auto icon=tabs->tabIcon(i).pixmap(16,16).toImage();
  QColor ink;int maxAlpha=0;
  for(int y=0;y<icon.height();++y)for(int x=0;x<icon.width();++x){
   const auto c=icon.pixelColor(x,y);if(c.alpha()>maxAlpha){maxAlpha=c.alpha();ink=c;}
  }
  const auto actual=bar->grab(rect).toImage();
  actual.save(qEnvironmentVariable("PRESET_ROOT")+"/subtab-"+tabs->tabText(i)+".png");
  int glyph=0,label=0;
  for(int y=2;y<actual.height()-2;++y)for(int x=2;x<actual.width()-2;++x){
   const auto c=actual.pixelColor(x,y);
   if(qAbs(c.red()-ink.red())<=12&&qAbs(c.green()-ink.green())<=12&&qAbs(c.blue()-ink.blue())<=12){
    if(x<22)++glyph;else if(x>=25)++label;
   }
  }
  blog(LOG_INFO,"FAMILY_DETAIL subtab=%s ink=%s glyph=%d label=%d",qPrintable(tabs->tabText(i)),qPrintable(ink.name()),glyph,label);
  ok&=maxAlpha>200&&glyph>2&&label>2;
 }
 return ok;
}
static void inspect(){
 QDialog *dialog=nullptr;
 for(auto *w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicSettings")&&w->isVisible())dialog=qobject_cast<QDialog*>(w);
 if(!dialog){check("native_dialog",false);window->close();return;}
 auto *nav=dialog->findChild<QListWidget*>("listWidget");auto *stack=dialog->findChild<QStackedWidget*>("settingsPages");
 auto am=nav->findItems("Aftermarket",Qt::MatchExactly),lab=nav->findItems("Live Latent Lab",Qt::MatchExactly);
 check("native_entries",am.size()==1&&lab.size()==1&&nav->count()==stack->count());
 if(am.size()!=1||lab.size()!=1){dialog->reject();window->close();return;}
 // Paint the actual native rows in both selection states. The left
 // decoration area must contain the same ink as the scoped row palette.
 // Exclude row backgrounds by requiring several solid glyph pixels.
 bool inkMatches=true,pluginsPresent=!qEnvironmentVariableIsSet("SETTINGS_EXPECT_PLUGINARIUM")||qEnvironmentVariable("SETTINGS_EXPECT_PLUGINARIUM").isEmpty();
 const auto root=qEnvironmentVariable("PRESET_ROOT");
 dialog->resize(1040,720);QTest::qWait(100);
 for(int row=0;row<nav->count();++row){
   auto *item=nav->item(row);
   if(item->text()=="Plugins")pluginsPresent=true;
   if(item->icon().isNull()){inkMatches=false;continue;}
   bool both=true;
   for(bool selected:{false,true}){
     nav->setCurrentRow(selected?row:(row+1)%nav->count());QTest::qWait(25);
     const QRect r=nav->visualItemRect(item);
     const auto im=nav->viewport()->grab().toImage();
     const QColor ink=nav->palette().color(selected?QPalette::HighlightedText:QPalette::Text);
     int solid=0;
     // Settings rows reserve a leading 16px glyph before their text.
     const auto box=QRect(r.left()+8,r.top()+2,26,r.height()-4).intersected(im.rect());
     for(int y=box.top();y<=box.bottom();++y)for(int x=box.left();x<=box.right();++x){
       const auto c=im.pixelColor(x,y);
       if(std::abs(c.red()-ink.red())<=2&&std::abs(c.green()-ink.green())<=2&&std::abs(c.blue()-ink.blue())<=2)++solid;
     }
     blog(LOG_INFO,"FAMILY_DETAIL nav=%s selected=%d ink=%s solid=%d",qPrintable(item->text()),selected,qPrintable(ink.name()),solid);
     both&=solid>=3;
     if(item->text()=="Appearance"||item->text()=="Plugins"||item->text()=="Aftermarket")
       nav->viewport()->grab().save(root+QString("/nav-%1-%2.png").arg(item->text()).arg(selected));
   }
   inkMatches&=both;
 }
 check("settings_navigation_ink",inkMatches);
 if(qEnvironmentVariableIsSet("SETTINGS_HOVER_INK")){
   const QColor expected(qEnvironmentVariable("SETTINGS_HOVER_INK"));
   bool pass=expected.isValid();
   for(auto *item:{nav->item(0),am.first(),lab.first()}){
     nav->setCurrentRow((nav->row(item)+1)%nav->count());
     nav->scrollToItem(item);QTest::qWait(40);
     const auto r=nav->visualItemRect(item);
     QCursor::setPos(nav->viewport()->mapToGlobal(r.center()));QTest::qWait(150);
     const auto im=nav->viewport()->grab().toImage();
     int glyph=0,label=0;
     for(int y=r.top()+2;y<r.bottom()-1;++y)for(int x=r.left()+8;x<r.right()-3;++x){
       if(!im.rect().contains(x,y))continue;
       const auto c=im.pixelColor(x,y);
       // Small native text uses antialiasing; retain exact-ish glyph
       // checks while allowing a bounded blend tolerance for text.
       const int delta=qMax(qAbs(c.red()-expected.red()),qMax(qAbs(c.green()-expected.green()),qAbs(c.blue()-expected.blue())));
       if(x<r.left()+32&&delta<=3)++glyph;
       else if(x>r.left()+36&&delta<=12)++label;
     }
     blog(LOG_INFO,"FAMILY_DETAIL hover=%s expected=%s glyph=%d label=%d",qPrintable(item->text()),qPrintable(expected.name()),glyph,label);
     im.save(root+"/hover-"+item->text()+".png");
     pass&=glyph>2&&label>2;
   }
   QCursor::setPos(stack->mapToGlobal(stack->rect().center()));QTest::qWait(100);
   check("settings_hover_ink",pass);
 }

 check("pluginarium_entry_if_requested",pluginsPresent);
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
 if(qEnvironmentVariableIntValue("SETTINGS_SUBTAB_TEST")==1){
   dialog->resize(1500,760);QTest::qWait(100);
   const bool amMatch=after&&tabInkMatches(after);
   nav->setCurrentItem(lab.first());QTest::qWait(100);
   const bool labMatch=tabInkMatches(tabs);check("subtab_ink_matches_text",amMatch&&labMatch);
 }

 nav->setCurrentItem(lab.first());auto *apply=dialog->findChild<QDialogButtonBox*>("buttonBox")->button(QDialogButtonBox::Apply);
 bool clean=!apply->isEnabled();check("clean_on_open",clean);
 dialog->reject();QTimer::singleShot(250,qApp,[]{window->close();});
}
static void start(){
 window=static_cast<QMainWindow*>(obs_frontend_get_main_window());
 window->resize(1450,820);
 QTest::qWait(250);
 const bool expected=qEnvironmentVariableIntValue("SETTINGS_EXPECT_PLUGINARIUM")==1;
 auto *tools=window->findChild<QMenu*>("aftermarket-tools-menu");
 if(tools)QMetaObject::invokeMethod(tools,"aboutToShow",Qt::DirectConnection);
 auto *shortcut=tools?tools->findChild<QAction*>("aftermarket-tools-plugins"):nullptr;
 check("pluginarium_shortcut_availability",shortcut&&shortcut->isEnabled()==expected&&shortcut->isVisible()==expected);
 auto visibleExplorer=[]()->QDialog*{
  for(auto *d:window->findChildren<QDialog*>())
   if(d->isVisible()&&d->findChild<QTabWidget*>("pluginarium-tabs"))return d;
  return nullptr;
 };
 if(expected){
  if(shortcut&&shortcut->isEnabled())shortcut->trigger();
  for(int i=0;i<30&&!visibleExplorer();++i)QTest::qWait(50);
  auto *explorer=visibleExplorer();
  check("pluginarium_shortcut_opens_explorer",explorer!=nullptr);
  if(explorer)explorer->close();
  QTest::qWait(250);
 }
 auto *command=tools?tools->findChild<QAction*>("aftermarket-tools-command-center"):nullptr;
 if(command)command->trigger();
 auto *popup=window->findChild<QDialog*>("aftermarket-command-popup");
 for(int i=0;i<30&&popup&&!popup->isVisible();++i)QTest::qWait(50);
 auto *input=popup?popup->findChild<QLineEdit*>("aftermarket-command-input"):nullptr;
 auto *results=popup?popup->findChild<QListWidget*>("aftermarket-command-results"):nullptr;
 if(input)input->setText("/Open Plugin Manager");
 blog(LOG_INFO,"FAMILY_DETAIL command=%d enabled=%d popup=%d visible=%d input=%d results=%d count=%d",bool(command),command&&command->isEnabled(),bool(popup),popup&&popup->isVisible(),bool(input),bool(results),results?results->count():-1);
 if(results)for(int i=0;i<results->count();++i)blog(LOG_INFO,"FAMILY_DETAIL command result=%s",qPrintable(results->item(i)->text()));
 const bool found=results&&results->count()==1&&results->item(0)->text().contains("Pluginarium");
 check("pluginarium_command_availability",popup&&popup->isVisible()&&input&&results&&(expected?found:results->count()==0));
 if(expected){
  if(found&&input)QMetaObject::invokeMethod(input,"returnPressed",Qt::DirectConnection);
  for(int i=0;i<30&&!visibleExplorer();++i)QTest::qWait(50);
  auto *explorer=visibleExplorer();
  check("pluginarium_command_opens_explorer",explorer!=nullptr);
  if(explorer)explorer->close();
 }
 if(popup)popup->hide();
 auto *action=window->findChild<QAction*>("action_Settings");if(!action){check("native_action",false);window->close();return;}QTimer::singleShot(800,qApp,inspect);action->trigger();}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1200,qApp,start);}
bool obs_module_load(){obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
