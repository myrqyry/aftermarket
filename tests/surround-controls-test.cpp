#include "native-surround-controls.h"
#include <obs-module.h>
#include <util/platform.h>
#include <QElapsedTimer>
#include <QThread>
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDialog>
#include <QMenu>
#include <QMouseEvent>
#include <QLabel>
#include <array>
#include <cstdio>
#include <cmath>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"SURROUND_UI_FAIL line=%d %s\n",__LINE__,#x);ok=false;}}while(false)
namespace {
const char* name(void*){return "Surround UI fixture";}
void* create(obs_data_t*,obs_source_t*){return new int(0);}
void destroy(void* p){delete static_cast<int*>(p);}
void defaults(obs_data_t* s){obs_data_set_default_int(s,"mode",0);obs_data_set_default_double(s,"output_db",-3);}
void* fake(obs_data_t* s,obs_source_t* source){
 auto* p=create(s,source);
 proc_handler_add(obs_source_get_proc_handler(source),"void hyperdsp_surround_status_v1(out bool available, out int channels, out float peak_fl)",[](void*,calldata_t* d){calldata_set_bool(d,"available",true);calldata_set_int(d,"channels",8);calldata_set_float(d,"peak_fl",.4);},p);
 return p;
}
double get(obs_source_t* f,const char* key){auto*s=obs_source_get_settings(f);double v=obs_data_get_double(s,key);obs_data_release(s);return v;}
int mode(obs_source_t* f){auto*s=obs_source_get_settings(f);int v=int(obs_data_get_int(s,"mode"));obs_data_release(s);return v;}
}
int main(int argc,char** argv){
 QApplication app(argc,argv);bool ok=true;
 if(!obs_startup("en-US",nullptr,nullptr))return 2;
 obs_audio_info ai{};ai.samples_per_sec=48000;ai.speakers=SPEAKERS_7POINT1;if(!obs_reset_audio(&ai))return 3;
 if(argc==3){obs_module_t*m=nullptr;if(obs_open_module(&m,argv[1],argv[2])!=MODULE_SUCCESS||!obs_init_module(m))return 4;}
 else{obs_source_info f{};f.id="hyperdsp_surround_filter";f.type=OBS_SOURCE_TYPE_FILTER;f.output_flags=OBS_SOURCE_AUDIO;f.get_name=name;f.create=fake;f.destroy=destroy;f.get_defaults=defaults;obs_register_source(&f);}
 obs_source_info input{};input.id="spatial_ui_fixture";input.type=OBS_SOURCE_TYPE_INPUT;input.output_flags=OBS_SOURCE_AUDIO;input.get_name=name;input.create=create;input.destroy=destroy;obs_register_source(&input);
 auto* source=obs_source_create(input.id,"Fixture",nullptr,nullptr);auto uuid=QString::fromUtf8(obs_source_get_uuid(source));
 auto* other=obs_source_create(input.id,"Other",nullptr,nullptr);
 {
 augment::NativeSurroundControls manager;QMenu empty;manager.populate(&empty,uuid,nullptr,{});
 CHECK(empty.actions().isEmpty());
 auto*f=obs_source_create_private("hyperdsp_surround_filter","Spatial A",nullptr);
 auto*g=obs_source_create_private("hyperdsp_surround_filter","Spatial B",nullptr);
 obs_source_filter_add(source,f);obs_source_filter_add(other,g);
 QMenu menu;int saves=0;manager.populate(&menu,uuid,nullptr,[&]{++saves;});
 auto* sub=menu.findChild<QMenu*>("aftermarket-surround-menu");
 CHECK(sub&&sub->actions().size()==1);if(sub&&!sub->actions().isEmpty())sub->actions().first()->trigger();
 QApplication::processEvents();auto* dialog=manager.dialog();CHECK(dialog&&dialog->isVisible());
 if(dialog){
  auto* m=dialog->findChild<QComboBox*>("aftermarket-surround-mode");
  auto* x=dialog->findChild<QDoubleSpinBox*>("aftermarket-surround-x");
  auto* y=dialog->findChild<QDoubleSpinBox*>("aftermarket-surround-y");
  auto* gain=dialog->findChild<QDoubleSpinBox*>("aftermarket-surround-gain_c");
  auto* pad=dialog->findChild<QWidget*>("aftermarket-surround-pad");
  CHECK(m&&x&&y&&gain&&pad);
  if(m&&x&&y&&gain&&pad){
   CHECK(mode(f)==0&&!x->isEnabled());
   m->setCurrentIndex(m->findData(2));QApplication::processEvents();CHECK(mode(f)==2&&x->isEnabled()&&mode(g)==0);
   x->setValue(-.7);QMetaObject::invokeMethod(x,"editingFinished");CHECK(std::abs(get(f,"pan_x")+.7)<1e-6&&get(g,"pan_x")==0);
   gain->setValue(-4);QMetaObject::invokeMethod(gain,"editingFinished");CHECK(std::abs(get(f,"gain_c")+4)<1e-6);
   auto send=[&](QEvent::Type t,QPointF p,Qt::MouseButton b,Qt::MouseButtons bs){QMouseEvent e(t,p,p,b,bs,Qt::NoModifier);QApplication::sendEvent(pad,&e);};
   const QPointF p(pad->width()*.7,pad->height()*.3);
   double before=get(f,"pan_x");send(QEvent::MouseButtonPress,p,Qt::LeftButton,Qt::LeftButton);CHECK(get(f,"pan_x")==before);
   send(QEvent::MouseButtonRelease,p,Qt::LeftButton,Qt::NoButton);CHECK(get(f,"pan_x")>.2&&get(f,"pan_y")>.2);
   if(argc==3){
    std::array<float,480> left{},right{};left.fill(.4f);right.fill(-.2f);
    const uint64_t start=os_gettime_ns();
    for(unsigned i=0;i<30;++i){obs_source_audio audio{};audio.data[0]=(uint8_t*)left.data();audio.data[1]=(uint8_t*)right.data();audio.frames=480;audio.speakers=SPEAKERS_STEREO;audio.format=AUDIO_FORMAT_FLOAT_PLANAR;audio.samples_per_sec=48000;audio.timestamp=start+uint64_t(i)*10000000;obs_source_output_audio(source,&audio);}
    auto* meter=dialog->findChild<QLabel*>("aftermarket-surround-meter-FR");
    auto* status=dialog->findChild<QLabel*>("aftermarket-surround-status");
    QElapsedTimer elapsed;elapsed.start();while(elapsed.elapsed()<180){QApplication::processEvents();QThread::msleep(5);}
    CHECK(meter&&meter->text()!="—"&&meter->text().toDouble()>-80&&status&&status->text().contains("recent sample peaks"));
    if(meter)std::printf("SURROUND_UI_REAL_METER %s dBFS\n",meter->text().toUtf8().constData());
   }
   obs_source_set_name(f,"Renamed");y->setValue(-1);QMetaObject::invokeMethod(y,"editingFinished");CHECK(get(f,"pan_y")==-1);
   // External mode change must prevent a stale pan edit.
   auto*s=obs_data_create();obs_data_set_int(s,"mode",3);obs_source_update(f,s);obs_data_release(s);
   x->setValue(.2);QMetaObject::invokeMethod(x,"editingFinished");CHECK(get(f,"pan_x")>.2);
   obs_source_filter_remove(source,f);x->setValue(-.9);QMetaObject::invokeMethod(x,"editingFinished");CHECK(get(f,"pan_x")>.2&&get(g,"pan_x")==0);
  }
 }
 CHECK(saves>=4);
 obs_source_release(f);obs_source_filter_remove(other,g);obs_source_release(g);
 }
 obs_source_release(other);obs_source_release(source);obs_shutdown();std::printf("SURROUND_UI_PASS=%d real_provider=%d\n",ok,argc==3);return ok?0:1;
}
