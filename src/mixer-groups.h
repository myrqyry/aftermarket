#pragma once
#include <QString>
#include "front-audio-controls.h"
class QMenu;
class QWidget;
namespace augment {
// Named groups are control selections, not additional audio buses.
void populateMixerGroups(QMenu *menu, QWidget *parent, const QString &file);
FrontAudioControls::AdjustmentHistory makeMixerAdjustmentHistory();
}
