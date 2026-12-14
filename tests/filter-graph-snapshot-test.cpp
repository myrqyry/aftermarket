#include "filter-graph-properties.h"
#include <obs.hpp>
#include <QCoreApplication>
#include <QHash>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
static int propertyCalls=0,actionCalls=0;
static bool mutateDuringProperties=false;
static const char *name(void*){return "Snapshot fixture";}
static void *create(obs_data_t*,obs_source_t *s){return s;}
static void destroy(void*){}
static void defaults(obs_data_t*d){
 obs_data_set_default_int(d,"route1_source",11);
 obs_data_set_default_int(d,"route1_target",1);
 obs_data_set_default_int(d,"amount",3);
}
static obs_properties_t *props(void*context){
 ++propertyCalls;
 if(mutateDuringProperties){
  OBSDataAutoRelease current=obs_source_get_settings(static_cast<obs_source_t*>(context));
  obs_data_set_int(current,"amount",9);
 }
 auto*p=obs_properties_create();
 auto*s=obs_properties_add_list(p,"route1_source","Input",OBS_COMBO_TYPE_LIST,OBS_COMBO_FORMAT_INT);
 obs_property_list_add_int(s,"Sidechain",11);
 auto*t=obs_properties_add_list(p,"route1_target","Target",OBS_COMBO_TYPE_LIST,OBS_COMBO_FORMAT_INT);
 obs_property_list_add_int(t,"Gain",1);
 obs_properties_add_list(p,"route1_audio_source","Provider",OBS_COMBO_TYPE_LIST,OBS_COMBO_FORMAT_STRING);
 obs_properties_add_button2(p,"run","Run",[](obs_properties_t*,obs_property_t*,void*){++actionCalls;return false;},nullptr);
 auto *disabled=obs_properties_add_button2(p,"disabled","Disabled",[](obs_properties_t*,obs_property_t*,void*){++actionCalls;return false;},nullptr);
 obs_property_set_enabled(disabled,false);
 auto *hidden=obs_properties_add_button2(p,"hidden","Hidden",[](obs_properties_t*,obs_property_t*,void*){++actionCalls;return false;},nullptr);
 obs_property_set_visible(hidden,false);
 obs_properties_add_int(p,"amount","Amount",0,10,1);
 return p;
}
int main(int argc,char**argv){
 QCoreApplication app(argc,argv);
 CHECK(obs_startup("en-US",nullptr,nullptr));
 {
 obs_source_info input{};input.id="am_snapshot_input";input.type=OBS_SOURCE_TYPE_INPUT;
 input.output_flags=OBS_SOURCE_AUDIO;input.get_name=name;input.create=create;input.destroy=destroy;
 obs_register_source(&input);
 obs_source_info filter=input;filter.id="hyperdsp_dynamics_filter";filter.type=OBS_SOURCE_TYPE_FILTER;
 filter.get_defaults=defaults;filter.get_properties=props;obs_register_source(&filter);
 OBSSourceAutoRelease owner=obs_source_create(input.id,"Owner",nullptr,nullptr);
 OBSSourceAutoRelease other=obs_source_create(input.id,"Other",nullptr,nullptr);
 OBSSourceAutoRelease f=obs_source_create_private(filter.id,"Dynamics",nullptr);
 CHECK(owner&&other&&f);
 obs_source_filter_add(owner,f);
 QString oid=QString::fromUtf8(obs_source_get_uuid(owner)),fid=QString::fromUtf8(obs_source_get_uuid(f));
 propertyCalls=0;
 auto snapshot=augment::readFilterGraphSnapshot(oid,fid,true,true);
 CHECK(propertyCalls==1);
 CHECK(!snapshot.settings.revision.isEmpty()&&snapshot.auxiliary.size()==1);
 CHECK(snapshot.auxiliary.first().label.contains("Gain"));
 CHECK(snapshot.settings.properties.size()==6);
 auto amount=snapshot.settings.properties.last();
 CHECK(amount.key=="amount"&&amount.value.toInt()==3);
 OBSSourceAutoRelease second=obs_source_create_private(filter.id,"Second dynamics",nullptr);
 CHECK(second);
 obs_source_filter_add(owner,second);
 const QString sid=QString::fromUtf8(obs_source_get_uuid(second));
 const QHash<QString,QByteArray> expected{{fid,snapshot.settings.revision},{sid,augment::filterGraphRevision(oid,sid)}};
 CHECK(augment::filterGraphRevisionsMatch(oid,expected));
 CHECK(augment::filterGraphRevisionsMatch(oid,{}));
 CHECK(!augment::filterGraphRevisionsMatch(QString::fromUtf8(obs_source_get_uuid(other)),expected));
 CHECK(propertyCalls==1);

 OBSDataAutoRelease data=obs_source_get_settings(f);
 obs_data_set_int(data,"amount",7);obs_source_update(f,data);
 CHECK(!augment::filterGraphRevisionsMatch(oid,expected));
 CHECK(propertyCalls==1);

 auto updated=augment::readFilterGraphSnapshot(oid,fid,true,true);
 CHECK(propertyCalls==2&&updated.settings.revision!=snapshot.settings.revision);
 CHECK(updated.settings.properties.last().value.toInt()==7);
 auto auxOnly=augment::readFilterGraphSnapshot(oid,fid,false,true);
 CHECK(propertyCalls==3&&auxOnly.settings.properties.isEmpty()&&auxOnly.auxiliary==updated.auxiliary);
 CHECK(auxOnly.settings.revision==updated.settings.revision);
 auto unrelated=augment::readFilterGraphSnapshot(QString::fromUtf8(obs_source_get_uuid(other)),fid,true,true);
 CHECK(propertyCalls==3&&unrelated.settings.revision.isEmpty()&&unrelated.auxiliary.isEmpty());
 mutateDuringProperties=true;
 auto changed=augment::readFilterGraphSnapshot(oid,fid,true,true);
 mutateDuringProperties=false;
 CHECK(propertyCalls==4&&changed.settings.revision.isEmpty()&&changed.auxiliary.isEmpty());
 auto recovered=augment::readFilterGraphSnapshot(oid,fid,true,true);
 CHECK(propertyCalls==5&&recovered.settings.properties.last().value.toInt()==9);

 const QHash<QString,QByteArray> current{{fid,recovered.settings.revision},{sid,augment::filterGraphRevision(oid,sid)}};
 CHECK(augment::filterGraphRevisionsMatch(oid,current));
 obs_source_filter_remove(owner,second);
 CHECK(!augment::filterGraphRevisionsMatch(oid,current));
 CHECK(propertyCalls==5);
 CHECK(!augment::invokeFilterGraphButton(oid,fid,"run",snapshot.settings.revision));
 CHECK(!augment::invokeFilterGraphButton(oid,fid,"disabled",recovered.settings.revision));
 CHECK(!augment::invokeFilterGraphButton(oid,fid,"hidden",recovered.settings.revision));
 CHECK(!augment::invokeFilterGraphButton(QString::fromUtf8(obs_source_get_uuid(other)),fid,"run",recovered.settings.revision));
 CHECK(!augment::invokeFilterGraphButton(oid,fid,"amount",recovered.settings.revision));
 CHECK(actionCalls==0);
 CHECK(augment::invokeFilterGraphButton(oid,fid,"run",recovered.settings.revision));
 CHECK(actionCalls==1);
 const auto beforeDetach=propertyCalls;
 obs_source_filter_remove(owner,f);
 auto detached=augment::readFilterGraphSnapshot(oid,fid,true,true);
 CHECK(!augment::invokeFilterGraphButton(oid,fid,"run",recovered.settings.revision)&&actionCalls==1);
 CHECK(propertyCalls==beforeDetach&&detached.settings.revision.isEmpty()&&detached.auxiliary.isEmpty());
 }
 obs_shutdown();return 0;
}
