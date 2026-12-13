#include "source-actions.h"
#include <obs.h>
#include <QCoreApplication>
#include <iostream>
#include <algorithm>
#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL " << __LINE__ << " " << #x << '\n'; return 1; } } while(false)

static const char *manifest = R"([{"id":"next","label":"Next item"},{"id":"toggle","label":"Toggle"}])";
static int calls = 0;
static void discover(void *,calldata_t *c){calldata_set_string(c,"json",manifest);}
static void invoke(void *,calldata_t *c){
    const auto id=QString::fromUtf8(calldata_string(c,"id"));
    const bool ok=id=="next"||id=="open_panel";
    if(ok)++calls;
    calldata_set_bool(c,"accepted",ok);
}
static const char *name(void*){return "Action fixture";}
static void *create(obs_data_t*,obs_source_t *source){
    auto *proc=obs_source_get_proc_handler(source);
    proc_handler_add(proc,"void mqr_source_actions_v1(out string json)",discover,nullptr);
    proc_handler_add(proc,"void mqr_source_action_v1(string id, out bool accepted)",invoke,nullptr);
    return new int(0);
}
static void destroy(void *data){delete static_cast<int*>(data);}
static int editorCalls=0,otherButtonCalls=0;
static bool editorVisible=true,editorEnabled=true,editorTypeValid=true;
static bool openEditor(obs_properties_t*,obs_property_t*,void *data){
    if(!data)return false;
    ++*static_cast<int*>(data);++editorCalls;return true;
}
static bool unrelated(obs_properties_t*,obs_property_t*,void*){++otherButtonCalls;return true;}
static void *createCompanion(obs_data_t*,obs_source_t*){return new int(0);}
static obs_properties_t *companionProperties(void *data){
    auto *p=obs_properties_create();
    auto *button=editorTypeValid?obs_properties_add_button2(p,"open_filter_graph","Open Filter Graph",openEditor,data):
        obs_properties_add_text(p,"open_filter_graph","Wrong property type",OBS_TEXT_DEFAULT);
    obs_property_set_visible(button,editorVisible);
    obs_property_set_enabled(button,editorEnabled);
    obs_properties_add_button2(p,"unrelated","Unrelated",unrelated,data);
    return p;
}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    using namespace augment;
    CHECK(parseSourceActions(manifest).size()==2);
    CHECK(parseSourceActions(R"([{"id":"next","label":"a"},{"id":"next","label":"b"}])").isEmpty());
    CHECK(parseSourceActions(R"([{"id":"bad space","label":"a"}])").isEmpty());
    CHECK(parseSourceActions(R"([{"id":"a","label":12}])").isEmpty());
    CHECK(parseSourceActions(QByteArray(9000,'x')).isEmpty());
    CHECK(obs_startup("en-US",nullptr,nullptr));
    obs_source_info info{};info.id="am-action-fixture";info.type=OBS_SOURCE_TYPE_INPUT;
    info.output_flags=OBS_SOURCE_ASYNC_VIDEO|OBS_SOURCE_AUDIO;info.get_name=name;info.create=create;info.destroy=destroy;
    obs_register_source(&info);
    auto *source=obs_source_create(info.id,"Media fixture",nullptr,nullptr);
    auto *priv=obs_source_create_private(info.id,"Private fixture",nullptr);
    CHECK(source&&priv);
    SourceActionCatalog catalog;
    auto choices=catalog.discover("collection-A");
    CHECK(choices.size()==2&&choices[0].confirm&&choices[0].group.contains("Media fixture"));
    const auto token=choices[0].id;
    CHECK(!catalog.run(token,"collection-B")&&calls==0);
    CHECK(!catalog.run("source-action:unknown","collection-A")&&calls==0);
    CHECK(!catalog.run(choices[1].id,"collection-A")&&calls==0);
    CHECK(catalog.run(token,"collection-A")&&calls==1);
    manifest=R"([{"id":"next","label":"Changed action"}])";
    CHECK(!catalog.run(token,"collection-A")&&calls==1);
    manifest=R"([{"id":"next","label":"Next item"}])";
    auto next=catalog.discover("collection-A");
    CHECK(next.size()==1&&!catalog.run(token,"collection-A"));
    CHECK(!sourcePanelAvailable(source)&&!openSourcePanel(source));
    manifest=R"([{"id":"open_panel","label":"Open panel"}])";
    CHECK(sourcePanelAvailable(source)&&!sourcePanelAvailable(priv));
    CHECK(openSourcePanel(source)&&calls==2);
    manifest=R"([{"id":"next","label":"Next item"}])";
    CHECK(!openSourcePanel(source)&&calls==2);
    calls=1;
    obs_source_remove(source);
    CHECK(!catalog.run(next[0].id,"collection-A")&&calls==1);
    catalog.clear();
    info.id="am-action-filter";info.type=OBS_SOURCE_TYPE_FILTER;info.output_flags=OBS_SOURCE_VIDEO;
    obs_register_source(&info);
    auto *owner=obs_source_create("am-action-fixture","Filter owner",nullptr,nullptr);
    auto *other=obs_source_create("am-action-fixture","Other owner",nullptr,nullptr);
    auto *filter=obs_source_create(info.id,"Preset filter",nullptr,nullptr);
    CHECK(owner&&other&&filter);
    obs_source_filter_add(owner,filter);
    auto filterChoices=catalog.discover("collection-A");
    auto found=std::find_if(filterChoices.cbegin(),filterChoices.cend(),[](const CommandChoice &c){
        return c.group.contains("Filter owner")&&c.group.contains("Preset filter");
    });
    CHECK(found!=filterChoices.cend());
    auto filterToken=found->id;
    CHECK(catalog.run(filterToken,"collection-A")&&calls==2);
    obs_source_set_name(filter,"Renamed filter");
    CHECK(catalog.run(filterToken,"collection-A")&&calls==3);
    obs_source_filter_remove(owner,filter);
    CHECK(!catalog.run(filterToken,"collection-A"));
    obs_source_filter_add(other,filter);
    CHECK(!catalog.run(filterToken,"collection-A")&&calls==3);
    obs_source_filter_remove(other,filter);
    // Optional atkAudio bridge uses ordinary OBS instance properties, not a
    // private symbol or an implicit dependency. Other buttons stay private.
    obs_source_info companion{};companion.id="atkaudio_plugin_host2";
    companion.type=OBS_SOURCE_TYPE_FILTER;companion.output_flags=OBS_SOURCE_AUDIO;
    companion.get_name=name;companion.create=createCompanion;companion.destroy=destroy;
    companion.get_properties=companionProperties;
    obs_register_source(&companion);
    auto *host=obs_source_create_private(companion.id,"VST graph",nullptr);
    CHECK(host);obs_source_filter_add(owner,host);CHECK(obs_filter_get_parent(host)==owner);
    auto choiceFor=[&](const QList<CommandChoice>& choices){
        return std::find_if(choices.cbegin(),choices.cend(),[](const CommandChoice& c){
            return c.group.contains("VST graph")&&c.label.contains("Open atkAudio");
        });
    };
    auto companionChoices=catalog.discover("collection-A");
    auto editor=choiceFor(companionChoices);
    CHECK(editor!=companionChoices.cend());
    CHECK(std::count_if(companionChoices.cbegin(),companionChoices.cend(),[](const auto &c){return c.group.contains("VST graph");})==1);
    auto editorToken=editor->id;
    CHECK(!catalog.run(editorToken,"collection-B")&&editorCalls==0);
    CHECK(catalog.run(editorToken,"collection-A")&&editorCalls==1&&otherButtonCalls==0);
    editorEnabled=false;
    CHECK(!catalog.run(editorToken,"collection-A")&&editorCalls==1);
    editorEnabled=true;editorVisible=false;
    CHECK(!catalog.run(editorToken,"collection-A")&&editorCalls==1);
    editorVisible=true;editorTypeValid=false;
    CHECK(!catalog.run(editorToken,"collection-A")&&editorCalls==1);
    editorTypeValid=true;
    obs_source_filter_remove(owner,host);
    CHECK(!catalog.run(editorToken,"collection-A")&&editorCalls==1);
    obs_source_filter_add(other,host);
    CHECK(!catalog.run(editorToken,"collection-A")&&editorCalls==1);
    obs_source_filter_remove(other,host);obs_source_release(host);
    CHECK(otherButtonCalls==0);
    catalog.clear();
    obs_source_release(filter);obs_source_release(owner);obs_source_release(other);
    obs_source_release(source);obs_source_release(priv);
    obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
    obs_shutdown();
    std::cout<<"SOURCE_ACTIONS_PASS\n";
}
