#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPushButton>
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
#include <QEventLoop>
#include <QSettings>
#include <QFileInfo>
#include <QListWidget>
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
 for(int i=0;i<6;++i){auto k=QByteArray("control")+QByteArray::number(i);auto label=QByteArray(QStringList{"Gain","Exposure time","Hue","Gamma","Contrast","Sharpness"}[i].toUtf8());auto *field=obs_properties_add_int_slider(g,k.constData(),label.constData(),0,100,1);
 if(i==0)obs_property_set_modified_callback(field,[](obs_properties_t*,obs_property_t*,obs_data_t*){return true;});
 }
 auto *hidden=obs_properties_add_int(g,"hidden","Hidden",0,100,1);obs_property_set_visible(hidden,false);
 obs_properties_add_group(p,"camera","Camera Controls",OBS_GROUP_NORMAL,g);
 return p;
}
static void wait(int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();}
static void findGroup(bool filters=false){
 dlg=nullptr;group=nullptr;toggle=nullptr;
 for(auto*w:QApplication::topLevelWidgets())
  if(w->inherits(filters?"OBSBasicFilters":"OBSBasicProperties")&&w->isVisible())dlg=qobject_cast<QDialog*>(w);
 if(dlg)for(auto*g:dlg->findChildren<QGroupBox*>())
  if(g->title()=="Camera Controls"&&g->isVisible()){group=g;break;}
 if(group)toggle=group->findChild<QToolButton*>("aftermarket-group-toggle");
}
static bool folded(){
 if(!group||!toggle||toggle->arrowType()!=Qt::RightArrow)return false;
 const auto spins=group->findChildren<QSpinBox*>();
 if(spins.size()!=6)return false;
 for(auto*s:spins)if(s->isVisible())return false;
 return true;
}
static bool expanded(){
 if(!group||!toggle||toggle->arrowType()!=Qt::DownArrow)return false;
 const auto spins=group->findChildren<QSpinBox*>();
 if(spins.size()!=6)return false;
 for(auto*s:spins)if(!s->isVisible())return false;
 return true;
}
static void persistence(){
 auto finish=[]{
  if(dlg)dlg->close();
  obs_source_release(source);
  static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();
 };
 if(!toggle){check("remembered_collapse",false);finish();return;}
 toggle->click();wait(150);
 const auto path=qEnvironmentVariable("PRESET_ROOT")+"/home/.config/obs-studio/plugin_config/aftermarket/property-sections.ini";
 QSettings settings(path,QSettings::IniFormat);settings.beginGroup("collapsed");
 check("remembered_collapse",folded()&&settings.childKeys().size()==1);
 const QPointer<QGroupBox> old=group;
 obs_source_update_properties(source);wait(650);findGroup();
 check("native_refresh_restores",group&&(!old||old!=group)&&folded());
 // The preceding value edit makes this a dirty native Properties dialog.
 // Accept the fixture's change through OBS instead of prompting on close.
 if(dlg){
  auto *buttons=dlg->findChild<QDialogButtonBox*>();
  auto *ok=buttons?buttons->button(QDialogButtonBox::Ok):nullptr;
  if(ok)ok->click();else dlg->close();
 }
 wait(150);
 obs_frontend_open_source_properties(source);wait(600);findGroup();
 check("reopen_restores",folded());
 if(dlg)dlg->close();wait(150);
 auto*other=obs_source_create("am_section_probe","Second camera fixture",nullptr,nullptr);
 if(other)obs_frontend_open_source_properties(other);
 wait(600);findGroup();
 check("source_isolation",other&&expanded());
 if(dlg)dlg->close();if(other)obs_source_release(other);wait(150);
 obs_frontend_open_source_properties(source);wait(600);findGroup();
 const bool wasFolded=folded();
 if(wasFolded&&toggle)toggle->click();wait(100);
 settings.sync();
 check("expand_clears_preference",wasFolded&&expanded()&&settings.childKeys().isEmpty());
 obs_source_update_properties(source);wait(650);findGroup();
 check("expanded_refresh",expanded());
 finish();
}
static void wide(){
 dlg->resize(860,720);
 QTimer::singleShot(500,qApp,[]{
  bool arranged=fields.size()==6&&fields[0]->y()==fields[1]->y()&&fields[0]->x()<fields[1]->x();
  check("wide_section_columns",arranged);
  auto *grid=group->findChild<QGridLayout*>("aftermarket-property-columns");
  auto sliders=group->findChildren<QSlider*>();
  const int cols=grid?grid->columnCount():0;
  bool aligned=grid&&sliders.size()==6&&cols>=2&&cols<=3;
  if(aligned){
    for(int c=0;c<cols;++c){
     aligned&=qAbs(grid->cellRect(0,0).width()-grid->cellRect(0,c).width())<=1;
     aligned&=grid->cellRect(0,c).width()==grid->cellRect(1,c).width();
     aligned&=sliders[c]->x()==sliders[c+cols]->x();
    }
    blog(LOG_INFO,"SECTIONDETAIL actual columns=%d",cols);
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
  bool lines=cols>=2&&dividers.size()==(6-1)/cols;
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
  const int beforeWidth=dlg->width();
  auto *beforeGrid=group->findChild<QGridLayout*>("aftermarket-property-columns");
  const int beforeCols=beforeGrid?beforeGrid->columnCount():0;
  auto positions=[](QGridLayout *grid){
   QList<QPair<int,int>> result;
   if(grid)for(int i=0;i<grid->count();++i)if(auto *layout=grid->itemAt(i)->layout()){
    int row,col,rs,cs;grid->getItemPosition(i,&row,&col,&rs,&cs);result.append({row,col});
   }
   return result;
  };
  const auto beforeSlots=positions(beforeGrid);
  QPointer<QGroupBox> previousGroup=group;
  if(!fields.isEmpty())fields.first()->setValue(42);
  wait(450);findGroup();
  fields.clear();if(group)for(auto *spin:group->findChildren<QSpinBox*>())if(!spin->isHidden())fields.append(spin);
  auto *afterGrid=group?group->findChild<QGridLayout*>("aftermarket-property-columns"):nullptr;
  check("settings_reload_stable_columns",dlg&&group&&previousGroup!=group&&dlg->width()==beforeWidth&&afterGrid&&afterGrid->columnCount()==beforeCols&&positions(afterGrid)==beforeSlots&&fields.size()==6&&fields.first()->value()==42);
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
    persistence();
   });
  });
 });
}
static void filterPersistence(){
 blog(LOG_INFO,"SECTIONDETAIL starting filter fixture");
 obs_source_info filter{};filter.id="am_section_filter";filter.type=OBS_SOURCE_TYPE_FILTER;filter.output_flags=OBS_SOURCE_VIDEO;
 filter.get_name=name;filter.create=[](obs_data_t*,obs_source_t*)->void*{return new int(0);};
 filter.destroy=[](void*p){delete static_cast<int*>(p);};filter.get_properties=properties;
 obs_register_source(&filter);
 auto *owner=obs_source_create("color_source_v3","Filter section owner",nullptr,nullptr);
 if(owner){auto*scene=obs_frontend_get_current_scene();if(scene){obs_scene_add(obs_scene_from_source(scene),owner);obs_source_release(scene);}}
 blog(LOG_INFO,"SECTIONDETAIL filter owner created=%d",owner!=nullptr);
 auto *first=obs_source_create_private("am_section_filter","Section filter A",nullptr);
 auto *second=obs_source_create_private("am_section_filter","Section filter B",nullptr);
 auto finish=[&]{
  if(dlg)dlg->close();
  if(first)obs_source_release(first);if(second)obs_source_release(second);
  if(owner)obs_source_release(owner);
  static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();
 };
 if(!owner||!first||!second){check("filter_fixture",false);finish();return;}
 obs_source_filter_add(owner,first);obs_source_filter_add(owner,second);
 obs_frontend_open_source_filters(owner);wait(650);findGroup(true);
 auto *list=dlg?dlg->findChild<QListWidget*>("effectFilters"):nullptr;
 check("filter_fixture",list&&list->count()==2);
 if(!list||list->count()!=2){finish();return;}
 auto select=[&](int i){list->setCurrentRow(i);wait(400);findGroup(true);};
 select(0);check("filter_initial",expanded());
 if(toggle)toggle->click();wait(150);
 const auto path=qEnvironmentVariable("PRESET_ROOT")+"/home/.config/obs-studio/plugin_config/aftermarket/property-sections.ini";
 QSettings settings(path,QSettings::IniFormat);settings.beginGroup("collapsed");
 check("filter_remembered",folded()&&settings.childKeys().size()==1);
 select(1);check("filter_isolation",expanded());
 select(0);check("filter_reselected",folded());
 if(toggle)toggle->click();wait(150);settings.sync();
 check("filter_expand_clears",expanded()&&settings.childKeys().isEmpty());
 select(1);select(0);check("filter_expanded_reselected",expanded());
 finish();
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
static void event(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING){if(qEnvironmentVariableIsSet("AM_SECTION_FILTERS"))QTimer::singleShot(900,qApp,filterPersistence);else QTimer::singleShot(900,qApp,start);}}
bool obs_module_load(){obs_source_info info={};info.id="am_section_probe";info.type=OBS_SOURCE_TYPE_INPUT;info.output_flags=OBS_SOURCE_VIDEO;info.get_name=name;info.create=create;info.destroy=destroy;info.get_properties=properties;info.get_width=width;info.get_height=height;obs_register_source(&info);
 obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){obs_frontend_remove_event_callback(event,nullptr);}
