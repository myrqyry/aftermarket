#include "diagnostics-dashboard.h"
#include <QApplication>
#include <QTableWidget>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QPlainTextEdit>
#include <QTemporaryFile>
#include <QDir>
#include <QLineEdit>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<" "<<#x<<"\n";return 1;}}while(0)
using namespace augment;
static const char *name(void*){return "Fixture";}
static int invoked=0;
static long long revision=7;
static bool clearRequired=false;
static void *create(obs_data_t*,obs_source_t*s){
    proc_handler_add(obs_source_get_proc_handler(s),"void mqr_inference_recovery_v1(in bool execute, in int revision, in bool confirm, out bool available, out bool clear_required, out int current_revision, out bool accepted)",[](void*,calldata_t*c){
        calldata_set_bool(c,"available",true);calldata_set_bool(c,"clear_required",clearRequired);calldata_set_int(c,"current_revision",revision);
        const bool ok=calldata_bool(c,"execute")&&calldata_int(c,"revision")==revision&&(!clearRequired||calldata_bool(c,"confirm"));
        if(ok)++invoked;calldata_set_bool(c,"accepted",ok);
    },nullptr);return s;
}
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
 obs_source_info known=info;known.id="lll.sound.dac_filter";known.type=OBS_SOURCE_TYPE_FILTER;obs_register_source(&known);
 auto *codec=obs_source_create_private(known.id,"Codec",nullptr);
 CHECK(source&&second&&replacement&&codec);
 {
  DiagnosticSnapshot sample;
  sample.budget=RenderloomDiagnostics::Budget{16384,268435456,0};
  sample.shaderGraphReserved=262144;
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
  CHECK(summary->text().contains("HyperShader graph reservations: 256.0 KiB"));
  CHECK(summary->text().contains("Current cache allowance: 0 B"));
  // Historical reports are explicit, local, independent of the live refresh.
  auto *historical=dialog.findChild<QPushButton*>("aftermarket-diagnostics-historical");
  CHECK(historical);
  historical->click();app.processEvents();
  auto *history=dialog.findChild<QDialog*>("aftermarket-historical-diagnostics");
  CHECK(history&&history->isVisible()&&reads==1);
  auto *log=history->findChild<QPushButton*>("aftermarket-historical-log");
  auto *crash=history->findChild<QPushButton*>("aftermarket-historical-crash");
  auto *clear=history->findChild<QPushButton*>("aftermarket-historical-clear");
  auto *review=history->findChild<QPlainTextEdit*>("aftermarket-historical-review");
  CHECK(log&&crash&&clear&&review&&review->isReadOnly()&&!clear->isEnabled());
  QTemporaryFile localLog(QDir::tempPath()+"/history-log-XXXXXX.txt");
  CHECK(localLog.open()&&localLog.write("12:00:01.001: NVENC error: PRIVATE_HISTORY\n")>0&&localLog.flush());
  auto choose=[&](QPushButton *button,const QString &path){
    button->click();app.processEvents();
    auto *picker=qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
    if(!picker)return false;
    auto *filename=picker->findChild<QLineEdit*>("fileNameEdit");
    if(!filename)return false;
    filename->setText(path);app.processEvents();
    QMetaObject::invokeMethod(picker,"accept",Qt::DirectConnection);app.processEvents();return true;
  };
  CHECK(choose(log,localLog.fileName()));
  CHECK(review->toPlainText().contains("Encoder")&&!review->toPlainText().contains("PRIVATE_HISTORY")&&clear->isEnabled()&&reads==1);
  CHECK(choose(crash,localLog.fileName()));
  CHECK(review->toPlainText().contains("Unrecognized OBS Windows crash report"));
  clear->click();CHECK(review->toPlainText().isEmpty()&&!clear->isEnabled());
  history->close();app.processEvents();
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
  sample.instances[0].recovery={true,false,7};refresh->click();
  auto *retry=dialog.findChild<QPushButton*>("aftermarket-diagnostics-retry");
  CHECK(retry);table->selectRow(0);CHECK(retry->isEnabled());
  // Fixture source ID is intentionally not a supported producer. It must
  // never receive a recovery call even if a snapshot advertises one.
  retry->click();CHECK(invoked==0);
  sample.instances[0].identity=OBSGetWeakRef(codec);refresh->click();table->selectRow(0);
  retry->click();CHECK(invoked==1);
  revision=8;retry->click();CHECK(invoked==1); // stale revision refused
  sample.instances[0].recovery={true,true,8};clearRequired=true;
  CHECK(!requestRecovery(sample.instances[0],false)&&invoked==1);
  CHECK(requestRecovery(sample.instances[0],true)&&invoked==2);
  refresh->click();table->selectRow(0);
  QTimer::singleShot(0,[]{if(auto*box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))box->button(QMessageBox::Cancel)->click();});
  retry->click();CHECK(invoked==2);
  QTimer::singleShot(0,[]{if(auto*box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))box->button(QMessageBox::Yes)->click();});
  retry->click();CHECK(invoked==3);
  dialog.hide();app.processEvents();
  live->setChecked(true);
  CHECK(!dialog.samplingActive());
  dialog.show();app.processEvents();CHECK(dialog.samplingActive());
  dialog.hide();app.processEvents();CHECK(!dialog.samplingActive());
 }
 obs_source_release(codec);obs_source_release(replacement);obs_source_release(second);obs_source_release(source);
 obs_queue_task(OBS_TASK_DESTROY,[](void*){},nullptr,true);
 obs_shutdown();
 std::cout<<"DIAGNOSTICS_DASHBOARD_PASS\n";
}
