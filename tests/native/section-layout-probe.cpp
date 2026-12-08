#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QSlider>
#include <QStyle>
#include <QLabel>
#include <QGroupBox>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QComboBox>
#include <QMenu>
#include <QTimer>
#include <QPointer>
#include <QImage>
OBS_DECLARE_MODULE()
static obs_source_t *source=nullptr;
static QPointer<QDialog> dlg;
static QPointer<QGroupBox> group;
static QPointer<QToolButton> toggle;
static QList<QSpinBox*> fields;
static void check(const char *key,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"SECTIONCHECK %s=%d",key,ok);}
static const char *name(void*){return "Section layout probe";}
static void *create(obs_data_t*,obs_source_t *s){return s;}
static void destroy(void*){}
static uint32_t width(void*){return 320;}
static uint32_t height(void*){return 180;}
static obs_properties_t *properties(void*){
 auto *p=obs_properties_create();auto *g=obs_properties_create();
 for(int i=0;i<6;++i){auto k=QByteArray("control")+QByteArray::number(i);auto label=QByteArray(QStringList{"Gain","Exposure time","Hue","Gamma","Contrast","Sharpness"}[i].toUtf8());obs_properties_add_int_slider(g,k.constData(),label.constData(),0,100,1);}
 auto *hidden=obs_properties_add_int(g,"hidden","Hidden",0,100,1);obs_property_set_visible(hidden,false);
 obs_properties_add_group(p,"camera","Camera Controls",OBS_GROUP_NORMAL,g);
 return p;
}
static void wide(){
 dlg->resize(860,720);
 QTimer::singleShot(500,qApp,[]{
  bool arranged=fields.size()==6&&fields[0]->y()==fields[1]->y()&&fields[0]->x()<fields[1]->x();
  check("wide_section_columns",arranged);
  auto *grid=group->findChild<QGridLayout*>("aftermarket-property-columns");
  auto sliders=group->findChildren<QSlider*>();
  bool aligned=grid&&sliders.size()==6;
  if(aligned){
    aligned=qAbs(grid->cellRect(0,0).width()-grid->cellRect(0,1).width())<=1&&
      grid->cellRect(0,0).width()==grid->cellRect(1,0).width()&&
      sliders[0]->x()==sliders[2]->x()&&sliders[0]->x()==sliders[4]->x()&&
      sliders[1]->x()==sliders[3]->x()&&sliders[1]->x()==sliders[5]->x();
    blog(LOG_INFO,"SECTIONDETAIL label widths=%d,%d editor widths=%d,%d",grid->cellRect(0,0).width(),grid->cellRect(0,1).width(),grid->cellRect(1,0).width(),grid->cellRect(1,1).width());
  }
  check("equal_label_editor_columns",aligned);
  bool stacked=grid&&sliders.size()==6;
  if(stacked){
   auto*caption=grid->itemAtPosition(0,0)?grid->itemAtPosition(0,0)->widget():nullptr;
   stacked=caption&&caption->geometry().bottom()<sliders[0]->geometry().top()&&caption->x()<=sliders[0]->x();
  }
  check("stacked_native_labels",stacked);
  auto*caption=grid&&grid->itemAtPosition(0,0)?grid->itemAtPosition(0,0)->widget():nullptr;
  const int gap=caption&&fields.size()==6?fields[0]->geometry().top()-caption->geometry().bottom()-1:999;
  auto*fieldItem=grid?grid->itemAtPosition(1,0):nullptr;
  if(fieldItem&&caption){
   auto r=fieldItem->geometry(),cr=caption->geometry(),sr=fields[0]->geometry();
   auto margins=fieldItem->layout()?fieldItem->layout()->contentsMargins():QMargins{};
   blog(LOG_INFO,"SECTIONDETAIL caption gap=%d label=%d,%d field=%d,%d spin=%d,%d margins=%d,%d row0=%d row1=%d",gap,cr.y(),cr.height(),r.y(),r.height(),sr.y(),sr.height(),margins.top(),margins.bottom(),grid->cellRect(0,0).height(),grid->cellRect(1,0).height());
  }
  if(!sliders.isEmpty()){auto*s=sliders[0];blog(LOG_INFO,"SECTIONDETAIL slider geom=%d hint=%d minhint=%d min=%d max=%d spin hint=%d thickness=%d",s->height(),s->sizeHint().height(),s->minimumSizeHint().height(),s->minimumHeight(),s->maximumHeight(),fields[0]->sizeHint().height(),s->style()->pixelMetric(QStyle::PM_SliderThickness,nullptr,s));}
  check("tight_caption_gap",gap>=0&&gap<=3&&grid->cellRect(2,0).height()>=4);

  const auto dividers=group->findChildren<QWidget*>("aftermarket-property-row-divider");
  bool lines=dividers.size()==2;
  for(auto *line:dividers)lines&=line->height()==1&&line->isVisible()&&line->width()>group->width()/2;
  check("native_row_dividers",lines);
  auto *more=dlg->findChild<QToolButton*>("aftermarket-preset-more");
  auto *combo=dlg->findChild<QComboBox*>("aftermarket-preset-select");
  bool dots=false;
  if(more){
    auto img=more->grab().toImage();auto fg=more->palette().color(QPalette::ButtonText);
    int runs=0;bool before=false;
    for(int y=0;y<img.height();++y){bool hit=false;for(int x=qMax(0,img.width()/2-2);x<qMin(img.width(),img.width()/2+3);++x){auto p=img.pixelColor(x,y);hit|=qAbs(p.red()-fg.red())+qAbs(p.green()-fg.green())+qAbs(p.blue()-fg.blue())<100;}
     if(hit&&!before)++runs;before=hit;
    }
    dots=runs==3&&more->text().isEmpty()&&more->menu();
  }
  check("preset_single_ellipsis",dots&&combo&&combo->isVisible());
  if(more&&more->menu()){
    QTimer::singleShot(80,qApp,[more]{if(more->menu())more->menu()->close();});
    bool opened=false;QObject::connect(more->menu(),&QMenu::aboutToShow,more,[&opened]{opened=true;},Qt::SingleShotConnection);
    more->click();check("preset_menu_opens",opened);
  }else check("preset_menu_opens",false);
  dlg->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/wide.png");
  if(toggle)toggle->click();
  QTimer::singleShot(200,qApp,[]{
   bool hidden=fields.size()==6;for(auto *w:fields)hidden&=!w->isVisible();
   check("collapse_reflowed_group",hidden);
   check("circular_toggle_collapsed",toggle&&toggle->size()==QSize(20,20)&&toggle->arrowType()==Qt::RightArrow);
   dlg->resize(480,720);
   if(toggle)toggle->click();
   QTimer::singleShot(500,qApp,[]{
    bool narrow=fields.size()==6&&fields[0]->y()<fields[1]->y();for(auto *w:fields)narrow&=w->isVisible();
    check("narrow_expand_restores",narrow);
    check("narrow_dividers_removed",group->findChildren<QWidget*>("aftermarket-property-row-divider").isEmpty());
    dlg->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/narrow.png");
    dlg->close();obs_source_release(source);static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();
   });
  });
 });
}
static void start(){
 source=obs_source_create("am_section_probe","Camera fixture",nullptr,nullptr);
 if(!source){check("source",false);static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();return;}
 auto *scene=obs_frontend_get_current_scene();if(scene){obs_scene_add(obs_scene_from_source(scene),source);obs_source_release(scene);}
 obs_frontend_open_source_properties(source);
 QTimer::singleShot(750,qApp,[]{
  for(auto *w:QApplication::topLevelWidgets())if(w->inherits("OBSBasicProperties")&&w->isVisible())dlg=qobject_cast<QDialog*>(w);
  if(dlg)for(auto *g:dlg->findChildren<QGroupBox*>())if(g->title()=="Camera Controls")group=g;
  if(group){toggle=group->findChild<QToolButton*>("aftermarket-group-toggle");for(auto *spin:group->findChildren<QSpinBox*>())if(!spin->isHidden())fields.append(spin);}
  check("native_group",group&&toggle&&fields.size()==6);
  check("circular_toggle_geometry",toggle&&toggle->size()==QSize(20,20)&&toggle->arrowType()==Qt::DownArrow);
  if(!group||!toggle||fields.size()!=6){if(dlg)dlg->close();obs_source_release(source);static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();return;}
  dlg->resize(650,720);
  QTimer::singleShot(500,qApp,[]{
   auto *grid=group->findChild<QGridLayout*>("aftermarket-property-columns");
   const int groupWidth=group->contentsRect().width();
   const bool early=grid&&fields[0]->y()==fields[1]->y()&&fields[0]->x()<fields[1]->x()&&fields[2]->y()>fields[0]->y();
   blog(LOG_INFO,"SECTIONDETAIL early dialog=%d group=%d",dlg->width(),groupWidth);
   check("earlier_section_columns",early&&groupWidth<680);
   dlg->grab().save(qEnvironmentVariable("PRESET_ROOT")+"/earlier.png");
   wide();
  });
 });
}
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(900,qApp,start);}
bool obs_module_load(){obs_source_info info={};info.id="am_section_probe";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_VIDEO;info.get_name=name;info.create=create;info.destroy=destroy;info.get_properties=properties;info.get_width=width;info.get_height=height;obs_register_source(&info);obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
