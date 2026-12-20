#include "health-stats.h"
#include "health-resources.h"
#include <QStorageInfo>
#include <QElapsedTimer>
#include <QThread>
#include "menu-settings-corner.h"
#include "action-strip.h"
#include "menu-bar-compact.h"
#include <QStatusBar>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QApplication>
#include <QMainWindow>
#include <QToolButton>
#include <QTemporaryDir>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<" "<<#x<<"\n";return 1;}}while(0)
using namespace augment;
int main(int argc,char**argv){
 QApplication app(argc,argv);
 HealthPolicy policy;HealthSample s;s.rendered=100;s.renderMissed=7;s.encoded=100;s.encodeSkipped=3;
 s.stream=true;s.streamId=1;s.networkDropped=10;s.obsCpu=20;s.systemCpu=30;s.gpu=50;s.renderBudget=25;
 CHECK(policy.update(s).isEmpty()); // historical counters aren't new trouble
 s.renderMissed++;s.rendered+=60;CHECK(policy.update(s).contains("Rendering lag"));
 for(int i=0;i<5;i++)CHECK(!policy.update(s).isEmpty());
 CHECK(policy.update(s).isEmpty());
 s.networkDropped++;CHECK(policy.update(s).contains("Network drops"));
 s.stream=false;CHECK(!policy.update(s).contains("Network drops"));
 s.stream=true;s.streamId=2;s.networkDropped=100;CHECK(policy.update(s).isEmpty());
 s.reconnecting=true;CHECK(policy.update(s).contains("Reconnecting"));
 s.stream=false;s.reconnecting=false;policy.update(s);
 s.gpu=95;CHECK(policy.update(s).isEmpty());CHECK(policy.update(s).isEmpty());CHECK(policy.update(s).contains("GPU load"));
 s.gpu.reset();CHECK(!policy.update(s).contains("GPU load"));
 s.systemCpu=94;policy.update(s);policy.update(s);CHECK(policy.update(s).contains("System CPU"));
 s.systemCpu=50;s.encodeSkipped++;CHECK(policy.update(s).contains("Encoding lag"));
 s.encodeSkipped=0;s.encoded=0;policy.reset();CHECK(policy.update(s).isEmpty());
 HealthPolicy memoryPolicy;HealthSample memory;
 memory.gpuMemory=GpuMemorySample{7600,8000,"Fixture GPU"};
 CHECK(memoryPolicy.update(memory).isEmpty());
 CHECK(memoryPolicy.update(memory).isEmpty());
 CHECK(memoryPolicy.update(memory).contains("VRAM occupancy"));
 memory.gpuMemory=GpuMemorySample{8100,8000,"Fixture GPU"};
 CHECK(memoryPolicy.update(memory).isEmpty());
 memory.gpuMemory=GpuMemorySample{7900,8000,"Fixture GPU"};
 memoryPolicy.update(memory);memoryPolicy.update(memory);
 CHECK(memoryPolicy.update(memory).contains("VRAM occupancy"));
 memory.gpuMemory=GpuMemorySample{7900,8000,"Other GPU"};
 CHECK(memoryPolicy.update(memory).isEmpty());
 CHECK(memoryPolicy.update(memory).isEmpty());
 CHECK(memoryPolicy.update(memory).contains("VRAM occupancy"));
 memory.gpuMemory=GpuMemorySample{0,0,"Other GPU"};
 CHECK(memoryPolicy.update(memory).isEmpty());
 memory.gpuMemory.reset();CHECK(memoryPolicy.update(memory).isEmpty());
 HealthPolicy mediaPolicy;HealthSample media;
 media.mediaIssues={"Camera feed — VOD clock stalled"};
 CHECK(mediaPolicy.update(media).contains("Media playback"));
 media.mediaIssues.clear();
 CHECK(!mediaPolicy.update(media).contains("Media playback"));
 // Disk alerts are immediate, recover, and never treat unavailable as zero.
 HealthPolicy micPolicy;HealthSample mic;
 mic.mutedMicrophones={"Mic/Aux"};
 CHECK(micPolicy.update(mic).isEmpty());
 mic.recording=true;
 CHECK(micPolicy.update(mic).isEmpty()); // optional, off by default
 micPolicy.setMicWarnings(true);
 CHECK(micPolicy.update(mic).contains("Microphone muted"));
 mic.recording=false;
 CHECK(micPolicy.update(mic).isEmpty());
 mic.stream=true;
 CHECK(micPolicy.update(mic).contains("Microphone muted"));
 mic.mutedMicrophones.clear();
 CHECK(micPolicy.update(mic).isEmpty());
 HealthPolicy diskPolicy;HealthSample disk;
 CHECK(diskPolicy.update(disk).isEmpty());
 disk.recordingFreeBytes=4ULL*1024*1024*1024;
 CHECK(diskPolicy.update(disk).contains("Recording disk space"));
 disk.recordingFreeBytes=8ULL*1024*1024*1024;
 for(int i=0;i<6;++i)diskPolicy.update(disk);
 CHECK(diskPolicy.update(disk).isEmpty());
 diskPolicy.setDiskWarningGiB(10);
 disk.recordingFreeBytes=8ULL*1024*1024*1024;
 CHECK(diskPolicy.update(disk).contains("Recording disk space"));
 diskPolicy.reset();
 diskPolicy.setDiskWarningGiB(5);
 disk.recordingFreeBytes=0;
 CHECK(diskPolicy.update(disk).contains("Recording disk space"));
 disk.recordingFreeBytes.reset();
 CHECK(diskPolicy.update(disk).isEmpty());
 // Real filesystem probe on the owned worker. No UI-thread disk query,
 // no OS-drive fallback for nonexistent recording destinations.
 {
  QTemporaryDir directory;CHECK(directory.isValid());
  HealthResources resources;resources.start();
  QElapsedTimer elapsed;elapsed.start();
  ResourceSample actual;
  while(elapsed.elapsed()<6000){
   actual=resources.latest(directory.path());
   if(actual.recordingFreeBytes)break;
   QThread::msleep(20);
  }
  CHECK(actual.recordingFreeBytes.has_value());
  if(qEnvironmentVariableIsSet("AM_EXPECT_VRAM")){
   CHECK(actual.gpuMemory&&actual.gpuMemory->valid());
   std::cout<<"VRAM_NATIVE used="<<actual.gpuMemory->usedBytes
            <<" total="<<actual.gpuMemory->totalBytes
            <<" label="<<actual.gpuMemory->label.toStdString()<<" PASS=1\n";
  }
  const QStorageInfo expected(directory.path());
  CHECK(expected.isValid()&&expected.isReady());
  CHECK(*actual.recordingFreeBytes<=uint64_t(expected.bytesTotal()));
  CHECK(!resources.latest(directory.filePath("missing")).recordingFreeBytes);
  QThread::msleep(2200);
  CHECK(!resources.latest(directory.filePath("missing")).recordingFreeBytes);
  CHECK(!resources.latest("").recordingFreeBytes);
  resources.stop();
 }
 QTemporaryDir tmp;QMainWindow main;main.menuBar()->setNativeMenuBar(false);main.menuBar()->addMenu("File");main.resize(800,400);main.show();HealthSample sample;
 QAction settings("Settings",&main);MenuSettingsCorner corner(main.menuBar(),&settings);
 auto*host=main.findChild<QWidget*>("aftermarket-menu-settings-host");CHECK(host);
 auto*gear=host->findChild<QToolButton*>("aftermarket-menu-settings");CHECK(gear);
 {
  HealthStats widget(&main,tmp.filePath("health.ini"),[&]{return sample;},false);
  auto*b=main.findChild<QToolButton*>("aftermarket-health-stats");CHECK(b&&b->isHidden()&&widget.enabled());
  int diagnostics=0,output=0,storage=0,unmute=0;
  HealthMicrophone requested;
  widget.setTriageCallbacks({[&]{++diagnostics;},[&]{++output;},[&]{++storage;},
     [&](const HealthMicrophone &target){++unmute;requested=target;sample.mutedMicrophones.clear();sample.microphoneTargets.clear();return true;}});
  auto popup=[&](){b->click();app.processEvents();return b->findChild<QMenu*>("aftermarket-health-triage");};
  auto action=[](QMenu *m,const QString &id)->QAction*{return m?m->findChild<QAction*>(id):nullptr;};
  sample.stream=true;sample.streamId=42;sample.reconnecting=true;
  sample.recordingFreeBytes=512ULL*1024*1024;
  sample.gpu=99;widget.poll();widget.poll();widget.poll();
  auto *triage=popup();
  CHECK(triage&&action(triage,"aftermarket-health-output")&&action(triage,"aftermarket-health-diagnostics")&&action(triage,"aftermarket-health-storage"));
  CHECK(diagnostics==0&&output==0&&storage==0&&unmute==0);
  action(triage,"aftermarket-health-output")->trigger();triage->close();app.processEvents();CHECK(output==1);
  triage=popup();CHECK(triage);action(triage,"aftermarket-health-diagnostics")->trigger();triage->close();app.processEvents();CHECK(diagnostics==1);
  triage=popup();CHECK(triage);action(triage,"aftermarket-health-storage")->trigger();triage->close();app.processEvents();CHECK(storage==1);
  CHECK(widget.setMicWarnings(true));
  sample=HealthSample{};sample.recording=true;sample.mutedMicrophones={"Same name"};
  sample.microphoneTargets={{3,"first-uuid","Same name","fixture-collection"}};
  widget.setEnabled(false);widget.setEnabled(true);widget.poll();
  triage=popup();CHECK(triage&&action(triage,"aftermarket-health-unmute-3")&&!action(triage,"aftermarket-health-storage"));
  // A popup opened before a slot replacement must not dispatch its stale target.
  sample.microphoneTargets={{3,"replacement-uuid","Same name","fixture-collection"}};
  widget.poll();
  action(triage,"aftermarket-health-unmute-3")->trigger();triage->close();app.processEvents();CHECK(unmute==0);
  triage=popup();CHECK(triage&&action(triage,"aftermarket-health-unmute-3"));
  action(triage,"aftermarket-health-unmute-3")->trigger();triage->close();app.processEvents();
  CHECK(unmute==1&&requested.uuid=="replacement-uuid"&&b->isHidden());
  CHECK(widget.setMicWarnings(false));sample=HealthSample{};
  sample.mediaIssues={"Camera feed — VOD clock stalled"};
  widget.poll();CHECK(!b->isHidden()&&b->text()=="Media playback"&&b->toolTip().contains("Camera feed — VOD clock stalled"));
  CHECK(b->property("alertSeverity").toString()=="warning");
  sample.mediaIssues.clear();widget.poll();CHECK(b->isHidden());
  sample.gpuMemory=GpuMemorySample{uint64_t(7.75*1024*1024*1024),8ULL*1024*1024*1024,"Fixture GPU"};
  widget.poll();widget.poll();CHECK(b->isHidden());
  widget.poll();CHECK(!b->isHidden()&&b->text().contains("VRAM occupancy"));
  CHECK(b->toolTip().contains("7.8 / 8.0 GiB")&&b->toolTip().contains("Fixture GPU"));
  CHECK(b->property("alertSeverity").toString()=="warning");
  sample.gpuMemory.reset();widget.poll();CHECK(b->isHidden());
  sample.recordingFreeBytes=4ULL*1024*1024*1024;
  widget.poll();CHECK(!b->isHidden()&&b->text().contains("4.0 GiB")&&b->toolTip().contains("Recording disk free: 4.0 GiB"));
  CHECK(b->property("alertSeverity").toString()=="warning");
  auto hasColor=[&](const QColor &color){
   const auto img=b->grab().toImage();
   int pixels=0;for(int y=0;y<img.height();++y)for(int x=0;x<img.width();++x)
    if(img.pixelColor(x,y)==color)++pixels;
   return pixels>10;
  };
  CHECK(hasColor(QColor("#efb64d")));
  CHECK(widget.setDiskWarningGiB(10));
  CHECK(widget.diskWarningGiB()==10);
  CHECK(!widget.micWarnings());
  CHECK(widget.setMicWarnings(true)&&widget.micWarnings());
  sample.recording=true;sample.mutedMicrophones={"Fixture microphone"};
  widget.poll();CHECK(b->toolTip().contains("Fixture microphone"));
  sample.recording=false;sample.mutedMicrophones.clear();
  widget.poll();CHECK(!b->toolTip().contains("Fixture microphone"));

  CHECK(!widget.setDiskWarningGiB(0));
  sample.recordingFreeBytes=8ULL*1024*1024*1024;widget.poll();
  CHECK(!b->isHidden()&&b->text().contains("8.0 GiB"));
  sample.recordingFreeBytes=512ULL*1024*1024;widget.poll();
  CHECK(b->property("alertSeverity").toString()=="critical");
  CHECK(hasColor(QColor("#b3263b")));
  sample.recordingFreeBytes.reset();widget.poll();CHECK(b->isHidden());
  widget.poll();sample.renderMissed=1;widget.poll();CHECK(!b->isHidden()&&b->text().contains("Rendering"));
  // New command-field placement keeps the field stationary, does not
  // steal its input, and falls back to the status bar when it disappears.
  QLineEdit field(main.menuBar());field.setGeometry(160,0,400,28);field.show();
  field.setTextMargins(2,1,3,1);
  widget.setCommandField(&field);
  CHECK(widget.placement()==HealthPlacement::CommandField);
  app.processEvents();
  CHECK(b->parentWidget()==&field&&b->isVisible());
  CHECK(b->focusPolicy()==Qt::TabFocus);
  CHECK(field.rect().contains(b->geometry())&&field.textMargins().right()>b->width());
  const auto fieldGeometry=field.geometry();
  field.resize(180,28);app.processEvents();
  CHECK(b->toolButtonStyle()==Qt::ToolButtonIconOnly&&field.rect().contains(b->geometry()));
  field.setGeometry(fieldGeometry);app.processEvents();
  CHECK(b->toolButtonStyle()==Qt::ToolButtonTextBesideIcon);
  b->click();app.processEvents();
  auto *details=b->findChild<QMenu*>();CHECK(details&&details->isVisible());details->close();
  field.hide();app.processEvents();CHECK(b->parentWidget()==main.statusBar()&&b->isVisible());
  CHECK(field.textMargins()==QMargins(2,1,3,1));
  field.show();app.processEvents();CHECK(b->parentWidget()==&field&&b->isVisible());
  for(int i=0;i<6;++i)widget.poll();
  CHECK(b->isHidden()&&field.textMargins()==QMargins(2,1,3,1));
  sample.renderMissed++;widget.poll();CHECK(!b->isHidden()&&field.geometry()==fieldGeometry);
  CHECK(widget.setPlacement(HealthPlacement::StatusBar));app.processEvents();
  CHECK(b->parentWidget()==main.statusBar()&&field.textMargins()==QMargins(2,1,3,1));
  CHECK(widget.placement()==HealthPlacement::StatusBar);
  CHECK(widget.setPlacement(HealthPlacement::MenuBar));app.processEvents();
  CHECK(b->parentWidget()==host&&b->isVisible()&&b->geometry().right()<gear->geometry().left());
  auto settle=[&]{for(int i=0;i<5;++i)app.processEvents();};
  auto gearX=[&]{return gear->mapTo(main.menuBar(),QPoint()).x();};
  settle();const int alertX=gearX();
  CHECK(alertX+gear->width()<=main.menuBar()->width());
  for(int i=0;i<6;++i)widget.poll();
  CHECK(gearX()==alertX);settle();
  CHECK(b->isHidden()&&gearX()==alertX);
  sample.renderMissed++;widget.poll();CHECK(gearX()==alertX);settle();CHECK(b->isVisible()&&gearX()==alertX);
  // Warning title changes must not move the cog either.
  sample.encodeSkipped++;widget.poll();CHECK(b->text().contains("+1")&&gearX()==alertX);
  settle();CHECK(gearX()==alertX);
  CHECK(widget.setPlacement(HealthPlacement::Both));app.processEvents();
  auto*top=host->findChild<QToolButton*>("aftermarket-health-stats-menu");
  CHECK(top&&top->isVisible()&&b->parentWidget()==main.statusBar()&&b->isVisible());
  settle();const int bothX=gearX();
  for(int i=0;i<6;i++)widget.poll();CHECK(gearX()==bothX);settle();
  CHECK(b->isHidden()&&top->isHidden()&&gearX()==bothX);
  sample.renderMissed++;widget.poll();CHECK(!top->isHidden()&&gearX()==bothX);
  CHECK(widget.setPlacement(HealthPlacement::MenuBar));app.processEvents();
  CHECK(b->parentWidget()==host&&!b->isHidden()&&top->isHidden());
  ActionStrip strip(tmp.filePath("strip.json"));
  CHECK(strip.setEnabled(main.menuBar(),true));app.processEvents();
  CHECK(b->parentWidget()==host&&b->isVisible()&&gear->isVisible());
  MenuBarCompact compact;
  CHECK(compact.setEnabled(main.menuBar(),true));app.processEvents();
  CHECK(b->isVisible()&&gear->isVisible());
  settle();const int wrappedX=gearX();
  for(int i=0;i<6;++i)widget.poll();CHECK(gearX()==wrappedX);settle();
  CHECK(b->isHidden()&&gearX()==wrappedX);
  sample.renderMissed++;widget.poll();CHECK(gearX()==wrappedX);settle();CHECK(b->isVisible()&&gearX()==wrappedX);
  CHECK(compact.setEnabled(main.menuBar(),false));
  CHECK(strip.setEnabled(main.menuBar(),false));app.processEvents();
  CHECK(b->parentWidget()==host&&b->isVisible()&&gear->isVisible());
  CHECK(widget.setEnabled(false)&&b->isHidden());
 }
 CHECK(!main.findChild<QToolButton*>("aftermarket-health-stats"));
 {HealthStats widget(&main,tmp.filePath("health.ini"),[&]{return sample;},false);CHECK(!widget.enabled()&&widget.placement()==HealthPlacement::MenuBar&&widget.diskWarningGiB()==10&&widget.micWarnings());}
 return 0;
}
