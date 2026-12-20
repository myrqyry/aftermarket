#include "tools-menu.h"
namespace augment {
QAction *findPluginExplorer(QMenu *tools){
    QAction *match=nullptr;
    if(!tools)return nullptr;
    for(auto *action:tools->actions()){
        if(action->objectName()!=QStringLiteral("pluginarium-tools-explorer"))continue;
        if(match)return nullptr;
        match=action;
    }
    return match&&match->isEnabled()&&match->isVisible()&&!match->menu()?match:nullptr;
}
ToolsMenu::ToolsMenu(QAction *anchor):anchor_(anchor){
    if(!anchor)return;
    menu_=new QMenu("Aftermarket",qobject_cast<QWidget*>(anchor->parent()));
    menu_->setObjectName("aftermarket-tools-menu");
    anchor->setObjectName("aftermarket-tools");
    anchor->setMenu(menu_);
    auto add=[this](const QString &name,const QString &id){
        auto *action=menu_->addAction(name);
        action->setObjectName("aftermarket-tools-"+id);
        action->setMenuRole(QAction::NoRole);
        actions_.append(action);
    };
    add("Workspace","workspace");
    add("Find Sources…","find");
    add("Command Center…","command-center");
    separators_.append(menu_->addSeparator());
    add("Emergency restore (Ctrl+Alt+Shift+F12)","emergency");
    add("Resume UI customizations","resume");
    add("Restart OBS…","restart");
    add("Plugin diagnostics…","diagnostics");
    add("MIDI Control…","midi");
    add("Cue Deck…","cue-deck");
    add("Plugin Manager…","plugins");
    add("Rhythm Cue Triggers…","rhythm-triggers");
    QObject::connect(action(Command::Plugins),&QAction::triggered,menu_,[this]{openPluginExplorer();});
    QObject::connect(menu_,&QMenu::aboutToShow,menu_,[this]{refreshPluginExplorer();refreshRhythmTriggers();});
    setState(false,false);
}
ToolsMenu::~ToolsMenu(){
    if(anchor_)anchor_->setMenu(nullptr);
    delete menu_.data();
    delete anchor_.data();
}
QAction *ToolsMenu::action(Command command)const{
    const auto index=static_cast<int>(command);
    return index>=0&&index<actions_.size()?actions_.at(index).data():nullptr;
}
void ToolsMenu::setPluginExplorer(std::function<QAction*()> provider){
    explorer_=std::move(provider);
    refreshPluginExplorer();
}
void ToolsMenu::refreshPluginExplorer(){
    if(auto *a=action(Command::Plugins)){
        const bool available=active_&&ready_&&explorer_&&explorer_();
        a->setVisible(available);
        a->setEnabled(available);
    }
}
bool ToolsMenu::openPluginExplorer(){
    if(!active_||!ready_||!explorer_)return false;
    auto *target=explorer_();
    if(!target||!target->isEnabled()||!target->isVisible())return false;
    target->trigger();
    return true;
}
void ToolsMenu::setRhythmAvailability(std::function<bool()> provider){
    rhythm_=std::move(provider);
    refreshRhythmTriggers();
}
void ToolsMenu::refreshRhythmTriggers(){
    if(auto *a=action(Command::RhythmTriggers)){
        const bool available=active_&&ready_&&(!rhythm_||rhythm_());
        a->setVisible(available);
        a->setEnabled(available);
    }
}
void ToolsMenu::setState(bool active,bool frontendReady){
    active_=active;ready_=frontendReady;
    for(int i=0;i<actions_.size();++i){
        auto *a=actions_[i].data();if(!a)continue;
        const bool resume=i==static_cast<int>(Command::Resume);
        const bool needsReady=i==static_cast<int>(Command::Find)||i==static_cast<int>(Command::Workspace)||i==static_cast<int>(Command::CommandCenter)||i==static_cast<int>(Command::Restart)||i==static_cast<int>(Command::Diagnostics)||i==static_cast<int>(Command::Midi)||i==static_cast<int>(Command::CueDeck)||i==static_cast<int>(Command::RhythmTriggers);
        a->setVisible(resume?!active:active);
        a->setEnabled(resume?!active:active&&(!needsReady||frontendReady));
    }
    for(const auto &separator:separators_)if(separator)separator->setVisible(active);
    if(anchor_)anchor_->setEnabled(true);
    refreshPluginExplorer();
    refreshRhythmTriggers();
}
}
