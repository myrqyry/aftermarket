#pragma once
#include <QString>
#include <QList>
#include <QHash>
#include <array>
#include <memory>
namespace augment {
enum class MidiEventKind { Note, Control, Bend, Program, Pressure, PolyPressure };
enum class MidiTarget { Hotkey, Volume, Mute };
struct MidiEvent {
    MidiEventKind kind; int channel,number,value;
    bool valid() const;
};
int midiStatus(const MidiEvent &);
struct MidiMapping {
    MidiEventKind kind; int channel,number;
    MidiTarget target; QString identity,label;
    bool valid() const;
    bool matches(const MidiEvent &) const;
};
struct MidiBindingSet {
    bool enabled=false;
    QString device,instrument;
    QList<MidiMapping> mappings;
    bool valid() const;
    bool save(const QString &path) const;
    static MidiBindingSet load(const QString &path);
};
class MidiDispatch {
public:
    // Called once for each mapping that can match a message. The persisted
    // set forbids duplicate input keys, so edge state is never consumed twice.
    bool consume(const MidiMapping &,const MidiEvent &);
    void observe(const MidiEvent &);
    void reset(){edges_.clear();}
private:
    QHash<int,bool> edges_;
};
struct MidiDevice {QString identity,label;int client,port;};
class MidiInput {
public:
    MidiInput();
    ~MidiInput();
    bool available() const;
    QList<MidiDevice> devices() const;
    // Stable name pair, not transient ALSA client number. Ambiguous names
    // fail closed. Only this explicitly selected port can send events.
    bool connectDevice(const QString &identity);
    void disconnectDevice();
    bool connected() const;
    QList<MidiEvent> drain(bool *overflow=nullptr);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
