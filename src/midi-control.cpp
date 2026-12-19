#include "midi-control.h"
#include <QFile>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QSet>
#include <QDir>
#include <QFileInfo>
#include <algorithm>
#ifdef AFTERMARKET_ALSA_MIDI
#include <alsa/asoundlib.h>
#endif
namespace augment {
namespace {
constexpr int MaxMappings=128,MaxFile=262144;
bool bounded(const QString &s,int n){return s.size()<=n&&!s.contains(QChar(0));}
int key(MidiEventKind kind,int channel,int number){return (int(kind)*16+channel)*128+number;}
bool integer(const QJsonValue &v,int low,int high){
    return v.isDouble()&&v.toDouble()>=low&&v.toDouble()<=high&&v.toInt(-1)==v.toDouble();
}
}
bool MidiEvent::valid()const{
    return int(kind)>=0&&int(kind)<=int(MidiEventKind::PolyPressure)&&channel>=0&&channel<16&&number>=0&&number<128&&value>=0&&value<128;
}
int midiStatus(const MidiEvent &e){
    if(!e.valid())return 0;
    int status=0;
    switch(e.kind){case MidiEventKind::Note:status=e.value?0x90:0x80;break;case MidiEventKind::Control:status=0xb0;break;case MidiEventKind::Bend:status=0xe0;break;case MidiEventKind::Program:status=0xc0;break;case MidiEventKind::Pressure:status=0xd0;break;case MidiEventKind::PolyPressure:status=0xa0;break;}
    return status|e.channel;
}
bool MidiMapping::valid()const{
    return (kind==MidiEventKind::Note||kind==MidiEventKind::Control)&&channel>=0&&channel<16&&number>=0&&number<128&&
        int(target)>=0&&int(target)<=int(MidiTarget::Mute)&&
        (target!=MidiTarget::Volume||kind==MidiEventKind::Control)&&
        !identity.isEmpty()&&bounded(identity,2048)&&!label.isEmpty()&&bounded(label,256);
}
bool MidiMapping::matches(const MidiEvent &e)const{return valid()&&e.valid()&&kind==e.kind&&channel==e.channel&&number==e.number;}
bool MidiBindingSet::valid()const{
    if(!bounded(device,1024)||!bounded(instrument,128)||mappings.size()>MaxMappings||(enabled&&device.isEmpty()))return false;
    QSet<int> keys;
    for(const auto &m:mappings){
        auto k=key(m.kind,m.channel,m.number);
        if(!m.valid()||keys.contains(k))return false;
        keys.insert(k);
    }
    return true;
}
bool MidiBindingSet::save(const QString &path)const{
    if(!valid()||!QDir().mkpath(QFileInfo(path).absolutePath()))return false;
    QJsonArray array;
    for(const auto &m:mappings)array.append(QJsonObject{{"kind",int(m.kind)},{"channel",m.channel},{"number",m.number},{"target",int(m.target)},{"identity",m.identity},{"label",m.label}});
    auto json=QJsonDocument(QJsonObject{{"version",1},{"enabled",enabled},{"device",device},{"instrument",instrument},{"mappings",array}}).toJson();
    QSaveFile file(path);
    return json.size()<=MaxFile&&file.open(QIODevice::WriteOnly)&&file.write(json)==json.size()&&file.commit();
}
MidiBindingSet MidiBindingSet::load(const QString &path){
    QFile f(path);if(!f.open(QIODevice::ReadOnly)||f.size()>MaxFile)return {};
    auto doc=QJsonDocument::fromJson(f.read(MaxFile+1));
    if(!doc.isObject())return {};
    auto obj=doc.object();if(obj.value("version")!=1||!obj.value("enabled").isBool()||!obj.value("device").isString()||!obj.value("instrument").isString()||!obj.value("mappings").isArray())return {};
    MidiBindingSet s;s.enabled=obj.value("enabled").toBool();s.device=obj.value("device").toString();s.instrument=obj.value("instrument").toString();
    auto arr=obj.value("mappings").toArray();if(arr.size()>MaxMappings)return {};
    for(const auto &v:arr){auto m=v.toObject();
        if(!integer(m.value("kind"),0,1)||!integer(m.value("channel"),0,15)||!integer(m.value("number"),0,127)||!integer(m.value("target"),0,2))return {};
        s.mappings.append({MidiEventKind(m.value("kind").toInt()),m.value("channel").toInt(),m.value("number").toInt(),MidiTarget(m.value("target").toInt()),m.value("identity").toString(),m.value("label").toString()});
    }
    return s.valid()?s:MidiBindingSet{};
}
void MidiDispatch::observe(const MidiEvent &e){
    if(!e.valid()||(e.kind!=MidiEventKind::Note&&e.kind!=MidiEventKind::Control))return;
    edges_[key(e.kind,e.channel,e.number)]=e.kind==MidiEventKind::Note?e.value>0:e.value>=64;
}
bool MidiDispatch::consume(const MidiMapping &m,const MidiEvent &e){
    if(!m.matches(e))return false;
    auto k=key(e.kind,e.channel,e.number);
    bool before=edges_.value(k,e.kind==MidiEventKind::Control),now=e.kind==MidiEventKind::Note?e.value>0:e.value>=64;
    observe(e);
    return m.target==MidiTarget::Volume||(!before&&now);
}
struct MidiInput::Impl{
#ifdef AFTERMARKET_ALSA_MIDI
    snd_seq_t *seq=nullptr;int port=-1,client=-1,remote=-1;
    QString selected;
    Impl(){
        if(snd_seq_open(&seq,"default",SND_SEQ_OPEN_INPUT,SND_SEQ_NONBLOCK)<0){seq=nullptr;return;}
        snd_seq_set_client_name(seq,"Aftermarket MIDI");
        port=snd_seq_create_simple_port(seq,"Controller input",SND_SEQ_PORT_CAP_WRITE|SND_SEQ_PORT_CAP_SUBS_WRITE,SND_SEQ_PORT_TYPE_APPLICATION|SND_SEQ_PORT_TYPE_MIDI_GENERIC);
        if(port<0){snd_seq_close(seq);seq=nullptr;}
    }
    ~Impl(){if(seq)snd_seq_close(seq);}
#endif
};
MidiInput::MidiInput():impl_(std::make_unique<Impl>()){}
MidiInput::~MidiInput()=default;
bool MidiInput::available()const{
#ifdef AFTERMARKET_ALSA_MIDI
    return impl_->seq!=nullptr;
#else
    return false;
#endif
}
QList<MidiDevice> MidiInput::devices()const{
    QList<MidiDevice> result;
#ifdef AFTERMARKET_ALSA_MIDI
    auto *s=impl_->seq;if(!s)return result;
    snd_seq_client_info_t *ci;snd_seq_client_info_alloca(&ci);
    snd_seq_port_info_t *pi;snd_seq_port_info_alloca(&pi);
    snd_seq_client_info_set_client(ci,-1);
    while(snd_seq_query_next_client(s,ci)>=0&&result.size()<256){
        int client=snd_seq_client_info_get_client(ci);
        if(client==0||client==snd_seq_client_id(s))continue;
        QString cn=QString::fromUtf8(snd_seq_client_info_get_name(ci)).left(256);
        snd_seq_port_info_set_client(pi,client);snd_seq_port_info_set_port(pi,-1);
        while(snd_seq_query_next_port(s,pi)>=0&&result.size()<256){
            unsigned cap=snd_seq_port_info_get_capability(pi);
            if((cap&(SND_SEQ_PORT_CAP_READ|SND_SEQ_PORT_CAP_SUBS_READ))!=(SND_SEQ_PORT_CAP_READ|SND_SEQ_PORT_CAP_SUBS_READ))continue;
            QString pn=QString::fromUtf8(snd_seq_port_info_get_name(pi)).left(256);
            const auto identity=QString::fromUtf8(QJsonDocument(QJsonArray{cn,pn}).toJson(QJsonDocument::Compact));
            if(identity.size()>1024)continue;
            int port=snd_seq_port_info_get_port(pi);
            result.append({identity,cn+" · "+pn,client,port});
        }
    }
#endif
    return result;
}
bool MidiInput::connected()const{
#ifdef AFTERMARKET_ALSA_MIDI
    if(!available()||impl_->client<0)return false;
    snd_seq_port_subscribe_t *sub;snd_seq_port_subscribe_alloca(&sub);
    snd_seq_addr_t src{(unsigned char)impl_->client,(unsigned char)impl_->remote};
    snd_seq_addr_t dst{(unsigned char)snd_seq_client_id(impl_->seq),(unsigned char)impl_->port};
    snd_seq_port_subscribe_set_sender(sub,&src);snd_seq_port_subscribe_set_dest(sub,&dst);
    return snd_seq_get_port_subscription(impl_->seq,sub)>=0;
#else
    return false;
#endif
}
void MidiInput::disconnectDevice(){
#ifdef AFTERMARKET_ALSA_MIDI
    if(available()&&impl_->client>=0)snd_seq_disconnect_from(impl_->seq,impl_->port,impl_->client,impl_->remote);
    impl_->client=impl_->remote=-1;impl_->selected.clear();
    if(available())snd_seq_drop_input(impl_->seq);
#endif
}
bool MidiInput::connectDevice(const QString &identity){
#ifdef AFTERMARKET_ALSA_MIDI
    if(!available()||identity.isEmpty())return false;
    QList<MidiDevice> matches;
    for(const auto &d:devices())if(d.identity==identity)matches.append(d);
    if(matches.size()!=1){disconnectDevice();return false;}
    const auto &d=matches.front();
    if(impl_->selected==identity&&impl_->client==d.client&&impl_->remote==d.port&&connected())return true;
    disconnectDevice();
    if(snd_seq_connect_from(impl_->seq,impl_->port,d.client,d.port)<0)return false;
    impl_->client=d.client;impl_->remote=d.port;impl_->selected=identity;return true;
#else
    Q_UNUSED(identity);return false;
#endif
}
QList<MidiEvent> MidiInput::drain(bool *overflow){
    if(overflow)*overflow=false;
    QList<MidiEvent> result;
#ifdef AFTERMARKET_ALSA_MIDI
    if(!available())return result;
    constexpr int maxEvents=256;
    const auto discardOverflow=[&]{
        if(overflow)*overflow=true;
        snd_seq_drop_input(impl_->seq);
    };
    // One nonblocking lookahead distinguishes a full batch from actual overflow.
    for(int i=0;i<=maxEvents;++i){
        snd_seq_event_t *e=nullptr;int rc=snd_seq_event_input(impl_->seq,&e);
        if(rc<0){if(rc==-ENOSPC)discardOverflow();break;}
        if(!e)break;
        if(i==maxEvents){
            snd_seq_free_event(e);
            discardOverflow();
            break;
        }
        if(e->source.client==impl_->client&&e->source.port==impl_->remote){
            MidiEvent m{MidiEventKind::Note,0,0,0};bool valid=true;
            auto &c=e->data.control;auto &n=e->data.note;
            switch(e->type){
              case SND_SEQ_EVENT_NOTEON:case SND_SEQ_EVENT_NOTEOFF:m={MidiEventKind::Note,n.channel,n.note,e->type==SND_SEQ_EVENT_NOTEOFF?0:n.velocity};break;
              case SND_SEQ_EVENT_KEYPRESS:m={MidiEventKind::PolyPressure,n.channel,n.note,n.velocity};break;
              case SND_SEQ_EVENT_CONTROLLER:m={MidiEventKind::Control,c.channel,int(c.param),c.value};break;
              case SND_SEQ_EVENT_PITCHBEND:{int v=std::clamp(c.value+8192,0,16383);m={MidiEventKind::Bend,c.channel,v&127,v>>7};break;}
              case SND_SEQ_EVENT_PGMCHANGE:m={MidiEventKind::Program,c.channel,c.value,0};break;
              case SND_SEQ_EVENT_CHANPRESS:m={MidiEventKind::Pressure,c.channel,c.value,0};break;
              default:valid=false;break;
            }
            if(valid&&m.valid())result.append(m);
        }
        snd_seq_free_event(e);
    }
#endif
    return result;
}
}
