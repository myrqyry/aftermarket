#include "midi-control.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <iostream>
#include <cmath>
#define CHECK(x) do { if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";return 1;} }while(false)
using namespace augment;
int main(int argc,char**argv){
 QCoreApplication app(argc,argv);
 MidiMapping cc{MidiEventKind::Control,0,7,MidiTarget::Volume,"source-1","Volume"};
 MidiMapping note{MidiEventKind::Note,1,60,MidiTarget::Hotkey,"hotkey:v1:fixture","Hotkey"};
 MidiBindingSet set;set.enabled=true;set.device="controller";set.mappings={cc,note};set.instrument="instrument";
 CHECK(set.valid());
 QTemporaryDir dir;auto path=dir.filePath("midi.json");CHECK(set.save(path));
 auto loaded=MidiBindingSet::load(path);
 CHECK(loaded.enabled&&loaded.device==set.device&&loaded.instrument==set.instrument&&loaded.mappings.size()==2);
 CHECK(loaded.mappings[0].target==MidiTarget::Volume&&loaded.mappings[1].number==60);
 MidiDispatch dispatch;
 CHECK(dispatch.consume(note,{MidiEventKind::Note,1,60,100}));
 CHECK(!dispatch.consume(note,{MidiEventKind::Note,1,60,100}));
 CHECK(!dispatch.consume(note,{MidiEventKind::Note,1,60,0}));
 CHECK(dispatch.consume(note,{MidiEventKind::Note,1,60,100}));
 CHECK(!dispatch.consume(note,{MidiEventKind::Note,0,60,100}));
 MidiMapping toggle{MidiEventKind::Control,0,20,MidiTarget::Mute,"source-1","Mute"};
 CHECK(!dispatch.consume(toggle,{MidiEventKind::Control,0,20,127})); // initial high is not an edge
 CHECK(!dispatch.consume(toggle,{MidiEventKind::Control,0,20,0}));
 CHECK(dispatch.consume(toggle,{MidiEventKind::Control,0,20,64}));
 CHECK(!dispatch.consume(toggle,{MidiEventKind::Control,0,20,127}));
 CHECK(dispatch.consume(cc,{MidiEventKind::Control,0,7,42}));
 CHECK(!dispatch.consume(cc,{MidiEventKind::Control,0,8,42}));
 dispatch.reset();
 CHECK(!dispatch.consume(toggle,{MidiEventKind::Control,0,20,100}));
 auto invalid=cc;invalid.number=128;CHECK(!invalid.valid());
 invalid=cc;invalid.kind=MidiEventKind::Note;CHECK(!invalid.valid());
 set.mappings.append(cc);CHECK(!set.valid()&&!set.save(path));
 CHECK(MidiBindingSet::load(path).mappings.size()==2);
 CHECK(!MidiBindingSet::load(dir.filePath("missing")).enabled);
 dispatch.reset();dispatch.observe({MidiEventKind::Note,1,60,100});
 CHECK(!dispatch.consume(note,{MidiEventKind::Note,1,60,100})); // learned press is consumed
 CHECK(!dispatch.consume(note,{MidiEventKind::Note,1,60,0}));
 CHECK(dispatch.consume(note,{MidiEventKind::Note,1,60,100}));
 QFile malformed(dir.filePath("invalid.json"));CHECK(malformed.open(QIODevice::WriteOnly));
 CHECK(malformed.write(R"({"version":1,"enabled":true,"device":"x","instrument":"","mappings":[{"kind":0,"channel":15,"number":128,"target":0,"identity":"x","label":"x"}]})")>0);
 malformed.close();CHECK(!MidiBindingSet::load(malformed.fileName()).enabled&&MidiBindingSet::load(malformed.fileName()).mappings.isEmpty());
 CHECK(midiStatus({MidiEventKind::Note,4,60,0})==0x84);
 CHECK(midiStatus({MidiEventKind::Bend,4,127,127})==0xe4);
 std::cout<<"MIDI_CONTROL_PASS\n";
}
