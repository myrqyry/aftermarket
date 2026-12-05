#include "diagnostics-dashboard.h"
#include <QApplication>
#include <QTableWidget>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<" "<<#x<<"\n";return 1;}}while(0)
using namespace augment;
static const char *name(void*){return "Fixture";}
static void *create(obs_data_t*,obs_source_t*s){return s;}
static void destroy(void*){}
int main(int argc,char**argv){
 QApplication app(argc,argv);
 CHECK(obs_startup("en-US",nullptr,nullptr));
 obs_source_info info{};info.id="diag_dashboard_fixture";info.type=OBS_SOURCE_TYPE_INPUT;
 info.get_name=name;info.create=create;info.destroy=destroy;
 obs_register_source(&info);
 auto *source=obs_source_create_private(info.id,"Duplicate name",nullptr);
 auto *second=obs_source_create_private(info.id,"Duplicate name",nullptr);
 auto *replacement=obs_source_create_private(info.id,"Duplicate name",nullptr);
 CHECK(source&&second&&replacement);
 {
  DiagnosticSnapshot sample;
  sample.budget=RenderloomDiagnostics::Budget{16384,268435456};
  sample.instances.append({OBSGetWeakRef(source),"Sight","Duplicate name",true,{{"Captures",120,false},{"Texture",16384,true}}});
  sample.instances.append({OBSGetWeakRef(second),"Sight","Duplicate name",true,{{"Captures",7,false}}});
  int reads=0;
  DiagnosticsDashboard dialog(nullptr,[&]{++reads;return sample;},
      []{return std::optional<GpuMemorySample>{{2ULL*1024*1024*1024,8ULL*1024*1024*1024,"Fixture GPU"}};});
  dialog.show();app.processEvents();
  auto *table=dialog.findChild<QTableWidget*>("aftermarket-diagnostics-table");
  auto *refresh=dialog.findChild<QPushButton*>("aftermarket-diagnostics-refresh");
  auto *live=dialog.findChild<QCheckBox*>("aftermarket-diagnostics-live");
  auto *summary=dialog.findChild<QLabel*>("aftermarket-diagnostics-memory");
  CHECK(table&&refresh&&live&&summary&&reads==1&&!live->isChecked());
  CHECK(table->rowCount()==3&&table->item(0,4)->text()=="—");
  CHECK(summary->text().contains("2.0 / 8.0 GiB")&&summary->text().contains("16.0 KiB / 256.0 MiB"));
  auto *stableCell=table->item(0,0);
  sample.instances[0].metrics[0].value=125;
  sample.instances[1].metrics[0].value=9;
  refresh->click();
  CHECK(reads==2&&table->item(0,4)->text()=="+5"&&table->item(2,4)->text()=="+2");
  CHECK(table->item(0,0)==stableCell);
  CHECK(table->item(1,4)->text()=="—");
  sample.instances[0].metrics[0].value=1;refresh->click();
  CHECK(table->item(0,4)->text()=="—");
  sample.instances[0].metrics[0].value.reset();refresh->click();
  CHECK(table->item(0,3)->text()=="Unavailable"&&table->item(0,4)->text()=="—");
  sample.instances[0].metrics[0].value=99;refresh->click();
  CHECK(table->item(0,4)->text()=="—");
  sample.instances[0].enabled=false;sample.instances[0].metrics[0].value=100;refresh->click();
  CHECK(table->item(0,4)->text()=="—");
  sample.instances[0].enabled=true;sample.instances[0].identity=OBSGetWeakRef(replacement);refresh->click();
  CHECK(table->item(0,4)->text()=="—"); // instance replaced, no reused baseline
  sample.instances[0].status="Waiting for GPU admission";
  refresh->click();
  CHECK(table->item(0,5)&&table->item(0,5)->text()=="Waiting for GPU admission");
  dialog.hide();app.processEvents();
  live->setChecked(true);
  CHECK(!dialog.samplingActive());
  dialog.show();app.processEvents();CHECK(dialog.samplingActive());
  dialog.hide();app.processEvents();CHECK(!dialog.samplingActive());
 }
 obs_source_release(replacement);obs_source_release(second);obs_source_release(source);
 obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
 obs_shutdown();
 std::cout<<"DIAGNOSTICS_DASHBOARD_PASS\n";
}
