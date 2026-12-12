#include "mixer-groups.h"
#include <obs.hpp>
#include <obs-frontend-api.h>
#include <util/config-file.h>
#include <algorithm>
#include <QMenu>
#include <QDialog>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QSaveFile>
#include <QPointer>
#include <QTimer>
#include <QSet>
#include <QUuid>
#include <cmath>
#include <QHash>
#include <memory>
#include <QCryptographicHash>

namespace augment {
namespace {
QString utf(const char *s){return s?QString::fromUtf8(s):QString{};}
QString collection(){
    // The native filename token identifies the collection even if renamed.
    auto *cfg=obs_frontend_get_user_config();
    return cfg?utf(config_get_string(cfg,"Basic","SceneCollectionFile")):QString{};
}
struct Group{QString id,name;QStringList members;};
using Groups=QList<Group>;
struct GroupAction{const char *id,*label,*kind;double value;};
constexpr GroupAction groupActions[]={
    {"mute","Mute channels","mute",1},
    {"unmute","Unmute channels","mute",0},
    {"gain-up","Raise gain 3 dB","gain",3},
    {"gain-down","Lower gain 3 dB","gain",-3},
};
QString commandId(const QString &scope,const Group &g,const GroupAction &action){
    QJsonArray members;for(const auto &id:g.members)members.append(id);
    const auto bytes=QJsonDocument(QJsonObject{{"scope",scope},{"id",g.id},{"name",g.name},{"members",members}}).toJson(QJsonDocument::Compact);
    return "mixer-group:"+QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())+":"+action.id;
}
bool readGroups(const QString &file,const QString &scope,QJsonObject &root,Groups &groups){
    if(scope.isEmpty())return false;
    QFile f(file);
    if(f.exists()){
        if(!f.open(QIODevice::ReadOnly)||f.size()>1024*1024)return false;
        QJsonParseError error;
        const auto doc=QJsonDocument::fromJson(f.readAll(),&error);
        if(error.error!=QJsonParseError::NoError||!doc.isObject())return false;
        root=doc.object();
        if(root.value("version").toInt()!=1||!root.value("collections").isObject())return false;
    }else root={{"version",1},{"collections",QJsonObject{}}};
    const auto raw=root.value("collections").toObject().value(scope);
    if(!raw.isUndefined()&&!raw.isArray())return false;
    QSet<QString> ids,names;
    for(const auto &value:raw.toArray()){
        const auto row=value.toObject();
        Group g{row.value("id").toString(),row.value("name").toString(),{}};
        if(g.id.isEmpty()||g.name.trimmed().isEmpty()||g.name.size()>80||
           ids.contains(g.id)||names.contains(g.name.toCaseFolded())||!row.value("members").isArray())return false;
        for(const auto &v:row.value("members").toArray()){
            const auto id=v.toString();if(id.isEmpty()||g.members.contains(id))return false;
            g.members.append(id);
        }
        if(g.members.isEmpty()||g.members.size()>256||groups.size()>=64)return false;
        ids.insert(g.id);names.insert(g.name.toCaseFolded());groups.append(g);
    }
    return true;
}
bool writeGroups(const QString &file,const QString &scope,QJsonObject root,const Groups &groups){
    QJsonArray rows;
    for(const auto &g:groups){
        QJsonArray members;for(const auto &id:g.members)members.append(id);
        rows.append(QJsonObject{{"id",g.id},{"name",g.name},{"members",members}});
    }
    auto collections=root.value("collections").toObject();collections[scope]=rows;root["collections"]=collections;
    QSaveFile f(file);f.setDirectWriteFallback(false);
    if(!f.open(QIODevice::WriteOnly))return false;
    const auto bytes=QJsonDocument(root).toJson(QJsonDocument::Compact);
    return f.write(bytes)==bytes.size()&&f.commit();
}
bool validAudio(obs_source_t *s){
    return s&&!obs_source_removed(s)&&(obs_source_get_output_flags(s)&OBS_SOURCE_AUDIO)&&obs_source_get_type(s)==OBS_SOURCE_TYPE_INPUT;
}
QList<QPair<QString,QString>> sources(){
    QList<QPair<QString,QString>> out;
    obs_enum_sources([](void *p,obs_source_t *s){
        if(validAudio(s))static_cast<QList<QPair<QString,QString>>*>(p)->append({utf(obs_source_get_uuid(s)),utf(obs_source_get_name(s))});
        return true;
    },&out);
    std::sort(out.begin(),out.end(),[](const auto &a,const auto &b){return QString::localeAwareCompare(a.second,b.second)<0;});
    return out;
}
// Batch payloads contain only the property being edited; undo refuses
// the complete operation if any member is missing or has changed externally.
struct Edit {OBSSource source;QJsonValue expected,desired;};
QJsonValue current(obs_source_t *s,const QString &kind){
    if(kind=="mute")return obs_source_muted(s);
    if(kind=="gain")return double(obs_source_get_volume(s));
    if(kind=="pan")return double(obs_source_get_balance_value(s));
    if(kind=="sync")return QString::number(obs_source_get_sync_offset(s));
    return {};
}
bool equivalent(const QJsonValue &a,const QJsonValue &b,const QString &kind){
    if(kind=="mute")return a.isBool()&&b.isBool()&&a==b;
    if(kind=="sync")return a.isString()&&b.isString()&&a==b;
    return a.isDouble()&&b.isDouble()&&std::isfinite(a.toDouble())&&std::isfinite(b.toDouble())&&std::abs(a.toDouble()-b.toDouble())<1e-6;
}
bool apply(const QJsonObject &payload){
    const auto scope=payload.value("collection").toString(),kind=payload.value("kind").toString();
    if(scope.isEmpty()||scope!=collection()||(kind!="mute"&&kind!="gain"&&kind!="pan"&&kind!="sync"))return false;
    const auto rows=payload.value("rows").toArray();
    if(rows.isEmpty()||rows.size()>256)return false;
    QList<Edit> edits;QSet<QString> seen;
    for(const auto &entry:rows){
        const auto row=entry.toObject();const auto id=row.value("uuid").toString();
        if(id.isEmpty()||seen.contains(id))return false;
        seen.insert(id);
        OBSSourceAutoRelease source=obs_get_source_by_uuid(id.toUtf8().constData());
        const auto expected=row.value("expected"),desired=row.value("desired");
        if(!validAudio(source)||!equivalent(current(source,kind),expected,kind))return false;
        if(kind=="mute"&&!desired.isBool())return false;
        if(kind=="gain"&&(!desired.isDouble()||!std::isfinite(desired.toDouble())||desired.toDouble()<0||desired.toDouble()>100))return false;
        if(kind=="pan"&&(!desired.isDouble()||!std::isfinite(desired.toDouble())||desired.toDouble()<0||desired.toDouble()>1||
            obs_source_get_speaker_layout(source)==SPEAKERS_MONO))return false;
        if(kind=="sync"){bool ok=false;const auto ns=desired.toString().toLongLong(&ok);if(!ok||ns<-999999999999LL||ns>999999999999LL)return false;}
        edits.append({OBSSource(source),expected,desired});
    }
    for(const auto &e:edits){
        if(kind=="mute")obs_source_set_muted(e.source,e.desired.toBool());
        else if(kind=="gain")obs_source_set_volume(e.source,float(e.desired.toDouble()));
        else if(kind=="pan")obs_source_set_balance_value(e.source,float(e.desired.toDouble()));
        else obs_source_set_sync_offset(e.source,e.desired.toString().toLongLong());
    }
    obs_frontend_save();return true;
}
void replay(const char *data){
    if(!apply(QJsonDocument::fromJson(QByteArray(data?data:"")).object()))
        blog(LOG_WARNING,"[aftermarket] mixer history skipped: source or value changed");
}
bool change(const Group &g,const QString &scope,const QString &kind,double value,bool execute=true){
    if(scope!=collection()||scope.isEmpty())return false;
    QJsonArray before,after;
    // Resolve all sources before mutating any. Missing group members are
    // explicit, not silently replaced by a source with a matching name.
    for(const auto &id:g.members){
        OBSSourceAutoRelease s=obs_get_source_by_uuid(id.toUtf8().constData());
        if(!validAudio(s))return false;
        auto old=current(s,kind);QJsonValue next;
        if(kind=="mute")next=bool(value);
        else{
            const double target=old.toDouble()*std::pow(10.,value/20.);
            // Refuse the whole change instead of silently clipping the
            // relative balance. A zero gain remains zero.
            if(!std::isfinite(target)||target>100||target<0)return false;
            next=double(float(target));
        }
        if(equivalent(old,next,kind))continue;
        before.append(QJsonObject{{"uuid",id},{"expected",next},{"desired",old}});
        after.append(QJsonObject{{"uuid",id},{"expected",old},{"desired",next}});
    }
    if(!execute||after.isEmpty())return true;
    const QJsonObject undo{{"collection",scope},{"kind",kind},{"rows",before}};
    const QJsonObject redo{{"collection",scope},{"kind",kind},{"rows",after}};
    if(!apply(redo))return false;
    const auto label=(QString("Mixer group: ")+g.name).toUtf8();
    const auto u=QJsonDocument(undo).toJson(QJsonDocument::Compact),r=QJsonDocument(redo).toJson(QJsonDocument::Compact);
    obs_frontend_add_undo_redo_action(label.constData(),replay,replay,u.constData(),r.constData(),false);
    return true;
}
void editor(QWidget *parent,const QString &file,const QString &scope,const Group &original){
    QJsonObject root;Groups existing;
    if(scope!=collection()||!readGroups(file,scope,root,existing))return;
    auto *dialog=new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setObjectName("aftermarket-audio-group-editor");
    dialog->setWindowTitle(original.id.isEmpty()?"New mixer group":"Edit mixer group");
    dialog->setWindowModality(Qt::WindowModal);
    auto *layout=new QVBoxLayout(dialog);
    auto *name=new QLineEdit(original.name,dialog);
    name->setObjectName("aftermarket-audio-group-name");name->setPlaceholderText("Group name");name->setMaxLength(80);
    layout->addWidget(name);
    auto *list=new QListWidget(dialog);list->setObjectName("aftermarket-audio-group-members");
    QSet<QString> available;
    for(const auto &row:sources()){
        if(row.first.isEmpty())continue;available.insert(row.first);
        auto *item=new QListWidgetItem(row.second,list);item->setData(Qt::UserRole,row.first);
        item->setFlags(item->flags()|Qt::ItemIsUserCheckable);item->setCheckState(original.members.contains(row.first)?Qt::Checked:Qt::Unchecked);
    }
    for(const auto &id:original.members)if(!available.contains(id)){
        auto *item=new QListWidgetItem("Missing source ("+id.left(8)+")",list);
        item->setData(Qt::UserRole,id);item->setFlags(item->flags()|Qt::ItemIsUserCheckable);item->setCheckState(Qt::Checked);
    }
    layout->addWidget(new QLabel("Select the channels controlled together.",dialog));layout->addWidget(list);
    auto *message=new QLabel(dialog);message->setWordWrap(true);layout->addWidget(message);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,dialog);layout->addWidget(buttons);
    QObject::connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::reject);
    QObject::connect(buttons,&QDialogButtonBox::accepted,dialog,[=]{
        Group next=original;
        if(next.id.isEmpty())next.id=QUuid::createUuid().toString(QUuid::WithoutBraces);
        next.name=name->text().trimmed();next.members.clear();
        for(int i=0;i<list->count();++i)if(list->item(i)->checkState()==Qt::Checked)next.members.append(list->item(i)->data(Qt::UserRole).toString());
        if(next.name.isEmpty()||next.members.isEmpty()||next.members.size()>256){message->setText("Enter a name and select 1–256 sources.");return;}
        QJsonObject currentRoot;Groups groups;
        if(scope!=collection()||!readGroups(file,scope,currentRoot,groups)){message->setText("The collection or group file changed. Close and reopen this editor.");return;}
        int index=-1;
        for(int i=0;i<groups.size();++i){
            if(groups[i].id==next.id)index=i;
            else if(groups[i].name.compare(next.name,Qt::CaseInsensitive)==0){message->setText("A group already has that name.");return;}
        }
        if(!original.id.isEmpty()&&(index<0||groups[index].name!=original.name||groups[index].members!=original.members)){message->setText("This group changed. Close and reopen the editor.");return;}
        if(index<0&&groups.size()>=64){message->setText("Maximum 64 groups per collection.");return;}
        if(index<0)groups.append(next);else groups[index]=next;
        if(!writeGroups(file,scope,currentRoot,groups)){message->setText("Unable to save groups.");return;}
        dialog->accept();
    });
    dialog->resize(350,360);dialog->open();
}
}
FrontAudioControls::AdjustmentHistory makeMixerAdjustmentHistory(){
    using Phase=FrontAudioControls::AdjustmentPhase;
    struct Entry{QString scope;QJsonValue before,last;};
    auto pending=std::make_shared<QHash<QString,Entry>>();
    return [pending](const QString &id,bool pan,Phase phase){
        const QString kind=pan?"pan":"sync",key=kind+":"+id,scope=collection();
        OBSSourceAutoRelease source=obs_get_source_by_uuid(id.toUtf8().constData());
        if(scope.isEmpty()||!validAudio(source)){pending->remove(key);return;}
        const auto value=current(source,kind);
        auto it=pending->find(key);
        if(phase==Phase::Before){
            // If a native/external edit happened during a gesture, start
            // a fresh transaction from the actual value, not stale UI state.
            if(it==pending->end()||it->scope!=scope||!equivalent(it->last,value,kind))
                pending->insert(key,{scope,value,value});
            return;
        }
        if(it==pending->end())return;
        if(it->scope!=scope){pending->erase(it);return;}
        if(phase==Phase::Applied){it->last=value;return;}
        const auto saved=*it;pending->erase(it);
        if(!equivalent(saved.last,value,kind)||equivalent(saved.before,value,kind))return;
        auto payload=[&](const QJsonValue &expected,const QJsonValue &desired){
            return QJsonDocument(QJsonObject{{"collection",scope},{"kind",kind},{"rows",QJsonArray{QJsonObject{
                {"uuid",id},{"expected",expected},{"desired",desired}}}}}).toJson(QJsonDocument::Compact);
        };
        const auto undo=payload(value,saved.before),redo=payload(saved.before,value);
        const auto label=(QString(pan?"Mixer pan: ":"Mixer sync: ")+utf(obs_source_get_name(source))).toUtf8();
        obs_frontend_add_undo_redo_action(label.constData(),replay,replay,undo.constData(),redo.constData(),false);
    };
}
QList<CommandChoice> mixerGroupCommands(const QString &file){
    const auto scope=collection();QJsonObject root;Groups groups;QList<CommandChoice> result;
    if(!readGroups(file,scope,root,groups))return result;
    for(const auto &g:groups)for(const auto &action:groupActions)
        result.append({commandId(scope,g,action),QString(action.label)+" · "+g.name,"Mixer groups",true});
    return result;
}
bool validateMixerGroupCommand(const QString &file,const QString &id){
    const auto scope=collection();QJsonObject root;Groups groups;
    if(!id.startsWith("mixer-group:")||!readGroups(file,scope,root,groups))return false;
    for(const auto &g:groups)for(const auto &action:groupActions)
        if(commandId(scope,g,action)==id)return change(g,scope,action.kind,action.value,false);
    return false;
}
bool runMixerGroupCommand(const QString &file,const QString &id){
    const auto scope=collection();QJsonObject root;Groups groups;
    if(!id.startsWith("mixer-group:")||!readGroups(file,scope,root,groups))return false;
    for(const auto &g:groups)for(const auto &action:groupActions)
        if(commandId(scope,g,action)==id)return change(g,scope,action.kind,action.value);
    return false;
}
void populateMixerGroups(QMenu *menu,QWidget *parent,const QString &file){
    const auto scope=collection();QJsonObject root;Groups groups;
    auto *sub=menu->addMenu("Mixer groups");sub->menuAction()->setObjectName("aftermarket-audio-groups");
    if(!readGroups(file,scope,root,groups)){sub->setEnabled(false);return;}
    QPointer<QWidget> safe=parent;
    auto *add=sub->addAction("New group…");add->setObjectName("aftermarket-audio-group-new");
    QObject::connect(add,&QAction::triggered,sub,[=]{if(safe)QTimer::singleShot(0,safe,[=]{if(safe)editor(safe,file,scope,{});});});
    for(const auto &g:groups){
        auto *group=sub->addMenu(g.name);
        for(const auto &action:groupActions){
            if(QString(action.id)=="gain-up")group->addSeparator();
            auto *a=group->addAction(action.label);a->setObjectName(QString("aftermarket-group-")+action.id);
            const auto id=commandId(scope,g,action);
            QObject::connect(a,&QAction::triggered,group,[=]{
                if(!runMixerGroupCommand(file,id)&&safe)
                    QMessageBox::warning(safe,"Mixer group","The group could not be applied. Check its members and gain limits.");
            });
        }
        group->addSeparator();
        auto *edit=group->addAction("Edit group…");
        QObject::connect(edit,&QAction::triggered,group,[=]{if(safe)QTimer::singleShot(0,safe,[=]{if(safe)editor(safe,file,scope,g);});});
        auto *remove=group->addAction("Remove group…");
        QObject::connect(remove,&QAction::triggered,group,[=]{
            if(!safe||QMessageBox::question(safe,"Remove mixer group","Remove this control group? Audio sources and levels will not change.")!=QMessageBox::Yes)return;
            QJsonObject r;Groups list;
            if(scope!=collection()||!readGroups(file,scope,r,list))return;
            for(int i=0;i<list.size();++i)if(list[i].id==g.id&&list[i].name==g.name&&list[i].members==g.members){
                list.removeAt(i);if(!writeGroups(file,scope,r,list))QMessageBox::warning(safe,"Mixer group","Unable to save groups.");return;
            }
        });
    }
}
}
