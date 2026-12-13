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
bool filterUsable(obs_source_t *filter){
    // OBS marks attached filters private; their public parent is the scope.
    return filter&&obs_source_get_type(filter)==OBS_SOURCE_TYPE_FILTER&&!obs_source_removed(filter);
}
bool attached(obs_source_t *owner,obs_source_t *filter){
    if(!usable(owner)||!filterUsable(filter))return false;
    struct Match{obs_source_t *filter;bool found=false;} match{filter};
    obs_source_enum_filters(owner,[](obs_source_t*,obs_source_t *f,void *p){
        auto &m=*static_cast<Match*>(p);if(f==m.filter)m.found=true;
    },&match);
    return match.found;
}
// Only explicitly reviewed editor-open buttons. OBS property buttons can
// perform arbitrary actions; never promote all buttons into commands.
struct CompanionEditor {const char *type,*button,*label;};
constexpr CompanionEditor companionEditors[]={
    {"atkaudio_plugin_host2","open_filter_graph","Open atkAudio filter graph"},
    {"atkaudio_plugin_host","open_plugin_settings","Open atkAudio plugin settings"},
    {"atkaudio_device_io2","open_device_settings","Open atkAudio device settings"},
    {"atkaudio_device_io","open_device_settings","Open atkAudio device settings"},
};
using Properties=std::unique_ptr<obs_properties_t,decltype(&obs_properties_destroy)>;
const CompanionEditor *companionEditor(obs_source_t *source){
    const auto id=QString::fromUtf8(obs_source_get_unversioned_id(source));
    for(const auto &editor:companionEditors)if(id==QString::fromUtf8(editor.type))return &editor;
    return nullptr;
}
obs_property_t *editorButton(obs_properties_t *props,const char *key){
    auto *p=props?obs_properties_get(props,key):nullptr;
    return p&&obs_property_get_type(p)==OBS_PROPERTY_BUTTON&&obs_property_enabled(p)&&obs_property_visible(p)?p:nullptr;
}
QList<SourceAction> actionsFor(obs_source_t *source,bool filter=false){
    if(filter?!filterUsable(source):!usable(source))return {};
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
    auto actions=parseSourceActions(payload);
    if(filter)if(auto *editor=companionEditor(source)){
        Properties props(obs_source_properties(source),obs_properties_destroy);
        if(editorButton(props.get(),editor->button))
            actions.append({QString::fromUtf8(editor->button),QString::fromUtf8(editor->label),QString::fromUtf8(editor->button)});
    }
    return actions;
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
bool sourcePanelAvailable(obs_source_t *source){
    const auto actions=actionsFor(source);
    return std::any_of(actions.cbegin(),actions.cend(),[](const auto &a){return a.id=="open_panel";});
}
bool openSourcePanel(obs_source_t *source){
    if(!sourcePanelAvailable(source))return false;
    calldata_t call;calldata_init(&call);
    calldata_set_string(&call,"id","open_panel");
    bool ok=proc_handler_call(obs_source_get_proc_handler(source),"mqr_source_action_v1",&call)&&calldata_bool(&call,"accepted");
    calldata_free(&call);return ok;
}
QList<CommandChoice> SourceActionCatalog::discover(const QString &collection){
    clear();
    if(collection.isEmpty())return {};
    collection_=collection;
    QList<Source> sources;
    obs_enum_all_sources([](void *p,obs_source_t *source){
        auto &list=*static_cast<QList<Source>*>(p);
        if(usable(source)&&(obs_source_get_type(source)==OBS_SOURCE_TYPE_INPUT||
                           obs_source_get_type(source)==OBS_SOURCE_TYPE_SCENE))
            if(auto *ref=obs_source_get_ref(source))list.append(Source(ref,obs_source_release));
        return list.size()<MaxSources;
    },&sources);
    QList<CommandChoice> choices;
    int remaining=MaxSources;
    auto append=[&](const Source &source,const Source &parent){
        if(!remaining||choices.size()>=MaxChoices||(parent?!attached(parent.get(),source.get()):!usable(source.get())))return;
        --remaining;
        const auto actions=actionsFor(source.get(),bool(parent));
        if(actions.isEmpty())return;
        auto weak=std::shared_ptr<obs_weak_source_t>(obs_source_get_weak_source(source.get()),obs_weak_source_release);
        auto owner=parent?std::shared_ptr<obs_weak_source_t>(obs_source_get_weak_source(parent.get()),obs_weak_source_release):nullptr;
        if(!weak||(parent&&!owner))return;
        const auto name=QString::fromUtf8(obs_source_get_name(source.get()));
        const auto path=parent?QString::fromUtf8(obs_source_get_name(parent.get()))+" / "+name:name;
        const auto group=path.left(160)+" · Source action";
        for(const auto &action:actions){
            const auto token="source-action:"+QUuid::createUuid().toString(QUuid::WithoutBraces);
            targets_.insert(token,{weak,owner,action});
            choices.append({token,action.label,group,true});
            if(choices.size()>=MaxChoices)return;
        }
    };
    for(const auto &source:sources){
        if(!remaining||choices.size()>=MaxChoices)break;
        append(source,{});
        QList<Source> filters;
        struct Inventory{QList<Source>* list;int limit;} inventory{&filters,remaining};
        obs_source_enum_filters(source.get(),[](obs_source_t*,obs_source_t *filter,void *p){
            auto &i=*static_cast<Inventory*>(p);
            if(i.list->size()<i.limit&&filterUsable(filter))
                if(auto *ref=obs_source_get_ref(filter))i.list->append(Source(ref,obs_source_release));
        },&inventory);
        // Provider procedures are invoked after enumeration releases the parent filter lock.
        for(const auto &filter:filters)append(filter,source);
    }
    return choices;
}
bool SourceActionCatalog::run(const QString &token,const QString &collection)const{
    if(collection.isEmpty()||collection!=collection_)return false;
    const auto it=targets_.constFind(token);
    if(it==targets_.cend())return false;
    const auto target=it.value();
    Source source(obs_weak_source_get_source(target.weak.get()),obs_source_release);
    Source parent(target.parent?obs_weak_source_get_source(target.parent.get()):nullptr,obs_source_release);
    if(target.parent?!attached(parent.get(),source.get()):!usable(source.get()))return false;
    const auto current=actionsFor(source.get(),bool(parent));
    if(std::none_of(current.cbegin(),current.cend(),[&](const auto &action){
        return action.id==target.action.id&&action.label==target.action.label&&action.nativeButton==target.action.nativeButton;
    }))return false;
    if(!target.action.nativeButton.isEmpty()){
        // Reacquire instance properties and validate again at execution time.
        // The OBS callback's bool is a properties-refresh request, not an
        // acknowledgement of the third-party editor opening.
        const auto key=target.action.nativeButton.toUtf8();
        Properties props(obs_source_properties(source.get()),obs_properties_destroy);
        auto *button=editorButton(props.get(),key.constData());
        if(!button||!attached(parent.get(),source.get()))return false;
        if(obs_property_button_clicked(button,source.get()))obs_source_update_properties(source.get());
        return true;
    }
    calldata_t call;calldata_init(&call);
    const auto id=target.action.id.toUtf8();
    calldata_set_string(&call,"id",id.constData());
    const bool accepted=proc_handler_call(obs_source_get_proc_handler(source.get()),"mqr_source_action_v1",&call)
        &&calldata_bool(&call,"accepted");
    calldata_free(&call);
    return accepted;
}
}
