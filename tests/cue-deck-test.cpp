#include "cue-deck.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QEventLoop>
#include <QTimer>
#include <QPointer>
#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QTreeWidget>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <iostream>

#define REQUIRE(cond) do { if(!(cond)){std::cerr<<"FAIL "<<__LINE__<<": "<<#cond<<"\n";return 1;} }while(false)
static void waitMs(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
int main(int argc,char **argv) {
 QApplication app(argc,argv);
 using namespace augment;
 QTemporaryDir temp;REQUIRE(temp.isValid());
 const QString path=temp.filePath("cue-deck.json");
 QList<QString> executed;
 QList<CueChoice> layouts{{"layout-a","Gaming","Workspaces"}};
 QList<CueChoice> hotkeys{{"hotkey:v1:move-A","Start Move Source","Sources · Game"},
                          {"hotkey:v1:studio","Switch Studio Mode","OBS"}};
 bool allow=true;
 auto listLayouts=[&]{return layouts;};
 auto listHotkeys=[&]{return hotkeys;};
 auto runLayout=[&](const QString &target){executed.append("layout:"+target);return allow;};
 auto runHotkey=[&](const QString &target){executed.append("key:"+target);return allow;};
 CueDeck deck(path,listLayouts,runLayout,listHotkeys,runHotkey);
 REQUIRE(deck.cues().isEmpty());
 QString error;
 REQUIRE(deck.addCue("  ",{},&error).isEmpty()&&error=="Cue name is required.");
 REQUIRE(deck.addCue(QString(140,'x')).isEmpty());
 const auto id=deck.addCue("Going Live");
 REQUIRE(!id.isEmpty());
 REQUIRE(deck.addCue("going live",{},&error).isEmpty()&&error.contains("already exists"));
 REQUIRE(!deck.updateCue(id,"Too long",QList<CueStep>(5,CueStep{"wait",{},30000}),&error)&&error.contains("120 seconds"));
 REQUIRE(deck.updateCue(id,"Broken",{{"layout","missing",0}}));
 REQUIRE(!deck.updateCue(id,"Broken",{{"hotkey","",0}}));
 REQUIRE(!deck.updateCue(id,"Broken",{{"wait","",30001}},&error)&&error.contains("Step 1"));
 REQUIRE(!deck.updateCue(id,"Broken",{{"unknown","x",0}}));
 REQUIRE(!deck.updateCue(id,"Broken",{{"wait","x",20}}));
 REQUIRE(deck.updateCue(id,"Go Live",{{"layout","layout-a",0},
                                    {"wait","",20},{"hotkey","hotkey:v1:move-A",0}}));
 REQUIRE(deck.cues().size()==1&&deck.cues()[0].steps.size()==3);
 REQUIRE(deck.save());
 CueDeck restored(path,listLayouts,runLayout,listHotkeys,runHotkey);
 REQUIRE(restored.cues().size()==1);
 REQUIRE(restored.cues()[0].id==id&&restored.cues()[0].name=="Go Live");
 // Preflight prevents partially applying a cue when any step is unavailable.
 layouts.clear();
 REQUIRE(!restored.run(id));
 REQUIRE(executed.isEmpty());
 REQUIRE(restored.status().contains("unavailable",Qt::CaseInsensitive));
 layouts.append({"layout-a","Gaming","Workspaces"});
 hotkeys.clear();
 REQUIRE(!restored.run(id));REQUIRE(executed.isEmpty());
 hotkeys.append({"hotkey:v1:move-A","Start Move Source","Sources · Game"});
 REQUIRE(restored.run(id));
 REQUIRE(restored.running());
 REQUIRE(!restored.run(id));
 waitMs(85);
 REQUIRE(!restored.running());
 REQUIRE(executed==QStringList({"layout:layout-a","key:hotkey:v1:move-A"}));
 REQUIRE(restored.status().contains("dispatched",Qt::CaseInsensitive));
 executed.clear();
 REQUIRE(restored.run(id));
 REQUIRE(executed.size()==1);
 restored.cancel();
 waitMs(85);
 REQUIRE(executed.size()==1&&!restored.running());
 executed.clear();
 REQUIRE(restored.updateCue(id,"Failures",{{"layout","layout-a",0},{"hotkey","hotkey:v1:move-A",0}}));
 allow=false;
 REQUIRE(restored.run(id));
 waitMs(25);
 REQUIRE(executed.size()==1);
 REQUIRE(!restored.running()&&restored.status().contains("failed",Qt::CaseInsensitive));
 allow=true;
 REQUIRE(restored.removeCue(id));
 REQUIRE(!restored.run(id));
 REQUIRE(!restored.removeCue(id));
 auto *manager=restored.createPage(nullptr);
 REQUIRE(manager);
 REQUIRE(manager->objectName()=="aftermarket-cue-deck-manager");
 REQUIRE(manager->findChild<QListWidget*>("aftermarket-cue-list"));
 REQUIRE(manager->findChild<QPushButton*>("aftermarket-cue-run"));
 // Drive the real editor and picker; adding a hotkey never dispatches it.
 hotkeys.append({"hotkey:v1:studio","Switch Studio Mode","OBS"});
 bool validationPassed=false;
 QTimer validate;validate.setInterval(10);
 int validationStage=0;
 QObject::connect(&validate,&QTimer::timeout,&app,[&]{
  auto *dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
  if(!dialog)return;
  if(validationStage==0){
   auto *buttons=dialog->findChild<QDialogButtonBox*>();
   if(!buttons){validate.stop();dialog->reject();return;}
   validationStage=1;
   QTimer::singleShot(0,buttons,[buttons]{buttons->button(QDialogButtonBox::Save)->click();});
  }else if(validationStage==1){
   auto *box=qobject_cast<QMessageBox*>(dialog);
   validationPassed=box&&box->text()=="Cue name is required.";
   validationStage=2;dialog->accept();
  }else if(validationStage==2){validate.stop();dialog->reject();}
 });
 validate.start();
 for(auto *b:manager->findChildren<QPushButton*>())if(b->text()=="New cue"){b->click();break;}
 validate.stop();
 REQUIRE(validationPassed&&restored.cues().isEmpty());
 bool pickerPassed=false;
 QTimer drive;
 drive.setInterval(10);
 int stage=0;
 QObject::connect(&drive,&QTimer::timeout,&app,[&]{
  auto *dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
  if(!dialog)return;
  if(stage==0){
   auto *name=dialog->findChild<QLineEdit*>("aftermarket-cue-name");
   if(!name){dialog->reject();drive.stop();return;}
   name->setText("Picker fixture");
   for(auto *b:dialog->findChildren<QPushButton*>())if(b->text()=="+ Hotkey"){
    stage=1;QTimer::singleShot(0,b,[b]{b->click();});return;
   }
  }else if(stage==1){
   auto *tree=dialog->findChild<QTreeWidget*>("aftermarket-choice-tree");
   auto *search=dialog->findChild<QLineEdit*>("aftermarket-choice-search");
   auto *buttons=dialog->findChild<QDialogButtonBox*>();
   stage=2;
   if(!tree||!search||!buttons){dialog->reject();return;}
   auto *ok=buttons->button(QDialogButtonBox::Ok);
   search->setText("Studio");
   QTreeWidgetItem *match=nullptr;
   for(int i=0;i<tree->topLevelItemCount();++i){
    auto *group=tree->topLevelItem(i);
    for(int j=0;j<group->childCount();++j)if(!group->isHidden()&&!group->child(j)->isHidden())match=group->child(j);
   }
   if(!match||!ok){dialog->reject();return;}
   tree->setCurrentItem(match);
   search->setText("no such action");
   const bool blocked=!ok->isEnabled();
   search->setText("studio");tree->setCurrentItem(match);
   pickerPassed=blocked&&ok->isEnabled()&&match->text(0).contains("Studio");
   ok->click();
  }else if(stage==2){
   drive.stop();
   auto *steps=dialog->findChild<QListWidget*>("aftermarket-cue-steps");
   auto *buttons=dialog->findChild<QDialogButtonBox*>();
   pickerPassed=pickerPassed&&steps&&steps->count()==1&&buttons;
   if(pickerPassed)buttons->button(QDialogButtonBox::Save)->click();else dialog->reject();
  }
 });
 executed.clear();drive.start();
 for(auto *b:manager->findChildren<QPushButton*>())if(b->text()=="New cue"){b->click();break;}
 drive.stop();
 REQUIRE(pickerPassed&&executed.isEmpty()&&restored.cues().size()==1);
 REQUIRE(restored.cues().first().steps.first().target=="hotkey:v1:studio");
 REQUIRE(restored.removeCue(restored.cues().first().id));
 delete manager;
 // Typed Soma blocks are validated at preflight and execute through the
 // optional provider, never through the hotkey dispatcher.
 const QString recipe=R"({"version":1,"collection":"Fixture","steps":[{"op":"set_input_mute","uuid":"input","name":"Mic","owner":"","owner_name":"","item_id":"0","value":true}]})";
 int checks=0,applies=0;bool available=false,verified=true;
 restored.setRecipeDispatch([&](const QString &payload,bool apply){
     if(payload!=recipe)return QString("Wrong recipe");
     if(apply)++applies;else ++checks;
     if(!available)return QString("Provider unavailable");
     return apply&&!verified?QString("Readback unverified"):QString{};
 });
 const auto typed=restored.addCue("Typed",{{"soma_recipe_v1",recipe,0},{"hotkey","hotkey:v1:move-A",0}});
 REQUIRE(!typed.isEmpty());
 executed.clear();
 REQUIRE(!restored.run(typed)&&checks==0&&applies==0);
 REQUIRE(!restored.run(typed,true)&&checks==1&&applies==0&&executed.isEmpty());
 available=true;verified=false;
 REQUIRE(restored.run(typed,true)&&applies==1&&executed.isEmpty()&&restored.status().contains("Readback"));
 verified=true;
 REQUIRE(restored.run(typed,true)&&applies==2&&executed.size()==1);
 REQUIRE(restored.reload()&&restored.cues().size()==1&&restored.cues()[0].steps[0].target==recipe);
 REQUIRE(restored.removeCue(typed));
 REQUIRE(restored.addCue("Invalid",{{"soma_recipe_v1","{}",0}}).isEmpty());
 // Native steps are scoped, validated before any dispatch and revalidated after waits.
 const QString scene="11111111-1111-4111-8111-111111111111",mic="22222222-2222-4222-8222-222222222222";
 const QString group="mixer-group:"+QString(64,'a')+":gain-up";
 QString scope="Fixture";bool micPresent=true;QStringList nativeCalls;
 restored.setNativeActions([&]{
    QList<NativeCueChoice> choices{{{"scene",scene,0,scope},"Switch scene","Scenes"},
        {{"mixer_group",group,0,scope},"Raise group 3 dB","Mixer groups"}};
    if(micPresent)choices.append({{"source_mute",mic+":unmute",0,scope},"Unmute mic","Audio"});
    return choices;
 },[&](const CueStep &step,bool apply)->QString{
    if(step.collection!=scope)return "Wrong collection";
    if(step.type=="source_mute"&&!micPresent)return "Missing audio source";
    if(apply)nativeCalls.append(step.type);
    return {};
 });
 REQUIRE(restored.addCue("Invalid scene",{{"scene","wrong",0,"Fixture"}}).isEmpty());
 REQUIRE(restored.addCue("Unscoped",{{"scene",scene,0}}).isEmpty());
 REQUIRE(restored.addCue("Invalid mute",{{"source_mute",mic+":bad",0,"Fixture"}}).isEmpty());
 const auto native=restored.addCue("Native",{{"scene",scene,0,"Fixture"},{"wait",{},20},
      {"source_mute",mic+":unmute",0,"Fixture"},{"mixer_group",group,0,"Fixture"}});
 REQUIRE(!native.isEmpty()&&restored.reload()&&restored.cues().first().steps.first().collection=="Fixture");
 micPresent=false;REQUIRE(!restored.run(native)&&nativeCalls.isEmpty());
 micPresent=true;scope="Other";REQUIRE(!restored.run(native)&&nativeCalls.isEmpty());
 scope="Fixture";REQUIRE(restored.run(native)&&restored.running()&&nativeCalls==QStringList{"scene"});
 micPresent=false;waitMs(85);REQUIRE(!restored.running()&&nativeCalls.size()==1&&restored.status().contains("Missing audio source"));
 micPresent=true;nativeCalls.clear();REQUIRE(restored.run(native));waitMs(85);
 REQUIRE(!restored.running()&&nativeCalls==QStringList({"scene","source_mute","mixer_group"}));
 REQUIRE(restored.removeCue(native));
 // Invalid disk JSON and oversized files may not replace already-loaded data.
 const auto savedId=restored.addCue("Saved");
 REQUIRE(restored.save());
 QFile file(path);
 REQUIRE(file.open(QIODevice::WriteOnly|QIODevice::Truncate));
 file.write("{ malformed");file.close();
 REQUIRE(!restored.reload());
 REQUIRE(restored.cues().size()==1&&restored.cues()[0].id==savedId);
 std::cout<<"AFTERMARKET_CUE_DECK_MODEL_PERSIST_RUN_PASS=1\n";
}
