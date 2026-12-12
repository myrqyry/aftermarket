#pragma once
#include <QString>
#include "front-audio-controls.h"
#include "command-center.h"
class QMenu;
class QWidget;
namespace augment {
// Named groups are control selections, not additional audio buses.
void populateMixerGroups(QMenu *menu, QWidget *parent, const QString &file);
FrontAudioControls::AdjustmentHistory makeMixerAdjustmentHistory();
QList<CommandChoice> mixerGroupCommands(const QString &file);
bool validateMixerGroupCommand(const QString &file,const QString &id);
bool runMixerGroupCommand(const QString &file,const QString &id);
}
