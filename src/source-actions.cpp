#include "source-actions.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QUuid>
#include <algorithm>

namespace augment {
namespace {
constexpr int MaxManifest=8192,MaxActions=32,MaxSources=512,MaxChoices=256;
using Source=std::shared_ptr<obs_source_t>;
bool usable(obs_source_t *source){
    return source&&!obs_obj_is_private(source)&&!obs_source_removed(source);
}
QList<SourceAction> actionsFor(obs_source_t *source){
    if(!usable(source))return {};
    calldata_t call;calldata_init(&call);
    QByteArray payload;
    if(proc_handler_call(obs_source_get_proc_handler(source),"mqr_source_actions_v1",&call)){
        const char *raw=calldata_string(&call,"json");
        if(raw){
            int n=0;while(n<=MaxManifest&&raw[n])++n;
            if(n<=MaxManifest)payload=QByteArray(raw,n);
        }
    }
    calldata_free(&call);
    return parseSourceActions(payload);
}
}
QList<SourceAction> parseSourceActions(const QByteArray &json){
    if(json.isEmpty()||json.size()>MaxManifest)return {};
    QJsonParseError error;
    const auto doc=QJsonDocument::fromJson(json,&error);
    if(error.error!=QJsonParseError::NoError||!doc.isArray())return {};
    const auto array=doc.array();
    if(array.size()>MaxActions)return {};
    static const QRegularExpression validId("^[a-z][a-z0-9_.-]{0,63}$");
    QList<SourceAction> result;
    QSet<QString> seen;
    for(const auto &value:array){
        const auto item=value.toObject();
        const auto id=item.value("id").toString(),label=item.value("label").toString();
        if(!validId.match(id).hasMatch()||seen.contains(id)||label.trimmed().isEmpty()||
           label.size()>120||std::any_of(label.cbegin(),label.cend(),[](QChar c){return !c.isPrint();}))
            return {};
        seen.insert(id);result.append({id,label});
    }
    return result;
}
QList<CommandChoice> SourceActionCatalog::discover(const QString &collection){
    clear();
    if(collection.isEmpty())return {};
    collection_=collection;
    QList<Source> sources;
    obs_enum_sources([](void *p,obs_source_t *source){
        auto &list=*static_cast<QList<Source>*>(p);
        if(usable(source))
            if(auto *ref=obs_source_get_ref(source))list.append(Source(ref,obs_source_release));
        return list.size()<MaxSources;
    },&sources);
    QList<CommandChoice> choices;
    for(const auto &source:sources){
        if(!usable(source.get()))continue;
        const auto actions=actionsFor(source.get());
        if(actions.isEmpty())continue;
        auto weak=std::shared_ptr<obs_weak_source_t>(obs_source_get_weak_source(source.get()),obs_weak_source_release);
        if(!weak)continue;
        const auto group=QString::fromUtf8(obs_source_get_name(source.get())).left(160)+" · Source action";
        for(const auto &action:actions){
            const auto token="source-action:"+QUuid::createUuid().toString(QUuid::WithoutBraces);
            targets_.insert(token,{weak,action});
            choices.append({token,action.label,group,true});
            if(choices.size()>=MaxChoices)return choices;
        }
    }
    return choices;
}
bool SourceActionCatalog::run(const QString &token,const QString &collection)const{
    if(collection.isEmpty()||collection!=collection_)return false;
    const auto it=targets_.constFind(token);
    if(it==targets_.cend())return false;
    const auto target=it.value();
    Source source(obs_weak_source_get_source(target.weak.get()),obs_source_release);
    if(!usable(source.get()))return false;
    const auto current=actionsFor(source.get());
    if(std::none_of(current.cbegin(),current.cend(),[&](const auto &action){
        return action.id==target.action.id&&action.label==target.action.label;
    }))return false;
    calldata_t call;calldata_init(&call);
    const auto id=target.action.id.toUtf8();
    calldata_set_string(&call,"id",id.constData());
    const bool accepted=proc_handler_call(obs_source_get_proc_handler(source.get()),"mqr_source_action_v1",&call)
        &&calldata_bool(&call,"accepted");
    calldata_free(&call);
    return accepted;
}
}
