#include "native-filter-graph.h"
#include "filter-graph-view.h"
#include "compact-action-button.h"
#include "graph-toolbar-controls.h"
#include "inspector-edits.h"
#include <obs.hpp>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QListWidget>
#include <QPointer>
#include <QTimer>
#include <QEvent>
#include <QAction>
#include <QInputDialog>
#include <QMessageBox>
#include <QMap>
#include <algorithm>
#include <QSignalBlocker>
#include <QTabBar>
#include <QScreen>
Q_DECLARE_METATYPE(OBSSource);
namespace augment {
namespace {
QString utf(const char*s){return s?QString::fromUtf8(s):QString{};}
QString collection(){auto*s=obs_frontend_get_current_scene_collection();auto name=utf(s);bfree(s);return name;}
OBSSource ownerFor(QDialog*d){
 const auto format=utf(obs_frontend_get_locale_string("Basic.Filters.Title"));
 if(!d||!format.contains("%1"))return {};
 struct Lookup{QString title,format;OBSSource owner;bool ambiguous=false;} l{d->windowTitle(),format,{}};
 auto match=[](void*p,obs_source_t*s){
  auto&l=*static_cast<Lookup*>(p);
  if(!obs_source_removed(s)&&l.format.arg(utf(obs_source_get_name(s)))==l.title){
   if(l.owner&&l.owner!=s)l.ambiguous=true;else l.owner=s;
  }
  return true;
 };
 obs_enum_sources(match,&l);obs_enum_scenes(match,&l);
 if(l.ambiguous||!l.owner)return {};
 // Verify all native rows against the inferred dialog owner (including
 // private attached filters); fail closed on an unexpected host layout.
 for(auto name:{"asyncFilters","effectFilters"}){
  auto*list=d->findChild<QListWidget*>(name);if(!list)return {};
  for(int i=0;i<list->count();++i){
   auto value=list->item(i)->data(Qt::UserRole);
   if(value.metaType()!=QMetaType::fromType<OBSSource>())return {};
   auto f=value.value<OBSSource>();if(!f||obs_filter_get_parent(f)!=l.owner)return {};
  }
 }
 return l.owner;
}
// Keep the two native dialog transactions intact. No reparenting a
// native dialog, duplicating OBSPropertiesView, or bypassing a dirty close.
OBSSource editorOwner(QDialog *d){
 if(!d)return {};
 if(d->inherits("OBSBasicFilters"))return ownerFor(d);
 if(!d->inherits("OBSBasicProperties"))return {};
 const auto format=utf(obs_frontend_get_locale_string("Basic.PropertiesWindow"));
 if(!format.contains("%1"))return {};
 struct Lookup{QString title,format;OBSSource owner;bool ambiguous=false;} l{d->windowTitle(),format,{},false};
 auto match=[](void *p,obs_source_t *s){
  auto&l=*static_cast<Lookup*>(p);
  if(!obs_source_removed(s)&&l.format.arg(utf(obs_source_get_name(s)))==l.title){
   if(l.owner&&l.owner!=s)l.ambiguous=true;else l.owner=s;
  }
  return true;
 };
 obs_enum_sources(match,&l);obs_enum_scenes(match,&l);
 return l.ambiguous?OBSSource{}:l.owner;
}
bool supportsEditorTabs(obs_source_t *s){
 return s&&!obs_source_removed(s)&&(obs_source_get_type(s)==OBS_SOURCE_TYPE_INPUT||obs_source_get_type(s)==OBS_SOURCE_TYPE_SCENE);
}
class Panel final:public QWidget {
public:
 Panel(QDialog*d,QBoxLayout*layout,QString path,obs_source_t*source):QWidget(d),dialog(d),id(utf(obs_source_get_uuid(source))),sceneCollection(collection()){
  setObjectName("aftermarket-native-filter-graph-panel");
  auto*root=new QVBoxLayout(this);root->setContentsMargins(0,0,0,0);root->setSpacing(4);
  auto*header=new QHBoxLayout;header->setContentsMargins(0,0,0,0);
  toggle=new GraphControllerButton("",this);toggle->setObjectName("aftermarket-native-filter-graph-toggle");
  toggle->setCheckable(true);graphModeButton(toggle,false);root->addLayout(header);
  body=new QWidget(this);auto*bodyLayout=new QVBoxLayout(body);bodyLayout->setContentsMargins(0,0,0,0);bodyLayout->setSpacing(4);
  auto*scroll=new GraphToolbarScroll(this);nav=scroll;nav->setObjectName("aftermarket-native-filter-graph-navigation");
  auto *row=new QWidget;auto*tools=new QHBoxLayout(row);tools->setContentsMargins(0,0,0,0);tools->setSpacing(4);
  scroll->setRow(row);header->addWidget(nav,1);header->addWidget(toggle);
  auto button=[&](QString label,QString key,auto callback){
   auto*b=new GraphControllerButton(label,row);b->setObjectName("aftermarket-native-filter-graph-"+key);graphController(b,label);
   connect(b,&QPushButton::clicked,this,callback);tools->addWidget(b);return b;
  };
  auto*out=button("","zoom-out",[this]{graph->zoomBy(1/1.2);});graphController(out,"Zoom out (centered)","minus");
  auto*zoom=button("100%","zoom-level",[this]{graph->actualSize();});graphController(zoom,"Current zoom · click to reset to 100%");
  auto*in=button("","zoom-in",[this]{graph->zoomBy(1.2);});graphController(in,"Zoom in (centered)","plus");
  auto*zoomSeparator=graphToolbarSeparator(row,"aftermarket-native-filter-graph-separator");
  tools->addWidget(zoomSeparator);zoomSeparator->hide();
  auto*all=button("","all",[this]{graph->fitAll();});graphController(all,"Fit entire graph in view",{},"fit-all");
  auto*add=new GraphControllerButton("",row);graphController(add,"Add compatible filter","plus");tools->addWidget(add);
  auto*view=graphViewMenuButton(row,"aftermarket-native-filter-graph-view");tools->addWidget(view);view->hide();viewButton=view;
  auto *viewMenu=view->menu();
  auto*fitAction=graphViewAction(viewMenu,"Fit node width","aftermarket-native-filter-graph-fit");
  connect(fitAction,&QAction::triggered,this,[this]{graph->fitWidth();});
  auto*focusAction=graphViewAction(viewMenu,"Focus selected filter","aftermarket-native-filter-graph-focus");
  connect(focusAction,&QAction::triggered,this,[this]{graph->focusSelected();});
  viewMenu->addSeparator();
  auto*directionAction=graphViewAction(viewMenu,"Horizontal flow","aftermarket-native-filter-graph-direction");
  directionAction->setCheckable(true);directionAction->setChecked(true);
  auto*freeAction=graphViewAction(viewMenu,"Free placement","aftermarket-native-filter-graph-free");
  freeAction->setCheckable(true);freeAction->setChecked(true);
  auto*tidyAction=graphViewAction(viewMenu,"Separate overlapping nodes","aftermarket-native-filter-graph-tidy");
  tidyAction->setEnabled(true);
  auto*resetAction=graphViewAction(viewMenu,"Reset layout","aftermarket-native-filter-graph-reset");
  auto*overviewAction=graphViewAction(viewMenu,"Compact overview","aftermarket-native-filter-graph-overview");
  overviewAction->setCheckable(true);
  auto*mapAction=graphViewAction(viewMenu,"Show minimap","aftermarket-native-filter-graph-map");
  mapAction->setCheckable(true);
  auto*reloadAction=graphViewAction(viewMenu,"Reload settings","aftermarket-native-filter-graph-reload");
  viewMenu->addSeparator();
  auto*removeAction=graphViewAction(viewMenu,"Remove selected filter…","aftermarket-native-filter-graph-remove");
  for(auto *b:row->findChildren<QPushButton*>(QString(),Qt::FindDirectChildrenOnly))b->hide();
  add->setObjectName("aftermarket-native-filter-graph-add");
  graph=new FilterGraphView(body,path);
  auto *preview=d->findChild<QWidget*>("preview");
  graph->setNativeOutputPreview(preview&&preview->inherits("OBSQTDisplay")?preview:nullptr);
  bodyLayout->addWidget(graph,1);
  graph->zoomChanged=[zoom=QPointer<QPushButton>(zoom)](double scale){if(zoom)graphZoomReadout(zoom,scale);};
  connect(directionAction,&QAction::toggled,this,[this](bool on){graph->setHorizontal(on);});
  connect(freeAction,&QAction::toggled,this,[this](bool on){graph->setFreeLayout(on);});
  connect(freeAction,&QAction::toggled,tidyAction,&QAction::setEnabled);
  connect(tidyAction,&QAction::triggered,this,[this]{graph->tidyLayout();});
  connect(resetAction,&QAction::triggered,this,[this]{graph->resetLayout();});
  connect(overviewAction,&QAction::toggled,this,[this](bool on){graph->setOverview(on);});
  connect(mapAction,&QAction::triggered,this,[this]{graph->toggleMinimap();});
  connect(reloadAction,&QAction::triggered,this,[this]{graph->reload();});
  connect(removeAction,&QAction::triggered,this,[this]{if(graph->removeFilter)graph->removeFilter(id,selected);});
  graph->setHorizontal(true);graph->setFreeLayout(true);
  graphZoomReadout(zoom,graph->transform().m11());
  graph->minimapChanged=[mapAction](bool enabled){QSignalBlocker blocker(mapAction);mapAction->setChecked(enabled);};
  feedback=new QLabel(body);feedback->setObjectName("aftermarket-native-filter-graph-feedback");feedback->setTextFormat(Qt::PlainText);feedback->setWordWrap(true);bodyLayout->addWidget(feedback);
  root->addWidget(body,1);body->hide();
  layout->insertWidget(0,this);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Maximum);
  graph->select=[this](const QString&owner,const QString&f){if(valid(owner))selected=f;};
  graph->openNative=[this](const QString&owner){if(valid(owner))toggle->setChecked(false);};
  graph->bypass=[this](const QString&owner,const QString&f,bool on){if(valid(owner)){report(setInspectorFilterEnabled(owner,f,on),"Filter updated");queueRefresh();}};
  graph->actionButton=[this](const QString&owner,const QString&f,const QString&key,const QByteArray&rev){
   if(!valid(owner))return;
   QPointer<Panel> guard(this);
   const bool invoked=invokeFilterGraphButton(owner,f,key,rev);
   if(guard&&guard->valid(owner)){
    guard->feedback->setText(invoked?"Native action invoked":"Action unavailable or settings changed");
    guard->queueRefresh();
   }
  };
  graph->edit=[this](const QString&owner,const QString&f,const QString&key,const QVariant&value,const QByteArray&rev){if(valid(owner)){report(applyFilterGraphProperty(owner,f,key,value,rev),"Setting updated");queueRefresh();}};
  graph->reorder=[this](const QString&owner,const QString&f,const QStringList&order,int index){if(valid(owner)){report(dragInspectorFilter(owner,f,order,index),"Filter reordered");queueRefresh();}};
  graph->bindAux=[this](const QString&owner,const QString&f,int slot,const QString&source,const QByteArray&rev){if(valid(owner)){report(bindFilterGraphAux(owner,f,slot,source,rev),"External connection updated");queueRefresh();}};
  graph->layoutFeedback=[this](const QString&message){feedback->setText(message);};
  graph->addFilter=[this](const QString&owner,const QString&type){
   if(valid(owner)){report(addInspectorFilter(owner,type),"Filter added");queueRefresh();}
  };
  graph->removeFilter=[this](const QString&owner,const QString&target){
   if(!valid(owner)||target.isEmpty())return;
   auto*prompt=new QMessageBox(QMessageBox::Question,"Remove filter","Remove the selected filter from this source?",QMessageBox::Yes|QMessageBox::No,this);
   prompt->setAttribute(Qt::WA_DeleteOnClose);prompt->setDefaultButton(QMessageBox::No);
   connect(prompt,&QMessageBox::finished,this,[this,owner,target](int result){if(result==QMessageBox::Yes&&valid(owner)){report(removeInspectorFilter(owner,target),"Filter removed");queueRefresh();}});prompt->open();
  };
  connect(add,&QPushButton::clicked,this,[this]{graph->openFilterPicker();});
  connect(toggle,&QPushButton::toggled,this,[this](bool on){switchMode(on);});
  timer.setInterval(400);connect(&timer,&QTimer::timeout,this,[this]{refresh();});timer.start();
 }
 QPointer<QDialog> dialog;
 void restore(){if(toggle->isChecked())toggle->setChecked(false);}
private:
 void rowControlsVisible(bool visible){
  auto *scroll=qobject_cast<QScrollArea*>(nav);
  auto *row=scroll?scroll->widget():nullptr;if(!row)return;
  for(auto *b:row->findChildren<QPushButton*>(QString(),Qt::FindDirectChildrenOnly))b->setVisible(visible);
  for(auto *w:row->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))
   if(w->property("amGraphToolbarSeparator").toBool())w->setVisible(visible);
 }
 QString id,sceneCollection,selected;
 QPushButton*toggle=nullptr;QToolButton*viewButton=nullptr;QWidget*body=nullptr,*nav=nullptr;FilterGraphView*graph=nullptr;QLabel*feedback=nullptr;
 QTimer timer;QList<QPair<QPointer<QWidget>,bool>> nativeVisibility;
 QList<QPointer<QAction>> removedActions;
 QPointer<QBoxLayout> columns;int leftStretch=0,rightStretch=0;
 bool active=false;
 quint64 historySeen=inspectorHistoryNotice().serial;
 bool valid(const QString&owner)const{
  if(!dialog||!active||!dialog->isVisible()||owner!=id||collection()!=sceneCollection)return false;
  OBSSourceAutoRelease s=obs_get_source_by_uuid(id.toUtf8().constData());
  return s&&!obs_source_removed(s)&&utf(obs_frontend_get_locale_string("Basic.Filters.Title")).arg(utf(obs_source_get_name(s)))==dialog->windowTitle();
 }
 QList<QListWidget*> lists()const{
  return {dialog->findChild<QListWidget*>("asyncFilters"),dialog->findChild<QListWidget*>("effectFilters")};
 }
 OBSSource rowSource(QListWidgetItem*item)const{
  if(!item)return {};const auto v=item->data(Qt::UserRole);
  return v.metaType()==QMetaType::fromType<OBSSource>()?v.value<OBSSource>():OBSSource{};
 }
 void reloadNative(){
  if(!dialog)return;
  // Reload destroys the old property widgets synchronously. Never
  // continue iterating a raw child snapshot after invoking it.
  QPointer<QWidget> view;
  for(auto*w:dialog->findChildren<QWidget*>())if(w->inherits("OBSPropertiesView")&&w->isVisible()){
   if(view)return;view=w;
  }
  if(view)QMetaObject::invokeMethod(view,"ReloadProperties",Qt::DirectConnection);
 }
 void switchMode(bool on){
  if(!dialog)return;
  if(on){
   auto source=ownerFor(dialog);
   if(!source||utf(obs_source_get_uuid(source))!=id||collection()!=sceneCollection){QSignalBlocker b(toggle);toggle->setChecked(false);return;}
   // Reload flushes OBS's pending property-widget history before graph edits.
   reloadNative();
   selected.clear();
   for(auto*l:lists())if(l&&l->isVisible()&&l->currentItem()){
    auto f=rowSource(l->currentItem());if(f&&(selected.isEmpty()||l->hasFocus()))selected=utf(obs_source_get_uuid(f));
   }
   nativeVisibility.clear();
   columns=dialog->findChild<QBoxLayout*>("horizontalLayout");
   if(columns&&columns->count()==2){leftStretch=columns->stretch(0);rightStretch=columns->stretch(1);columns->setStretch(0,0);columns->setStretch(1,1);}else columns.clear();
   for(auto name:{"asyncWidget","effectWidget","separatorLine","rightLayout"}){
    if(auto*w=dialog->findChild<QWidget*>(name)){nativeVisibility.append({w,!w->isHidden()});w->hide();}
   }
   if(auto*box=dialog->findChild<QDialogButtonBox*>("buttonBox"))if(auto*b=box->button(QDialogButtonBox::RestoreDefaults)){nativeVisibility.append({b,!b->isHidden()});b->hide();}
   // Native shortcuts must not remove/reorder an invisible list selection.
   for(auto name:{"actionRemoveFilter","actionMoveUp","actionMoveDown","actionRenameFilter"})if(auto*a=dialog->findChild<QAction*>(name))if(dialog->actions().contains(a)){removedActions.append(a);dialog->removeAction(a);}
   dialog->setProperty("aftermarketNativeGraphActive",true);
   if(auto*w=dialog->findChild<QWidget*>("aftermarket-property-presets"))w->hide();
   active=true;rowControlsVisible(true);if(viewButton)viewButton->show();graphModeButton(toggle,true);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);body->show();
   refresh();graph->fitWidth();
  }else{
   active=false;rowControlsVisible(false);if(viewButton)viewButton->hide();body->hide();graphModeButton(toggle,false);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Maximum);
   for(auto&v:nativeVisibility)if(v.first)v.first->setVisible(v.second);
   nativeVisibility.clear();if(columns){columns->setStretch(0,leftStretch);columns->setStretch(1,rightStretch);columns.clear();}
   for(auto&a:removedActions)if(a)dialog->addAction(a);removedActions.clear();
   dialog->setProperty("aftermarketNativeGraphActive",false);
   if(auto*w=dialog->findChild<QWidget*>("aftermarket-property-presets"))w->show();
   for(auto*l:lists())if(l&&l->isVisible())for(int i=0;i<l->count();++i){
    auto f=rowSource(l->item(i));if(f&&utf(obs_source_get_uuid(f))==selected){l->setCurrentRow(i);l->setFocus();break;}
   }
   reloadNative();
  }
 }
 void report(bool ok,const QString&message){feedback->setText(ok?message+" · OBS Undo/Redo available":"Edit refused: filter or source changed");}
 void queueRefresh(){QTimer::singleShot(0,this,[this]{refresh();});}
 void refresh(){
  if(!active||!dialog||!dialog->isVisible())return;
  if(!valid(id)){toggle->setChecked(false);return;}
  OBSSourceAutoRelease s=obs_get_source_by_uuid(id.toUtf8().constData());
  QList<FilterGraphRow> rows;obs_source_enum_filters(s,[](obs_source_t*,obs_source_t*f,void*p){
   auto&rows=*static_cast<QList<FilterGraphRow>*>(p);if(rows.size()>=257)return;
   const auto flags=obs_source_get_output_flags(f);
   rows.append({utf(obs_source_get_uuid(f)),utf(obs_source_get_name(f)),utf(obs_source_get_unversioned_id(f)),obs_source_enabled(f),bool(flags&OBS_SOURCE_ASYNC),flags&(OBS_SOURCE_AUDIO|OBS_SOURCE_VIDEO)});
  },&rows);
  if(rows.size()>256){feedback->setText("Too many filters; use List mode.");toggle->setChecked(false);return;}
  if(std::none_of(rows.begin(),rows.end(),[this](const auto&r){return r.id==selected;}))selected=rows.isEmpty()?QString{}:rows.first().id;
  graph->setChain(id,utf(obs_source_get_name(s)),rows,selected,obs_source_get_output_flags(s)&(OBS_SOURCE_AUDIO|OBS_SOURCE_VIDEO));graph->refreshSettings();
  const auto notice=inspectorHistoryNotice();
  if(notice.serial!=historySeen){
   historySeen=notice.serial;
   if(notice.collection==sceneCollection&&notice.source==id)feedback->setText(notice.message);
  }
 }
};
}
struct NativeFilterGraph::State {
 QString path;QList<QPointer<Panel>> panels;bool queued=false;
 bool unified=false,switching=false;
 QList<QPointer<QTabBar>> tabs;
};
NativeFilterGraph::NativeFilterGraph(QString path):state_(new State{std::move(path),{},false}){qApp->installEventFilter(this);schedule();}
NativeFilterGraph::~NativeFilterGraph(){qApp->removeEventFilter(this);setUnifiedTabs(false);for(auto&p:state_->panels)if(p){p->restore();delete p.data();}}
void NativeFilterGraph::setUnifiedTabs(bool enabled){
 if(state_->unified==enabled)return;
 state_->unified=enabled;
 if(!enabled){for(auto&t:state_->tabs)if(t)delete t.data();state_->tabs.clear();}
 else schedule();
}
bool NativeFilterGraph::eventFilter(QObject*obj,QEvent*e){
 auto*w=qobject_cast<QWidget*>(obj);if(w&&(w->inherits("OBSBasicFilters")||w->inherits("OBSBasicProperties"))&&(e->type()==QEvent::Show||e->type()==QEvent::WindowTitleChange))schedule();
 return false;
}
void NativeFilterGraph::schedule(){if(state_->queued)return;state_->queued=true;QTimer::singleShot(0,this,[this]{state_->queued=false;scan();});}
void NativeFilterGraph::scan(){
 if(state_->unified){
  for(auto it=state_->tabs.begin();it!=state_->tabs.end();)if(it->isNull())it=state_->tabs.erase(it);else ++it;
  for(auto*w:QApplication::topLevelWidgets()){
   auto*d=qobject_cast<QDialog*>(w);
   if(!d||!d->isVisible()||d->findChild<QTabBar*>("aftermarket-source-editor-tabs"))continue;
   auto source=editorOwner(d);if(!supportsEditorTabs(source))continue;
   auto*layout=qobject_cast<QBoxLayout*>(d->layout());if(!layout)continue;
   const int own=d->inherits("OBSBasicFilters")?1:0;
   const auto id=utf(obs_source_get_uuid(source)),scene=collection();
   auto*bar=new QTabBar(d);bar->setObjectName("aftermarket-source-editor-tabs");bar->setExpanding(false);
   bar->setDocumentMode(true);bar->addTab("Properties");bar->addTab("Filters");bar->setCurrentIndex(own);
   bar->setTabToolTip(0,"Native source properties");bar->setTabToolTip(1,"Native filters (List or Graph)");
   layout->insertWidget(0,bar);state_->tabs.append(bar);
   connect(bar,&QTabBar::currentChanged,this,[this,bar,guard=QPointer<QDialog>(d),id,scene,own](int next){
    {QSignalBlocker block(bar);bar->setCurrentIndex(own);}
    if(next==own||state_->switching||!state_->unified||!guard)return;
    state_->switching=true;
    QTimer::singleShot(0,this,[this,guard,id,scene,next]{
     auto finish=[this]{state_->switching=false;};
     if(!guard||!guard->isVisible()||!state_->unified||scene!=collection()){finish();return;}
     auto source=editorOwner(guard);
     if(!supportsEditorTabs(source)||utf(obs_source_get_uuid(source))!=id){finish();return;}
     const char *destination=next==1?"OBSBasicFilters":"OBSBasicProperties";
     QPointer<QDialog> existing;
     for(auto*w:QApplication::topLevelWidgets())if(w->isVisible()&&w->inherits(destination)){
      auto*dialog=qobject_cast<QDialog*>(w);
      if(!dialog)continue;
      auto target=editorOwner(dialog);
      if(!target||utf(obs_source_get_uuid(target))!=id){
       // Never close someone else's editor or its unsaved transaction.
       QMessageBox::information(guard,"Source editor","Close the other source's editor before switching tabs.");
       finish();return;
      }
      existing=dialog;
     }
     const auto geometry=guard->geometry();
     if(!guard->close()){finish();return;} // native Save / Discard / Cancel
     if(scene!=collection()||obs_source_removed(source)){finish();return;}
     if(!existing){
      if(next==1)obs_frontend_open_source_filters(source);else obs_frontend_open_source_properties(source);
     }
     QTimer::singleShot(0,this,[this,scene,id,next,geometry]{
      if(scene==collection())for(auto*w:QApplication::topLevelWidgets()){
       auto*d=qobject_cast<QDialog*>(w);
       if(!d||!d->isVisible()||!d->inherits(next==1?"OBSBasicFilters":"OBSBasicProperties"))continue;
       auto source=editorOwner(d);
       if(!source||utf(obs_source_get_uuid(source))!=id)continue;
       d->resize(geometry.size());d->move(geometry.topLeft());d->raise();d->activateWindow();break;
      }
      state_->switching=false;schedule();
     });
    });
   });
  }
 }
 for(auto it=state_->panels.begin();it!=state_->panels.end();)if(it->isNull())it=state_->panels.erase(it);else ++it;
 for(auto*w:QApplication::topLevelWidgets()){
  auto*d=qobject_cast<QDialog*>(w);if(!d||!d->isVisible()||!d->inherits("OBSBasicFilters")||d->findChild<QWidget*>("aftermarket-native-filter-graph-panel"))continue;
  auto*container=d->findChild<QWidget*>("rightContainerLayout");auto*layout=container?qobject_cast<QBoxLayout*>(container->layout()):nullptr;
  if(!layout||!d->findChild<QWidget*>("rightLayout")||!d->findChild<QWidget*>("asyncWidget")||!d->findChild<QWidget*>("effectWidget"))continue;
  auto source=ownerFor(d);if(source)state_->panels.append(new Panel(d,layout,state_->path,source));
 }
}
}
