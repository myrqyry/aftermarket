#pragma once
#include "command-center.h"
#include <obs.h>
#include <QByteArray>
#include <QHash>
#include <memory>

namespace augment {
struct SourceAction {QString id,label;QString nativeButton;};
QList<SourceAction> parseSourceActions(const QByteArray &json);
// Optional explicit provider action; never invoke other discovered actions.
bool sourcePanelAvailable(obs_source_t *source);
bool openSourcePanel(obs_source_t *source);

// GUI-thread-only, transient catalog. A command token cannot outlive its
// discovery snapshot, its source identity, or the active scene collection.
class SourceActionCatalog {
public:
    QList<CommandChoice> discover(const QString &collection);
    bool run(const QString &token,const QString &collection) const;
    void clear(){targets_.clear();collection_.clear();}
private:
    struct Target {
        std::shared_ptr<obs_weak_source_t> weak;
        std::shared_ptr<obs_weak_source_t> parent; // set only for an attached filter
        SourceAction action;
    };
    QHash<QString,Target> targets_;
    QString collection_;
};
}
