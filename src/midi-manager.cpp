#include "midi-manager.h"
#include <obs.h>
#include <obs-audio-controls.h>
#include <QDialog>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QHBoxLayout>
#include "config-identity.h"
#include <QDir>
#include <QSignalBlocker>
#include <QAbstractItemView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
namespace augment {
namespace {
using Source=std::unique_ptr<obs_source_t,decltype(&obs_source_release)>;
Source getSource(const QString &id){
    Source s(obs_get_source_by_uuid(id.toUtf8().constData()),obs_source_release);
    if(s&&(obs_source_removed(s.get())||obs_obj_is_private(s.get())))s.reset();
    return s;
}
bool instrumentSource(obs_source_t *s){
    if(!s)return false;
    const auto id=QString::fromUtf8(obs_source_get_unversioned_id(s));
    return id=="hyperdsp_midi_instrument"||id=="hyperdsp_sound_pad";
}
struct Choice{QString uuid,name;bool audio,instrument;};
QList<Choice> sources(){
    QList<Choice> list;
    obs_enum_sources([](void *p,obs_source_t *s){
        auto &l=*static_cast<QList<Choice>*>(p);
        if(!obs_source_removed(s)&&!obs_obj_is_private(s)){
            const bool audio=obs_source_get_output_flags(s)&OBS_SOURCE_AUDIO;
            if(audio||instrumentSource(s))l.append({QString::fromUtf8(obs_source_get_uuid(s)),QString::fromUtf8(obs_source_get_name(s)),audio,instrumentSource(s)});
        }
        return l.size()<512;
    },&list);
    return list;
}
QString bindingText(const MidiMapping &m){
    return QString("Ch %1 · %2 %3 → %4").arg(m.channel+1).arg(m.kind==MidiEventKind::Note?"Note":"CC").arg(m.number).arg(m.label);
}
}
MidiManager::MidiManager(QString dir,NativeActionBridge &bridge):directory_(std::move(dir)),bridge_(bridge){
    clock_.start();
    timer_.setInterval(10);
    QObject::connect(&timer_,&QTimer::timeout,this,[this]{poll();});
}
MidiManager::~MidiManager(){suspend();delete dialog_.data();}
QString MidiManager::path()const{
    return QDir(directory_).filePath(midiSettingsFileName(collection_));
}
void MidiManager::panic(){
    if(!routeUsed_)return;
    routeUsed_=false;
    auto source=getSource(settings_.instrument);
    if(!instrumentSource(source.get()))return;
    calldata_t call;calldata_init(&call);calldata_set_string(&call,"id","panic");
    proc_handler_call(obs_source_get_proc_handler(source.get()),"mqr_source_action_v1",&call);
    calldata_free(&call);
}
void MidiManager::stopInput(){
    ++generation_;panic();input_.disconnectDevice();dispatch_.reset();learning_=false;wasConnected_=false;nextScan_=0;
}
void MidiManager::suspend(){
    active_=false;timer_.stop();stopInput();
    if(dialog_)dialog_->close();
}
void MidiManager::setContext(const QString &collection,bool active){
    if(collection_!=collection){stopInput();collection_=collection;settings_=collection.isEmpty()?MidiBindingSet{}:MidiBindingSet::load(path());}
    if(!active||collection.isEmpty()){suspend();return;}
    active_=true;nextScan_=0;timer_.setInterval(settings_.enabled?10:1000);timer_.start();refreshUi(true);
}
bool MidiManager::apply(const MidiBindingSet &s){
    if(!active_||collection_.isEmpty()||!s.valid()||!s.save(path())){
        refreshUi(true);if(status_)status_->setText("Could not save MIDI settings.");
        return false;
    }
    const bool routeChange=s.device!=settings_.device||s.instrument!=settings_.instrument||s.enabled!=settings_.enabled;
    if(routeChange)stopInput();
    settings_=s;timer_.setInterval(settings_.enabled?10:1000);refreshUi(true);return true;
}
void MidiManager::learn(MidiTarget target,QString identity,QString label){
    if(!active_||!settings_.enabled||!connected()){if(status_)status_->setText("Enable and connect a controller before learning.");return;}
    pending_={MidiEventKind::Control,0,0,target,std::move(identity),std::move(label)};
    if(!pending_.valid())return;
    // A message queued before the explicit Learn click must not become
    // the newly learned binding. Reconcile edge state without acting.
    bool overflow=false;
    for(const auto &e:input_.drain(&overflow))dispatch_.observe(e);
    if(overflow)dispatch_.reset();
    panic();learning_=true;learnUntil_=clock_.elapsed()+15000;refreshUi();
}
bool MidiManager::route(const MidiEvent &e){
    if(settings_.instrument.isEmpty()||!e.valid())return false;
    auto s=getSource(settings_.instrument);if(!instrumentSource(s.get()))return false;
    calldata_t call;calldata_init(&call);
    calldata_set_int(&call,"status",midiStatus(e));calldata_set_int(&call,"data1",e.number);calldata_set_int(&call,"data2",e.value);
    bool accepted=proc_handler_call(obs_source_get_proc_handler(s.get()),"hyperdsp_instrument_midi_v1",&call)&&calldata_bool(&call,"accepted");
    calldata_free(&call);
    if(accepted)routeUsed_=true;
    return accepted;
}
void MidiManager::execute(const MidiMapping &m,const MidiEvent &e){
    if(m.target==MidiTarget::Hotkey){bridge_.triggerHotkey(m.identity);return;}
    auto s=getSource(m.identity);if(!s||!(obs_source_get_output_flags(s.get())&OBS_SOURCE_AUDIO))return;
    if(m.target==MidiTarget::Mute)obs_source_set_muted(s.get(),!obs_source_muted(s.get()));
    else{
        std::unique_ptr<obs_fader_t,decltype(&obs_fader_destroy)> fader(obs_fader_create(OBS_FADER_LOG),obs_fader_destroy);
        if(fader){obs_fader_set_deflection(fader.get(),e.value/127.f);obs_source_set_volume(s.get(),obs_fader_get_mul(fader.get()));}
    }
}
void MidiManager::poll(){
    if(!active_)return;
    auto now=clock_.elapsed();
    if(now>=nextScan_){
        nextScan_=now+1000;
        if(settings_.enabled){
            const bool connectedBefore=input_.connected();
            const bool ok=input_.connectDevice(settings_.device);
            if(wasConnected_&&(!connectedBefore||!ok)){panic();dispatch_.reset();learning_=false;}
            wasConnected_=ok;
        }else if(wasConnected_)stopInput();
        refreshUi(true);
    }
    if(learning_&&now>=learnUntil_){learning_=false;refreshUi();}
    if(!settings_.enabled||!wasConnected_)return;
    bool overflow=false;const auto events=input_.drain(&overflow);
    if(overflow||(!events.isEmpty()&&!input_.connected())){
        panic();dispatch_.reset();learning_=false;input_.disconnectDevice();wasConnected_=false;nextScan_=0;return;
    }
    bool learningBatch=learning_;
    for(const auto &e:events){
        if(!active_)break;
        if(learningBatch){
            dispatch_.observe(e);
            if(!learning_)continue;
            if((e.kind==MidiEventKind::Control||(e.kind==MidiEventKind::Note&&e.value>0))&&
                (pending_.target!=MidiTarget::Volume||e.kind==MidiEventKind::Control)){
                auto m=pending_;m.kind=e.kind;m.channel=e.channel;m.number=e.number;
                auto next=settings_;
                auto &list=next.mappings;
                // Explicit learn replaces the previous mapping for that control.
                list.erase(std::remove_if(list.begin(),list.end(),[&](const auto &b){return b.matches(e);}),list.end());
                list.append(m);learning_=false;
                if(!apply(next)&&status_)status_->setText("Could not save mapping.");
            }
            continue; // never fire an action or a note from the learning message
        }
        QPointer<MidiManager> self=this;
        const auto gen=generation_;
        bool mapped=false;
        for(const auto &m:settings_.mappings)if(m.matches(e)){
            mapped=true;
            if(dispatch_.consume(m,e)){auto copy=m;execute(copy,e);}
            break;
        }
        // Hotkeys may synchronously change collections or enter safe mode.
        if(!self||gen!=generation_||!active_)return;
        if(!mapped)route(e);
    }
}
void MidiManager::show(QWidget *parent){
    if(!active_)return;
    if(dialog_){dialog_->show();dialog_->raise();dialog_->activateWindow();refreshUi(true);return;}
    auto *d=new QDialog(parent);dialog_=d;d->setObjectName("aftermarket-midi-control");d->setWindowTitle("MIDI Control");
    d->setAttribute(Qt::WA_DeleteOnClose);d->resize(620,420);
    auto *layout=new QVBoxLayout(d);auto *form=new QFormLayout;
    device_=new QComboBox(d);device_->setObjectName("midi-device");enabled_=new QCheckBox("Enable selected controller",d);enabled_->setObjectName("midi-enabled");
    status_=new QLabel(d);status_->setWordWrap(true);
    instrument_=new QComboBox(d);instrument_->setObjectName("midi-instrument");
    form->addRow("MIDI input",device_);form->addRow("",enabled_);form->addRow("Unmapped MIDI → instrument / pad",instrument_);
    layout->addLayout(form);layout->addWidget(status_);
    target_=new QComboBox(d);target_->setObjectName("midi-target");
    auto *learnButton=new QPushButton("Learn / replace mapping",d);learnButton->setObjectName("midi-learn");
    auto *line=new QHBoxLayout;line->addWidget(target_,1);line->addWidget(learnButton);layout->addLayout(line);
    list_=new QListWidget(d);list_->setObjectName("midi-mappings");layout->addWidget(list_,1);
    auto *remove=new QPushButton("Remove selected mapping",d);auto *cancel=new QPushButton("Cancel learn",d);auto *close=new QPushButton("Close",d);
    line=new QHBoxLayout;line->addWidget(remove);line->addWidget(cancel);line->addStretch();line->addWidget(close);layout->addLayout(line);
    auto *hint=new QLabel("Mappings are saved per scene collection. Mapped messages are consumed; other messages reach the selected instrument or Sound Pad. Set the target before learning. Use CC for volume, notes or CC threshold crossings for buttons.",d);hint->setWordWrap(true);layout->addWidget(hint);
    QObject::connect(device_,&QComboBox::activated,d,[this](int){auto next=settings_;next.device=device_->currentData().toString();if(next.device!=settings_.device)next.enabled=false;apply(next);});
    QObject::connect(enabled_,&QCheckBox::toggled,d,[this](bool v){auto next=settings_;next.enabled=v;if(!apply(next))refreshUi(true);});
    QObject::connect(instrument_,&QComboBox::activated,d,[this](int){auto next=settings_;next.instrument=instrument_->currentData().toString();apply(next);});
    QObject::connect(learnButton,&QPushButton::clicked,d,[this]{
        auto v=target_->currentData().toStringList();
        if(v.size()==3)learn(MidiTarget(v[0].toInt()),v[1],v[2]);
        else if(status_)status_->setText("Choose a target first.");
    });
    QObject::connect(remove,&QPushButton::clicked,d,[this,d]{
        if(!list_)return;
        const int n=list_->currentRow();
        if(n<0||n>=settings_.mappings.size())return;
        const auto mapping=settings_.mappings.at(n);
        if(QMessageBox::question(d,"Remove MIDI mapping?",
                QString("Remove mapping \"%1\"?").arg(bindingText(mapping)),
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        auto next=settings_;next.mappings.removeAt(n);apply(next);
    });
    QObject::connect(cancel,&QPushButton::clicked,d,[this]{learning_=false;refreshUi();});
    QObject::connect(close,&QPushButton::clicked,d,&QDialog::close);
    QObject::connect(d,&QObject::destroyed,this,[this]{dialog_.clear();learning_=false;device_=target_=instrument_=nullptr;enabled_=nullptr;status_=nullptr;list_=nullptr;});
    refreshUi(true);d->show();
}
void MidiManager::refreshUi(bool full){
    if(!dialog_)return;
    status_->setText(!input_.available()?"ALSA sequencer unavailable on this platform.":learning_?"Learning: move a knob or press a button (15 seconds).":!settings_.enabled?"Disabled. Select a controller and enable it.":wasConnected_?"Connected. MIDI routing is active.":"Waiting for the selected controller (unique name required).");
    if(!full||device_->view()->isVisible()||target_->view()->isVisible()||instrument_->view()->isVisible())return;
    QSignalBlocker db(device_),eb(enabled_),ib(instrument_),tb(target_);
    // The action kind and binding identify the target; its display label can change.
    const auto selectedTarget=target_->currentData().toStringList().mid(0,2);
    device_->clear();device_->addItem("Select a MIDI controller",QString{});
    auto available=input_.devices();
    for(const auto &x:available){
        if(std::count_if(available.cbegin(),available.cend(),[&](const auto &y){return y.identity==x.identity;})==1)device_->addItem(x.label,x.identity);
    }
    int pos=device_->findData(settings_.device);
    if(pos<0&&!settings_.device.isEmpty()){device_->addItem("Saved controller (unavailable / ambiguous)",settings_.device);pos=device_->count()-1;}
    device_->setCurrentIndex(std::max(0,pos));enabled_->setChecked(settings_.enabled);enabled_->setEnabled(!settings_.device.isEmpty()&&input_.available());
    instrument_->clear();instrument_->addItem("None",QString{});
    const auto src=sources();
    target_->clear();
    target_->addItem("Choose an OBS action or mixer control",QStringList{});
    for(const auto &h:bridge_.enumerateHotkeys())target_->addItem(h.group+" · "+h.label,QStringList{"0",h.binding,h.label.left(256)});
    for(const auto &s:src){
        if(s.instrument)instrument_->addItem(s.name,s.uuid);
        if(s.audio){target_->addItem(s.name+" · Volume",QStringList{"1",s.uuid,(s.name+" · Volume").left(256)});target_->addItem(s.name+" · Mute toggle",QStringList{"2",s.uuid,(s.name+" · Mute").left(256)});}
    }
    pos=instrument_->findData(settings_.instrument);
    if(pos<0&&!settings_.instrument.isEmpty()){instrument_->addItem("Saved instrument / pad (unavailable)",settings_.instrument);pos=instrument_->count()-1;}
    instrument_->setCurrentIndex(std::max(0,pos));
    if(selectedTarget.size()==2){
        for(int i=1;i<target_->count();++i){
            if(target_->itemData(i).toStringList().mid(0,2)!=selectedTarget)continue;
            target_->setCurrentIndex(i);
            break;
        }
    }
    // Preserve selection; only repopulate if the rows have actually changed.
    QStringList rows,current;
    for(const auto &m:settings_.mappings)rows.append(bindingText(m));
    for(int i=0;i<list_->count();++i)current.append(list_->item(i)->text());
    if(rows!=current){list_->clear();list_->addItems(rows);}
}
}
