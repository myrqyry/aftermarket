#pragma once
#include <QString>
namespace augment {
// The MIDI store is scoped to the exact scene collection name.
QString midiSettingsFileName(const QString &collection);
// Move the complete previous configuration, including unknown files and
// the safe-mode marker, before constructing any persistent UI services.
bool prepareConfigIdentity(const QString &folder,QString *error);
}
