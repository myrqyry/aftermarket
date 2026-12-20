#include "tools-menu.h"
#include "menu-bar-compact.h"
#include <QApplication>
#include <QMainWindow>
#include <QMenuBar>
#include <QMenu>
#include <QPointer>
#include <iostream>
#define REQUIRE(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
int main(int argc,char **argv){
 QApplication app(argc,argv);
 QMainWindow window;auto *bar=window.menuBar();
 auto *tools=bar->addMenu("Tools");tools->setObjectName("menuTools");
 int nativeInvoked=0;
 auto *native=tools->addAction("Source Dock",[&]{++nativeInvoked;});
 auto *anchor=tools->addAction("Aftermarket");
 auto *other=tools->addAction("Third party");
 QPointer<QAction> safeAnchor=anchor;
 {
  using Menu=augment::ToolsMenu;using Cmd=Menu::Command;
  Menu menu(anchor);
  REQUIRE(tools->actions()==QList<QAction*>({native,anchor,other}));
  REQUIRE(anchor->menu()&&anchor->menu()->objectName()=="aftermarket-tools-menu");
  auto *find=menu.action(Cmd::Find);
  auto *resume=menu.action(Cmd::Resume);
  auto *cue=menu.action(Cmd::CueDeck);REQUIRE(cue&&cue->objectName()=="aftermarket-tools-cue-deck");
  auto *rhythm=menu.action(Cmd::RhythmTriggers);
  REQUIRE(rhythm&&rhythm->objectName()=="aftermarket-tools-rhythm-triggers");
  int rhythmOpened=0;QObject::connect(rhythm,&QAction::triggered,[&]{++rhythmOpened;});
  int invoked=0;QObject::connect(find,&QAction::triggered,[&]{++invoked;});
  menu.setState(true,false);
  REQUIRE(!menu.action(Cmd::Restart)->isEnabled()&&!find->isEnabled()&&!resume->isVisible()&&!menu.action(Cmd::CommandCenter)->isEnabled()&&!menu.action(Cmd::Diagnostics)->isEnabled()&&!menu.action(Cmd::Midi)->isEnabled());
  REQUIRE(!cue->isEnabled()&&!rhythm->isEnabled());
  menu.setState(true,true);
  REQUIRE(cue->isEnabled()&&cue->isVisible()&&rhythm->isEnabled()&&rhythm->isVisible());
  rhythm->trigger();REQUIRE(rhythmOpened==1);
  REQUIRE(find->isEnabled()&&find->isVisible());
  REQUIRE(menu.action(Cmd::Workspace)->isEnabled()&&menu.action(Cmd::Restart)->isEnabled());
  QStringList labels;
  for(auto *a:anchor->menu()->actions())if(a->isVisible()&&!a->isSeparator())labels<<a->text();
  REQUIRE(labels==QStringList({"Workspace","Find Sources…","Command Center…","Emergency restore (Ctrl+Alt+Shift+F12)","Restart OBS…","Plugin diagnostics…","MIDI Control…","Cue Deck…","Rhythm Cue Triggers…"}));
  auto *plugins=menu.action(Cmd::Plugins);
  REQUIRE(plugins&&!plugins->isVisible()&&!plugins->isEnabled());
  int opened=0;
  auto *companion=tools->addAction("Plugin Explorer",[&]{++opened;});
  companion->setObjectName("pluginarium-tools-explorer");
  menu.setPluginExplorer([&]{return augment::findPluginExplorer(tools);});
  REQUIRE(plugins->isVisible()&&plugins->isEnabled());
  plugins->trigger();REQUIRE(opened==1);
  companion->setEnabled(false);
  menu.refreshPluginExplorer();
  REQUIRE(!plugins->isVisible()&&!plugins->isEnabled());
  companion->setEnabled(true);
  auto *duplicate=tools->addAction("Duplicate");
  duplicate->setObjectName(companion->objectName());
  menu.refreshPluginExplorer();REQUIRE(!plugins->isVisible());
  delete duplicate;
  menu.refreshPluginExplorer();REQUIRE(plugins->isEnabled());
  delete companion;
  plugins->trigger();REQUIRE(opened==1);
  menu.refreshPluginExplorer();REQUIRE(!plugins->isVisible());
  bool rhythmAvailable=true;
  menu.setRhythmAvailability([&]{return rhythmAvailable;});
  REQUIRE(rhythm->isVisible()&&rhythm->isEnabled());
  rhythmAvailable=false;menu.refreshRhythmTriggers();
  REQUIRE(!rhythm->isVisible()&&!rhythm->isEnabled());
  rhythmAvailable=true;menu.refreshRhythmTriggers();
  REQUIRE(rhythm->isVisible()&&rhythm->isEnabled());
  find->trigger();REQUIRE(invoked==1);
  augment::MenuBarCompact compact;
  REQUIRE(compact.setEnabled(bar,true));app.processEvents();
  REQUIRE(compact.hamburgerMenu()->actions().contains(tools->menuAction()));
  REQUIRE(tools->actions().contains(anchor));
  REQUIRE(compact.setEnabled(bar,false));
  menu.setState(false,true);
  REQUIRE(resume->isEnabled()&&resume->isVisible()&&anchor->isEnabled()&&!rhythm->isEnabled()&&!rhythm->isVisible());
  for(auto *a:anchor->menu()->actions())if(a!=resume)REQUIRE(!a->isVisible());
  menu.setState(true,true);
  REQUIRE(menu.action(Cmd::Find)==find&&find->isVisible()&&find->isEnabled()&&!resume->isVisible()&&rhythm->isEnabled());
  native->trigger();REQUIRE(nativeInvoked==1);
 }
 REQUIRE(!safeAnchor&&tools->actions()==QList<QAction*>({native,other}));
 std::cout<<"TOOLS_MENU_PASS\n";
}
