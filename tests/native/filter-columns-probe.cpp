#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QComboBox>
#include <QSpinBox>
#include <QListWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QPointer>
OBS_DECLARE_MODULE()
static obs_source_t *source=nullptr,*filter=nullptr;
static QPointer<QDialog> dlg;
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"FILTERCHECK %s=%d",key,ok);}
static const char *name(void*){return "Speech property layout fixture";}
static void *create(obs_data_t*,obs_source_t*s){return s;}
static void destroy(void*){}
static obs_properties_t *properties(void*){
 auto*p=obs_properties_create();
 auto combo=[&](const char*k,const char*label,const char*choice){auto*x=obs_properties_add_list(p,k,label,OBS_COMBO_TYPE_LIST,OBS_COMBO_FORMAT_STRING);obs_property_list_add_string(x,choice,"choice");};
 combo("engine","Speech recognition engine","Nemotron 3.5 ASR (streaming GPU / CPU)");
 obs_properties_add_path(p,"model","Model",OBS_PATH_FILE,"*.gguf",nullptr);
 combo("device","Compute device","Auto (GPU when available, CPU fallback)");
 combo("caption","Caption text source","Text (FreeType 2)");
 obs_properties_add_int_slider(p,"gate","Energy gate (dBFS)",-80,0,1);
 obs_properties_add_int(p,"silence","End-of-phrase silence (ms)",0,20000,1);
 obs_properties_add_int(p,"phrase","Maximum phrase (ms)",0,20000,1);
 obs_properties_add_int(p,"hold","Caption hold (ms)",0,20000,1);
 obs_properties_add_int(p,"history","Caption history (lines)",0,100,1);
 obs_properties_add_bool(p,"muted","Transcribe muted audio");
 obs_properties_add_path(p,"runtime","Native Nemotron runtime (optional override)",OBS_PATH_FILE,"*",nullptr);
 obs_properties_add_text(p,"locale","Language locale (en-US, es-ES, auto, ...)",OBS_TEXT_DEFAULT);
 obs_properties_add_int(p,"threads","Nemotron CPU threads",1,64,1);
 combo("context","Encoder right context","3 frames (240 ms)");
 return p;
}
static void finish(){
 if(dlg)dlg->close();
 if(source&&filter)obs_source_filter_remove(source,filter);
 if(filter)obs_source_release(filter);if(source)obs_source_release(source);
 static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();
}
static void verify(){
 auto*container=dlg?dlg->findChild<QWidget*>("PropertiesContainer"):nullptr;
 auto*view=container?qobject_cast<QScrollArea*>(container->parentWidget()->parentWidget()):nullptr;
 QComboBox *device=nullptr,*caption=nullptr;QList<QSpinBox*> spins;
 if(container){
  for(auto*c:container->findChildren<QComboBox*>()){
   if(c->currentText().startsWith("Auto (GPU"))device=c;
   if(c->currentText()=="Text (FreeType 2)")caption=c;
  }
  spins=container->findChildren<QSpinBox*>();
 }
 blog(LOG_INFO,"FILTERDETAIL pane=%d spins=%lld device=%d caption=%d",container?container->width():0,(long long)spins.size(),device?device->y():-1,caption?caption->y():-1);
 check("actual_filter",container&&device&&caption&&spins.size()>=5);
 check("wide_combo_columns",device&&caption&&device->y()==caption->y()&&device->x()<caption->x());
 bool paired=false;for(int i=1;i<spins.size();++i)if(spins[i-1]->y()==spins[i]->y()&&spins[i-1]->x()<spins[i]->x())paired=true;
 check("wide_numeric_columns",paired);
 check("no_horizontal_scroll",view&&view->horizontalScrollBar()->maximum()==0);
 if(dlg)dlg->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/filter-wide.png");
 finish();
}
static void start(){
 source=obs_source_create("color_source","Filter layout source",nullptr,nullptr);
 filter=obs_source_create("am_filter_columns","Speech fixture",nullptr,nullptr);
 if(!source||!filter){check("fixture",false);finish();return;}
 auto*s=obs_frontend_get_current_scene();if(s){obs_scene_add(obs_scene_from_source(s),source);obs_source_release(s);}
 obs_source_filter_add(source,filter);obs_frontend_open_source_filters(source);
 QTimer::singleShot(700,qApp,[]{
  for(auto*w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicFilters")&&w->isVisible())dlg=qobject_cast<QDialog*>(w);
  if(!dlg){check("dialog",false);finish();return;}
  auto*list=dlg->findChild<QListWidget*>("effectFilters");if(list&&list->count())list->setCurrentRow(0);
  dlg->resize(1370,726);
  QTimer::singleShot(700,qApp,verify);
 });
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(900,qApp,start);}
bool obs_module_load(){obs_source_info info={};info.id="am_filter_columns";info.type=OBS_SOURCE_TYPE_FILTER;info.output_flags=OBS_SOURCE_VIDEO;info.get_name=name;info.create=create;info.destroy=destroy;info.get_properties=properties;obs_register_source(&info);obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
