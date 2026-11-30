#include "source-actions.h"
#include <obs.h>
#include <QCoreApplication>
#include <iostream>
#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL " << __LINE__ << " " << #x << '\n'; return 1; } } while(false)

static const char *manifest = R"([{"id":"next","label":"Next item"},{"id":"toggle","label":"Toggle"}])";
static int calls = 0;
static void discover(void *,calldata_t *c){calldata_set_string(c,"json",manifest);}
static void invoke(void *,calldata_t *c){
    const bool ok=QString::fromUtf8(calldata_string(c,"id"))=="next";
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
    info.output_flags=OBS_SOURCE_ASYNC_VIDEO;info.get_name=name;info.create=create;info.destroy=destroy;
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
    obs_source_remove(source);
    CHECK(!catalog.run(next[0].id,"collection-A")&&calls==1);
    catalog.clear();
    obs_source_release(source);obs_source_release(priv);
    obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
    obs_shutdown();
    std::cout<<"SOURCE_ACTIONS_PASS\n";
}
