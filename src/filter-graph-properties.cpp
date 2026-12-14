#include "filter-graph-properties.h"
#include "inspector-edits.h"
#include <obs.hpp>
#include <QMetaType>
#include <QSet>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <cstring>
#include <cmath>
#include <algorithm>
namespace augment {
namespace {
QString utf(const char*s){return s?QString::fromUtf8(s):QString{};}
OBSSource attached(obs_source_t*parent,const QString&id){
 OBSSource result;
 if(!parent||obs_source_removed(parent)||id.isEmpty())return result;
 struct Match{const QString&id;OBSSource&result;} match{id,result};
 obs_source_enum_filters(parent,[](obs_source_t*,obs_source_t*f,void*p){
  auto&m=*static_cast<Match*>(p);
  if(!obs_source_removed(f)&&utf(obs_source_get_uuid(f))==m.id)m.result=OBSSource(f);
 },&match);
 return result;
}
QByteArray revision(obs_data_t*d){
 if(!d)return {};
 QByteArray bytes=obs_data_get_json(d);
 return bytes.size()<=1024*1024?bytes:QByteArray{};
}
constexpr int maxProperties=128,maxChoices=256;
void collect(obs_properties_t*props,obs_data_t*settings,FilterGraphSettings &out,const QString &group,bool inherited,int depth){
 if(!props||depth>8){out.more=true;return;}
 for(auto*p=obs_properties_first(props);p;obs_property_next(&p)){
  if(!obs_property_visible(p))continue;
  if(out.properties.size()>=maxProperties){out.more=true;return;}
  FilterGraphProperty row;
  const char*key=obs_property_name(p);if(!key||!*key)continue;
  row.key=utf(key);row.label=utf(obs_property_description(p));row.group=group;
  row.tooltip=utf(obs_property_long_description(p));row.kind=obs_property_get_type(p);row.enabled=inherited&&obs_property_enabled(p);
  switch(row.kind){
   case OBS_PROPERTY_GROUP:{
    bool active=obs_property_group_type(p)!=OBS_GROUP_CHECKABLE||obs_data_get_bool(settings,key);
    // Checkable groups have their own bool setting; descendants inherit it.
    if(obs_property_group_type(p)==OBS_GROUP_CHECKABLE){
     row.kind=OBS_PROPERTY_BOOL;row.value=active;out.properties.append(row);
    }
    collect(obs_property_group_content(p),settings,out,group.isEmpty()?row.label:group+" / "+row.label,row.enabled&&active,depth+1);continue;
   }
   case OBS_PROPERTY_COLOR:case OBS_PROPERTY_COLOR_ALPHA:
    row.value=QVariant::fromValue<qlonglong>(quint32(obs_data_get_int(settings,key)));break;
   case OBS_PROPERTY_BUTTON:
    // URL actions retain the native confirmation and URL handling in List.
    if(obs_property_button_type(p)!=OBS_BUTTON_DEFAULT){out.more=true;continue;}
    break;
   case OBS_PROPERTY_BOOL:row.value=obs_data_get_bool(settings,key);break;
   case OBS_PROPERTY_INT:row.slider=obs_property_int_type(p)==OBS_NUMBER_SLIDER;row.value=int(obs_data_get_int(settings,key));row.min=obs_property_int_min(p);row.max=obs_property_int_max(p);row.step=std::max(1,obs_property_int_step(p));row.suffix=utf(obs_property_int_suffix(p));break;
   case OBS_PROPERTY_FLOAT:row.slider=obs_property_float_type(p)==OBS_NUMBER_SLIDER;row.value=obs_data_get_double(settings,key);row.min=obs_property_float_min(p);row.max=obs_property_float_max(p);row.step=obs_property_float_step(p);row.suffix=utf(obs_property_float_suffix(p));if(!std::isfinite(row.min)||!std::isfinite(row.max)||!std::isfinite(row.step)||row.step<=0||row.min>row.max){out.more=true;continue;}break;
   case OBS_PROPERTY_PATH:
    row.pathType=obs_property_path_type(p);row.pathFilter=utf(obs_property_path_filter(p));row.pathDefault=utf(obs_property_path_default_path(p));
    row.value=utf(obs_data_get_string(settings,key));break;
   case OBS_PROPERTY_FONT:{
    OBSDataAutoRelease font=obs_data_get_obj(settings,key);
    QVariantMap map;
    if(font){map["face"]=utf(obs_data_get_string(font,"face"));map["style"]=utf(obs_data_get_string(font,"style"));
     map["size"]=obs_data_get_int(font,"size");map["flags"]=obs_data_get_int(font,"flags");}
    row.value=map;break;
   }
   case OBS_PROPERTY_TEXT:
    if(obs_property_text_type(p)!=OBS_TEXT_DEFAULT&&obs_property_text_type(p)!=OBS_TEXT_MULTILINE){out.more=true;continue;}
    row.multiline=obs_property_text_type(p)==OBS_TEXT_MULTILINE;
    row.value=utf(obs_data_get_string(settings,key));break;
   case OBS_PROPERTY_LIST:{
    if(obs_property_list_type(p)==OBS_COMBO_TYPE_EDITABLE||obs_property_list_item_count(p)>maxChoices){out.more=true;continue;}
    const auto format=obs_property_list_format(p);
    for(size_t i=0;i<obs_property_list_item_count(p);i++){
     QVariant value;
     switch(format){
      case OBS_COMBO_FORMAT_INT:value=QVariant::fromValue<qlonglong>(obs_property_list_item_int(p,i));break;
      case OBS_COMBO_FORMAT_FLOAT:value=obs_property_list_item_float(p,i);break;
      case OBS_COMBO_FORMAT_STRING:value=utf(obs_property_list_item_string(p,i));break;
      case OBS_COMBO_FORMAT_BOOL:value=obs_property_list_item_bool(p,i);break;
      default:break;
     }
     if(value.isValid())row.choices.append({utf(obs_property_list_item_name(p,i)),value,!obs_property_list_item_disabled(p,i)});
    }
    switch(format){
     case OBS_COMBO_FORMAT_INT:row.value=QVariant::fromValue<qlonglong>(obs_data_get_int(settings,key));break;
     case OBS_COMBO_FORMAT_FLOAT:row.value=obs_data_get_double(settings,key);break;
     case OBS_COMBO_FORMAT_STRING:row.value=utf(obs_data_get_string(settings,key));break;
     case OBS_COMBO_FORMAT_BOOL:row.value=obs_data_get_bool(settings,key);break;
     default:out.more=true;continue;
    }
    break;
   }
   default:out.more=true;continue;
  }
  out.properties.append(row);
 }
}
FilterGraphSettings read(obs_source_t*f,obs_properties_t*p,obs_data_t*d){
 FilterGraphSettings result;result.revision=revision(d);
 if(result.revision.isEmpty())return result;
 if(p)collect(p,d,result,{},true,0);
 return result;
}
bool valid(const FilterGraphProperty&r,const QVariant&v){
 if(!r.enabled||v.userType()!=r.value.userType())return false;
 if(r.kind==OBS_PROPERTY_INT||r.kind==OBS_PROPERTY_FLOAT){double x=v.toDouble();return std::isfinite(x)&&x>=r.min&&x<=r.max;}
 if(r.kind==OBS_PROPERTY_COLOR||r.kind==OBS_PROPERTY_COLOR_ALPHA)return v.toLongLong()>=0&&v.toLongLong()<=0xffffffffLL;
 if(r.kind==OBS_PROPERTY_LIST){for(auto&c:r.choices)if(c.enabled&&c.value==v)return true;return false;}
 if(r.kind==OBS_PROPERTY_TEXT||r.kind==OBS_PROPERTY_PATH)return v.toString().size()<=65536;
 if(r.kind==OBS_PROPERTY_FONT){
  auto m=v.toMap();return m.size()==4&&m.contains("face")&&m.contains("style")&&m.contains("size")&&m.contains("flags")&&
   !m.value("face").toString().isEmpty()&&m.value("face").toString().size()<=512&&m.value("style").toString().size()<=512&&
   m.value("size").toInt()>0&&m.value("size").toInt()<=4096&&m.value("flags").toInt()>=0&&m.value("flags").toInt()<=15;
 }
 return r.kind==OBS_PROPERTY_BOOL;
}
}
namespace {
bool dspAuxSupported(const QString&type){
 return type=="hyperdsp_dynamics_filter"||type=="hyperdsp_color_filter"||type=="hyperdsp_time_filter"||
        type=="hyperdsp_space_filter"||type=="hyperdsp_spectral_filter"||type=="hyperdsp_formant_filter";
}
constexpr auto hsPrefix="hs-source:v1:";
bool safeAuxSource(obs_source_t*src,obs_source_t*parent){
 if(!src||src==parent||obs_source_removed(src)||obs_source_get_type(src)!=OBS_SOURCE_TYPE_INPUT||
    !(obs_source_get_output_flags(src)&OBS_SOURCE_VIDEO)||!obs_source_enabled(src)||!obs_source_showing(src))return false;
 // This first adapter deliberately admits only known leaf providers.
 // Arbitrary plugin-owned rendering dependencies are not introspectable.
 const auto type=utf(obs_source_get_unversioned_id(src));
 if(type!="color_source"&&type!="image_source"&&type!="ffmpeg_source"&&type!="window_capture"&&type!="monitor_capture"&&
    type!="xcomposite_input"&&type!="xshm_input"&&type!="v4l2_input"&&type!="dshow_input"&&type!="av_capture_input")return false;
 bool dependent=false;
 auto mark=[](obs_source_t*,obs_source_t*,void*p){*static_cast<bool*>(p)=true;};
 obs_source_enum_filters(src,mark,&dependent);
 obs_source_enum_full_tree(src,mark,&dependent);
 return !dependent;
}
QList<FilterGraphAuxSlot> sidechainSlots(obs_source_t*parent,obs_properties_t*p,obs_data_t*d){
 QList<FilterGraphAuxSlot> result;
 for(int i=0;i<4;++i){
  const QByteArray prefix="route"+QByteArray::number(i+1);
  auto*source=obs_properties_get(p,(prefix+"_source").constData());
  auto*target=obs_properties_get(p,(prefix+"_target").constData());
  auto*picker=obs_properties_get(p,(prefix+"_audio_source").constData());
  if(!source||!target||!picker||!obs_property_visible(source)||!obs_property_enabled(source)||
     !obs_property_visible(picker)||!obs_property_enabled(picker)||obs_property_get_type(source)!=OBS_PROPERTY_LIST||
     obs_property_list_format(source)!=OBS_COMBO_FORMAT_INT||obs_property_get_type(target)!=OBS_PROPERTY_LIST||
     obs_property_list_format(target)!=OBS_COMBO_FORMAT_INT||obs_property_get_type(picker)!=OBS_PROPERTY_LIST||
     obs_property_list_format(picker)!=OBS_COMBO_FORMAT_STRING||obs_data_get_int(d,(prefix+"_source").constData())!=11)continue;
  bool supported=false;
  for(size_t j=0;j<obs_property_list_item_count(source);++j)if(obs_property_list_item_int(source,j)==11&&!obs_property_list_item_disabled(source,j))supported=true;
  if(!supported)continue;
  QString destination;
  for(size_t j=0;j<obs_property_list_item_count(target);++j)if(obs_property_list_item_int(target,j)==obs_data_get_int(d,(prefix+"_target").constData()))destination=utf(obs_property_list_item_name(target,j));
  if(destination.isEmpty())continue;
  FilterGraphAuxSlot slot;slot.index=i;slot.media=OBS_SOURCE_AUDIO;
  slot.label=QString("Sidechain %1 → %2").arg(i+1).arg(destination);
  slot.bound=utf(obs_data_get_string(d,(prefix+"_audio_source").constData()));slot.mode=slot.bound.isEmpty()?0:2;
  QSet<QString> seen;
  for(size_t j=0;j<obs_property_list_item_count(picker)&&slot.sources.size()<64;++j){
   if(obs_property_list_item_disabled(picker,j))continue;
   auto id=utf(obs_property_list_item_string(picker,j));if(id.isEmpty()||seen.contains(id))continue;seen.insert(id);
   OBSSourceAutoRelease src=obs_get_source_by_uuid(id.toUtf8().constData());
   if(!src||src==parent||obs_source_removed(src)||obs_source_get_type(src)!=OBS_SOURCE_TYPE_INPUT||
      !(obs_source_get_output_flags(src)&OBS_SOURCE_AUDIO)||!obs_source_enabled(src))continue;
   // Avoid newly introducing a feedback route through a filtered provider.
   // The DSP owns the passive audio tap and handles stale/muted packets.
   bool dependent=false;auto mark=[](obs_source_t*,obs_source_t*,void*p){*static_cast<bool*>(p)=true;};
   obs_source_enum_filters(src,mark,&dependent);obs_source_enum_full_tree(src,mark,&dependent);
   if(!dependent)slot.sources.append({id,utf(obs_source_get_name(src)),OBS_SOURCE_AUDIO});
  }
  result.append(slot);
 }
 return result;
}
QList<FilterGraphAuxSlot> graphSidechainSlots(obs_source_t*parent,obs_data_t*d){
 QList<FilterGraphAuxSlot> result;
 const QByteArray raw=obs_data_get_string(d,"graph_json");
 if(raw.isEmpty()||raw.size()>1024*1024)return result;
 auto graph=QJsonDocument::fromJson(raw).object();
 auto routes=graph.value("routes").toArray(),controls=graph.value("controls").toArray();
 if(graph.value("schema").toInt()!=1||routes.size()>4||controls.size()>128)return result;
 QList<FilterGraphAuxSource> candidates;
 struct Context{obs_source_t*parent;QList<FilterGraphAuxSource>&out;} ctx{parent,candidates};
 obs_enum_sources([](void*p,obs_source_t*src){
  auto&c=*static_cast<Context*>(p);
  if(c.out.size()>=64)return false;
  if(!src||src==c.parent||obs_source_removed(src)||obs_source_get_type(src)!=OBS_SOURCE_TYPE_INPUT||
     !(obs_source_get_output_flags(src)&OBS_SOURCE_AUDIO)||!obs_source_enabled(src))return true;
  bool dependent=false;auto mark=[](obs_source_t*,obs_source_t*,void*p){*static_cast<bool*>(p)=true;};
  obs_source_enum_filters(src,mark,&dependent);obs_source_enum_full_tree(src,mark,&dependent);
  if(!dependent)c.out.append({utf(obs_source_get_uuid(src)),utf(obs_source_get_name(src)),OBS_SOURCE_AUDIO});
  return true;
 },&ctx);
 for(int i=0;i<routes.size();++i){
  const auto r=routes[i].toObject();
  if(r.value("source").toInt()!=11)continue;
  const auto id=r.value("control").toString(),channel=r.value("channel").toString();
  if(id.isEmpty()||channel.isEmpty())continue;
  QString destination;
  for(const auto&entry:controls){const auto c=entry.toObject();if(c.value("id").toString()==id)destination=c.value("name").toString();}
  if(destination.isEmpty())continue;
  FilterGraphAuxSlot slot;slot.index=i;slot.media=OBS_SOURCE_AUDIO;slot.removesRoute=true;
  slot.label=QString("Sidechain %1 → %2").arg(i+1).arg(destination);
  slot.bound=channel;slot.mode=2;slot.sources=candidates;result.append(slot);
 }
 return result;
}
constexpr auto transientToken="hdsp-filter:v1:";
QList<FilterGraphAuxSlot> framerotControlSlots(obs_source_t*parent,obs_properties_t*p,obs_data_t*d){
 // Require the UUID-aware receiver schema. Older Framerot uses editable names.
 auto*source=obs_properties_get(p,"audio_source");
 auto*filter=obs_properties_get(p,"audio_filter");
 auto*depth=obs_properties_get(p,"audio_depth");
 auto validList=[](obs_property_t*q){return q&&obs_property_visible(q)&&obs_property_enabled(q)&&
   obs_property_get_type(q)==OBS_PROPERTY_LIST&&obs_property_list_type(q)==OBS_COMBO_TYPE_LIST&&
   obs_property_list_format(q)==OBS_COMBO_FORMAT_STRING;};
 if(!validList(source)||!validList(filter)||!depth||!obs_property_visible(depth)||
    !obs_property_enabled(depth)||obs_property_get_type(depth)!=OBS_PROPERTY_INT)return {};
 FilterGraphAuxSlot slot;slot.index=0;slot.media=FilterGraphControlSignal;
 slot.label="Transient → Spectral low/mid/high";
 const auto savedParent=utf(obs_data_get_string(d,"audio_source"));
 const auto savedFilter=utf(obs_data_get_string(d,"audio_filter"));
 slot.mode=savedParent.isEmpty()?0:2;
 if(slot.mode==2){
  slot.bound=savedParent+"/"+(savedFilter.startsWith(transientToken)?savedFilter.mid(int(strlen(transientToken))):savedFilter);
 }
 struct Context{obs_source_t*receiver;QString parentId,filterId;FilterGraphAuxSlot&slot;};
 for(size_t i=0;i<obs_property_list_item_count(source)&&slot.sources.size()<64;++i){
  if(obs_property_list_item_disabled(source,i))continue;
  const auto uuid=utf(obs_property_list_item_string(source,i));
  if(uuid.isEmpty())continue;
  OBSSourceAutoRelease src=obs_get_source_by_uuid(uuid.toUtf8().constData());
  if(!src||src==parent||obs_source_removed(src)||!obs_source_enabled(src)||
     obs_source_get_type(src)!=OBS_SOURCE_TYPE_INPUT||!(obs_source_get_output_flags(src)&OBS_SOURCE_AUDIO))continue;
  Context ctx{parent,savedParent,savedFilter,slot};
  obs_source_enum_filters(src,[](obs_source_t*owner,obs_source_t*f,void*data){
   auto&c=*static_cast<Context*>(data);
   if(c.slot.sources.size()>=64||!f||obs_source_removed(f)||!obs_source_enabled(f)||
      utf(obs_source_get_unversioned_id(f))!="hyperdsp_transient_filter")return;
   OBSDataAutoRelease settings=obs_source_get_settings(f);
   if(!settings||obs_data_get_int(settings,"mode")!=2)return;
   const auto parentId=utf(obs_source_get_uuid(owner)),id=utf(obs_source_get_uuid(f));
   if(parentId.isEmpty()||id.isEmpty())return;
   const auto key=parentId+"/"+id;
   if(std::none_of(c.slot.sources.begin(),c.slot.sources.end(),[&](const auto&s){return s.id==key;}))
    c.slot.sources.append({key,utf(obs_source_get_name(owner))+" / "+utf(obs_source_get_name(f)),FilterGraphControlSignal});
   if(c.slot.mode==2&&parentId==c.parentId&&!c.filterId.startsWith(transientToken)&&
      utf(obs_source_get_name(f))==c.filterId)c.slot.bound=key;
  },&ctx);
 }
 return {slot};
}
QList<FilterGraphAuxSlot> auxSlots(obs_source_t*parent,obs_source_t*f,obs_properties_t*p,obs_data_t*d){
 QList<FilterGraphAuxSlot> result;
 if(!f||!p||!d)return result;
 const auto typeId=utf(obs_source_get_unversioned_id(f));
 if(typeId=="framerot_filter")return framerotControlSlots(parent,p,d);
 if(dspAuxSupported(typeId))return sidechainSlots(parent,p,d);
 if(typeId=="hyperdsp_graph_filter")return graphSidechainSlots(parent,d);
 if(typeId!="hypershader_filter")return result;
 for(int i=0;i<4;++i){
  QByteArray prefix="channel"+QByteArray::number(i);
  auto*g=obs_properties_get(p,(prefix+"_group").constData());
  if(!g||!obs_property_visible(g)||!obs_property_enabled(g)||obs_property_get_type(g)!=OBS_PROPERTY_GROUP)continue;
  auto*group=obs_property_group_content(g);
  auto*type=obs_properties_get(group,(prefix+"_type").constData());
  auto*picker=obs_properties_get(group,(prefix+"_source").constData());
  if(!type||!picker||!obs_property_enabled(type)||!obs_property_enabled(picker)||
     obs_property_get_type(type)!=OBS_PROPERTY_LIST||obs_property_list_format(type)!=OBS_COMBO_FORMAT_INT||
     obs_property_get_type(picker)!=OBS_PROPERTY_LIST||obs_property_list_format(picker)!=OBS_COMBO_FORMAT_STRING)continue;
  bool supports=false;for(size_t j=0;j<obs_property_list_item_count(type);++j)if(obs_property_list_item_int(type,j)==2&&!obs_property_list_item_disabled(type,j))supports=true;
  if(!supports)continue;
  FilterGraphAuxSlot slot;slot.index=i;slot.label=utf(obs_property_description(g));slot.mode=int(obs_data_get_int(d,(prefix+"_type").constData()));
  if(slot.mode==2){
   auto saved=utf(obs_data_get_string(d,(prefix+"_source").constData()));
   if(saved.startsWith(hsPrefix))slot.bound=saved.mid(int(strlen(hsPrefix)));
   else if(!saved.isEmpty()){
    OBSSourceAutoRelease legacy=obs_get_source_by_uuid(obs_data_get_string(d,(prefix+"_uuid").constData()));
    if(!legacy)legacy=obs_get_source_by_name(saved.toUtf8().constData());
    slot.bound=legacy?utf(obs_source_get_uuid(legacy)):saved;
   }
  }
  QSet<QString> seen;
  for(size_t j=0;j<obs_property_list_item_count(picker)&&slot.sources.size()<64;++j){
   if(obs_property_list_item_disabled(picker,j))continue;
   auto value=utf(obs_property_list_item_string(picker,j));if(!value.startsWith(hsPrefix))continue;
   auto id=value.mid(int(strlen(hsPrefix)));if(seen.contains(id))continue;seen.insert(id);
   OBSSourceAutoRelease src=obs_get_source_by_uuid(id.toUtf8().constData());
   if(safeAuxSource(src,parent))slot.sources.append({id,utf(obs_source_get_name(src))});
  }
  result.append(slot);
 }
 return result;
}
}
bool filterGraphAuxSupported(const QString&type){return type=="framerot_filter"||type=="hypershader_filter"||type=="hyperdsp_graph_filter"||dspAuxSupported(type);}
FilterGraphSnapshot readFilterGraphSnapshot(const QString&owner,const QString&filter,bool includeSettings,bool includeAux){
 OBSSourceAutoRelease parent=obs_get_source_by_uuid(owner.toUtf8().constData());
 auto f=attached(parent,filter);if(!f)return {};
 const bool aux=includeAux&&filterGraphAuxSupported(utf(obs_source_get_unversioned_id(f)));
 if(!includeSettings&&!aux)return {};
 OBSDataAutoRelease d=obs_source_get_settings(f);
 const auto before=revision(d);
 if(before.isEmpty())return {};
 OBSProperties p(obs_source_properties(f));
 FilterGraphSnapshot result;
 if(includeSettings)result.settings=read(f,p,d);
 else result.settings.revision=before;
 if(aux)result.auxiliary=auxSlots(parent,f,p,d);
 // A plugin callback may change settings or detach the filter. Do not
 // pair the previous schema with a new revision or a different owner.
 if(revision(d)!=before||result.settings.revision!=before||!attached(parent,filter))return {};
 return result;
}
QList<FilterGraphAuxSlot> readFilterGraphAux(const QString&owner,const QString&filter){
 return readFilterGraphSnapshot(owner,filter,false,true).auxiliary;
}
bool bindFilterGraphAux(const QString&owner,const QString&filter,int index,const QString&source,const QByteArray&expected){
 OBSSourceAutoRelease parent=obs_get_source_by_uuid(owner.toUtf8().constData());
 auto f=attached(parent,filter);if(!f||expected.isEmpty()||index<0||index>3)return false;
 OBSDataAutoRelease d=obs_source_get_settings(f);if(revision(d)!=expected)return false;
 OBSProperties p(obs_source_properties(f));
 const auto available=auxSlots(parent,f,p,d);
 auto it=std::find_if(available.begin(),available.end(),[&](const auto&s){return s.index==index;});
 if(it==available.end()||revision(d)!=expected)return false;
 if(source.isEmpty()){
  if(it->mode!=2)return false;
 }else{
  if(it->mode==2&&it->bound==source)return false;
  if(std::none_of(it->sources.begin(),it->sources.end(),[&](const auto&s){return s.id==source;}))return false;
 }
 if(it->removesRoute){
  const QByteArray raw=obs_data_get_string(d,"graph_json");
  auto graph=QJsonDocument::fromJson(raw).object();auto routes=graph.value("routes").toArray();
  if(index>=routes.size())return false;
  if(source.isEmpty())routes.removeAt(index);
  else{auto route=routes[index].toObject();route["channel"]=source;routes.replace(index,route);}
  graph["routes"]=routes;
  const auto desired=QJsonDocument(graph).toJson(QJsonDocument::Compact);
  if(!applyInspectorGraphRouting(f,raw,desired))return false;
  return recordInspectorGraphRouting(owner,filter,raw,desired);
 }
 if(it->media==FilterGraphControlSignal){
  if(source.isEmpty()){
   obs_data_set_string(d,"audio_source","");
   obs_data_set_string(d,"audio_filter","");
  }else{
   const auto parts=source.split('/');
   if(parts.size()!=2||parts[0].isEmpty()||parts[1].isEmpty())return false;
   obs_data_set_string(d,"audio_source",parts[0].toUtf8().constData());
   obs_data_set_string(d,"audio_filter",(QString(transientToken)+parts[1]).toUtf8().constData());
  }
 }else if(it->media==OBS_SOURCE_AUDIO){
  const QByteArray key="route"+QByteArray::number(index+1)+"_audio_source";
  obs_data_set_string(d,key.constData(),source.toUtf8().constData());
 }else{
 const QByteArray prefix="channel"+QByteArray::number(index);
 obs_data_set_int(d,(prefix+"_type").constData(),source.isEmpty()?0:2);
 obs_data_set_string(d,(prefix+"_source").constData(),source.isEmpty()?"":(QString(hsPrefix)+source).toUtf8().constData());
 obs_data_set_string(d,(prefix+"_uuid").constData(),source.toUtf8().constData());
 }
 auto after=revision(d);
 if(after.isEmpty()||after==expected){OBSDataAutoRelease before=obs_data_create_from_json(expected.constData());obs_source_reset_settings(f,before);return false;}
 obs_source_update(f,d);
 return recordInspectorFilterSettings(owner,filter,expected,after);
}
QByteArray filterGraphRevision(const QString&source,const QString&filter){
 OBSSourceAutoRelease parent=obs_get_source_by_uuid(source.toUtf8().constData());
 auto f=attached(parent,filter);if(!f)return {};
 OBSDataAutoRelease d=obs_source_get_settings(f);return revision(d);
}
bool filterGraphRevisionsMatch(const QString&owner,const QHash<QString,QByteArray>&expected){
 if(expected.isEmpty())return true;
 OBSSourceAutoRelease parent=obs_get_source_by_uuid(owner.toUtf8().constData());
 if(!parent||obs_source_removed(parent))return false;
 QHash<QString,OBSSource> found;
 struct Context{const QHash<QString,QByteArray>&expected;QHash<QString,OBSSource>&found;} context{expected,found};
 obs_source_enum_filters(parent,[](obs_source_t*,obs_source_t*f,void*p){
  auto&ctx=*static_cast<Context*>(p);
  const auto id=utf(obs_source_get_uuid(f));
  if(ctx.expected.contains(id)&&!obs_source_removed(f))ctx.found.insert(id,OBSSource(f));
 },&context);
 // Hold strong references but read settings outside the enumeration lock.
 if(found.size()!=expected.size()||obs_source_removed(parent))return false;
 for(auto it=expected.cbegin();it!=expected.cend();++it){
  const auto f=found.value(it.key());
  if(!f||obs_source_removed(f))return false;
  OBSDataAutoRelease d=obs_source_get_settings(f);
  if(revision(d)!=it.value())return false;
 }
 return true;
}
FilterGraphSettings readFilterGraphSettings(const QString&source,const QString&filter){
 return readFilterGraphSnapshot(source,filter,true,false).settings;
}
bool invokeFilterGraphButton(const QString&source,const QString&filter,const QString&key,const QByteArray&expected){
 OBSSourceAutoRelease parent=obs_get_source_by_uuid(source.toUtf8().constData());
 auto f=attached(parent,filter);if(!f||expected.isEmpty())return false;
 OBSDataAutoRelease d=obs_source_get_settings(f);if(revision(d)!=expected)return false;
 OBSProperties p(obs_source_properties(f));if(!p)return false;
 const auto model=read(f,p,d);
 if(model.revision!=expected||revision(d)!=expected||!attached(parent,filter))return false;
 auto row=std::find_if(model.properties.cbegin(),model.properties.cend(),[&](const auto&r){return r.key==key&&r.kind==OBS_PROPERTY_BUTTON&&r.enabled;});
 if(row==model.properties.cend())return false;
 auto*button=obs_properties_get(p,key.toUtf8().constData());
 if(!button||obs_property_get_type(button)!=OBS_PROPERTY_BUTTON||obs_property_button_type(button)!=OBS_BUTTON_DEFAULT)return false;
 // Native bool requests a property refresh, not confirmation of success.
 // These actions can have non-settings side effects and are not undo edits.
 if(obs_property_button_clicked(button,f))obs_source_update_properties(f);
 return true;
}
bool applyFilterGraphProperty(const QString&source,const QString&filter,const QString&key,const QVariant&value,const QByteArray&expected){
 OBSSourceAutoRelease parent=obs_get_source_by_uuid(source.toUtf8().constData());
 auto f=attached(parent,filter);if(!f)return false;
 OBSDataAutoRelease d=obs_source_get_settings(f);
 if(expected.isEmpty()||revision(d)!=expected)return false;
 OBSProperties p(obs_source_properties(f));if(!p)return false;
 auto model=read(f,p,d);
 if(model.revision!=expected)return false;
 auto it=std::find_if(model.properties.begin(),model.properties.end(),[&](auto&r){return r.key==key;});
 if(it==model.properties.end()||!valid(*it,value)||it->value==value)return false;
 const QByteArray name=key.toUtf8();
 auto*prop=obs_properties_get(p,name.constData());if(!prop)return false;
 // OBS's own property view mutates the live settings object then invokes
 // the declared modified callback. Keep the exact pre-edit snapshot for undo.
 switch(value.userType()){
  case QMetaType::Bool:obs_data_set_bool(d,name.constData(),value.toBool());break;
  case QMetaType::Int:case QMetaType::LongLong:obs_data_set_int(d,name.constData(),value.toLongLong());break;
  case QMetaType::Double:obs_data_set_double(d,name.constData(),value.toDouble());break;
  case QMetaType::QString:obs_data_set_string(d,name.constData(),value.toString().toUtf8().constData());break;
  case QMetaType::QVariantMap:{
   if(it->kind!=OBS_PROPERTY_FONT)return false;
   const auto m=value.toMap();OBSDataAutoRelease font=obs_data_create();
   obs_data_set_string(font,"face",m.value("face").toString().toUtf8().constData());
   obs_data_set_string(font,"style",m.value("style").toString().toUtf8().constData());
   obs_data_set_int(font,"size",m.value("size").toInt());obs_data_set_int(font,"flags",m.value("flags").toInt());
   obs_data_set_obj(d,name.constData(),font);break;
  }
  default:return false;
 }
 obs_property_modified(prop,d);
 auto after=revision(d);
 if(after.isEmpty()){OBSDataAutoRelease before=obs_data_create_from_json(expected.constData());obs_source_reset_settings(f,before);return false;}
 if(after==expected)return false;
 obs_source_update(f,d);
 return recordInspectorFilterSettings(source,filter,expected,after);
}
}
