#pragma once
#include <QPointer>
#include <QList>
#include <QAction>
#include <QMenu>
#include <functional>
namespace augment {
// Optional companion action; reject ambiguous identities.
QAction *findPluginExplorer(QMenu *tools);
// Owns one OBS-registered Tools action and its plugin-owned submenu.
// Never moves or deletes third-party/native actions.
class ToolsMenu final {
public:
    enum class Command { Workspace, Find, CommandCenter, Emergency, Resume, Restart, Diagnostics, Midi, CueDeck, Plugins, RhythmTriggers };
    explicit ToolsMenu(QAction *anchor);
    ~ToolsMenu();
    ToolsMenu(const ToolsMenu&)=delete;
    ToolsMenu& operator=(const ToolsMenu&)=delete;
    QAction *action(Command command)const;
    void setState(bool active,bool frontendReady);
    void setPluginExplorer(std::function<QAction*()> provider);
    void refreshPluginExplorer();
    bool openPluginExplorer();
    void setRhythmAvailability(std::function<bool()> provider);
    void refreshRhythmTriggers();
private:
    QPointer<QAction> anchor_;
    QPointer<QMenu> menu_;
    QList<QPointer<QAction>> actions_,separators_;
    std::function<QAction*()> explorer_;
    std::function<bool()> rhythm_;
    bool active_=false, ready_=false;
};
}
