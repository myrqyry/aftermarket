#include "filter-graph-properties.h"
#include "inspector-edits.h"
#include <obs.hpp>
#include <QMetaType>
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
   case OBS_PROPERTY_BOOL:row.value=obs_data_get_bool(settings,key);break;
   case OBS_PROPERTY_INT:row.value=int(obs_data_get_int(settings,key));row.min=obs_property_int_min(p);row.max=obs_property_int_max(p);row.step=std::max(1,obs_property_int_step(p));row.suffix=utf(obs_property_int_suffix(p));break;
   case OBS_PROPERTY_FLOAT:row.value=obs_data_get_double(settings,key);row.min=obs_property_float_min(p);row.max=obs_property_float_max(p);row.step=obs_property_float_step(p);row.suffix=utf(obs_property_float_suffix(p));if(!std::isfinite(row.min)||!std::isfinite(row.max)||!std::isfinite(row.step)||row.step<=0||row.min>row.max){out.more=true;continue;}break;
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
QByteArray filterGraphRevision(const QString&source,const QString&filter){
 OBSSourceAutoRelease parent=obs_get_source_by_uuid(source.toUtf8().constData());
 auto f=attached(parent,filter);if(!f)return {};
 OBSDataAutoRelease d=obs_source_get_settings(f);return revision(d);
}
FilterGraphSettings readFilterGraphSettings(const QString&source,const QString&filter){
 OBSSourceAutoRelease parent=obs_get_source_by_uuid(source.toUtf8().constData());
 auto f=attached(parent,filter);if(!f)return {};
 OBSDataAutoRelease d=obs_source_get_settings(f);
 OBSProperties p(obs_source_properties(f));
 return read(f,p,d);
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
