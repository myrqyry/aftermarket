#include "compact-action-button.h"
#include "source-inspector-dock.h"
#include "shared-inspector/transform-editor.hpp"
#include "obs-note-targets.h"
#include <QToolButton>
#include <QFileInfo>
#include <QDir>
#include <QMenu>
#include "plugin-theme-icons.h"
#include <obs.hpp>
#include <obs-frontend-api.h>
#include <QMainWindow>
#include <QAbstractItemView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QMap>
#include <QScopedValueRollback>
#include <QStyle>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QShowEvent>
#include <QHideEvent>
#include <QSet>
#include <graphics/vec2.h>
namespace augment {
namespace {
QString utf(const char *s){return s?QString::fromUtf8(s):QString{};}
QString uuid(obs_source_t *s){return s?utf(obs_source_get_uuid(s)):QString{};}
void label(QLabel *w,const QString &s){if(w->text()!=s)w->setText(s);}
QString currentCollection(){char *name=obs_frontend_get_current_scene_collection();auto result=utf(name);bfree(name);return result;}
struct Selection{QString source,scene;qint64 item=-1;int count=0,visited=0;QSet<obs_scene_t*> ancestors;};
void selected(obs_scene_t *scene,Selection &s){
 if(!scene||s.visited>=25000||s.ancestors.contains(scene)||s.ancestors.size()>=16)return;
 s.ancestors.insert(scene);
 obs_scene_enum_items(scene,[](obs_scene_t *owner,obs_sceneitem_t *item,void *p){
  auto &state=*static_cast<Selection*>(p);
  if(++state.visited>25000)return false;
  if(obs_sceneitem_selected(item)){
   ++state.count;state.source=uuid(obs_sceneitem_get_source(item));
   state.scene=uuid(obs_scene_get_source(owner));state.item=obs_sceneitem_get_id(item);
  }
  if(obs_sceneitem_is_group(item))selected(obs_sceneitem_group_get_scene(item),state);
  return state.count<=1&&state.visited<=25000;
 },&s);
 s.ancestors.remove(scene);
}
}
SourceInspectorDock::SourceInspectorDock(QMainWindow *main,QString presetFile,std::shared_ptr<ContextNotes> notes):QWidget(main),presets_(presetFile),notes_(std::move(notes)){
 setObjectName("aftermarket-source-inspector");
 auto *root=new QVBoxLayout(this);root->setContentsMargins(6,6,6,6);
 auto *header=new QHBoxLayout;heading_=new QLabel("Select one source",this);
 heading_->setObjectName("aftermarket-inspect-name");heading_->setTextFormat(Qt::PlainText);heading_->setWordWrap(true);
 header->addWidget(heading_,1);
 sourceNote_=new QToolButton(this);sourceNote_->setObjectName("aftermarket-source-note");sourceNote_->setAutoRaise(true);sourceNote_->setText("ⓘ");sourceNote_->setAccessibleName("Edit source note");sourceNote_->hide();header->addWidget(sourceNote_);
 connect(sourceNote_,&QToolButton::clicked,this,[this]{editSourceNote(false);});
 heading_->setContextMenuPolicy(Qt::CustomContextMenu);
 connect(heading_,&QWidget::customContextMenuRequested,this,[this](const QPoint &p){
  if(target_.source.isEmpty())return;const auto source=target_.source;QMenu menu(this);menu.addAction(sourceNote_->isHidden()?"Add note…":"Edit note…",this,[this,source]{if(target_.source==source)editSourceNote(false);});menu.exec(heading_->mapToGlobal(p));
 });
 pin_=new QPushButton("Pin",this);pin_->setCheckable(true);pin_->setObjectName("aftermarket-inspect-pin");header->addWidget(pin_);root->addLayout(header);
 detail_=new QLabel(this);detail_->setObjectName("aftermarket-inspect-detail");detail_->setTextFormat(Qt::PlainText);detail_->setWordWrap(true);root->addWidget(detail_);
 auto *buttons=new QHBoxLayout;properties_=new QPushButton("Properties…",this);properties_->setObjectName("aftermarket-inspect-properties");
 filters_=new QPushButton("Filters…",this);filters_->setObjectName("aftermarket-inspect-filters");
 buttons->addWidget(properties_);buttons->addWidget(filters_);root->addLayout(buttons);
 auto *transformArea=new QWidget(this);auto *transformLayout=new QVBoxLayout(transformArea);transformLayout->setContentsMargins(0,0,0,0);root->addWidget(transformArea);
 transform_=new QLabel(transformArea);transform_->setTextFormat(Qt::PlainText);transform_->setWordWrap(true);transform_->setObjectName("aftermarket-inspect-transform");auto *transformRow=new QHBoxLayout;transformRow->addWidget(transform_,1);
 itemNote_=new QToolButton(this);itemNote_->setObjectName("aftermarket-item-note");itemNote_->setAutoRaise(true);itemNote_->setText("ⓘ");itemNote_->setAccessibleName("Edit scene item note");itemNote_->hide();transformRow->addWidget(itemNote_,0,Qt::AlignTop);transformLayout->addLayout(transformRow);
 connect(itemNote_,&QToolButton::clicked,this,[this]{editSourceNote(true);});
 transform_->setContextMenuPolicy(Qt::CustomContextMenu);
 connect(transform_,&QWidget::customContextMenuRequested,this,[this](const QPoint &p){
  if(target_.item<0)return;const auto target=target_;QMenu menu(this);menu.addAction(itemNote_->isHidden()?"Add item note…":"Edit item note…",this,[this,target]{if(target_.source==target.source&&target_.scene==target.scene&&target_.item==target.item)editSourceNote(true);});menu.exec(transform_->mapToGlobal(p));
 });
 editorToggle_=new QPushButton("Edit transform",this);
 editorToggle_->setObjectName("aftermarket-transform-editor-toggle");editorToggle_->setCheckable(true);transformLayout->addWidget(editorToggle_);
 editorPanel_=new QWidget(this);auto *editorLayout=new QVBoxLayout(editorPanel_);editorLayout->setContentsMargins(0,0,0,0);
 editor_=new loam_inspector::TransformEditor(editorPanel_);editorLayout->addWidget(editor_,1);
 auto *editorButtons=new QHBoxLayout;
 editorDiscard_=new QPushButton("Discard",editorPanel_);editorDiscard_->setObjectName("aftermarket-transform-discard");
 editorApply_=new QPushButton("Apply",editorPanel_);editorApply_->setObjectName("aftermarket-transform-apply");
 editorButtons->addStretch();editorButtons->addWidget(editorDiscard_);editorButtons->addWidget(editorApply_);editorLayout->addLayout(editorButtons);
 transformLayout->addWidget(editorPanel_,1);editorPanel_->hide();
 connect(editorToggle_,&QPushButton::toggled,this,[this](bool shown){editorPanel_->setVisible(shown);if(shown)refresh();});
 connect(editorDiscard_,&QPushButton::clicked,this,[this]{resetEditor();refresh();label(feedback_,"Transform draft discarded.");});
 connect(editorApply_,&QPushButton::clicked,this,[this]{
  if(!editor_->dirty()||!currentTargetStillValid()||editorCollection_!=currentCollection()){
   label(feedback_,"Target changed. Discard the draft before continuing.");return;
  }
  const auto draft=editor_->draft();
  if(!applyItemTransformDraft(target_,editorBase_,encodeTransform(draft.info,draft.crop))){
   label(feedback_,"Transform changed externally or is unavailable. Discard to reload.");return;
  }
  resetEditor();refresh();label(feedback_,"Transform applied. Undo from OBS Edit menu.");
 });
 auto *presetRow=new QHBoxLayout;
 transformPresets_=new QComboBox(this);transformPresets_->setObjectName("aftermarket-inspect-transform-presets");
 transformPresets_->setEditable(true);transformPresets_->setInsertPolicy(QComboBox::NoInsert);
 transformPresets_->lineEdit()->setPlaceholderText("Transform preset name");
 presetRow->addWidget(transformPresets_,1);
 saveTransform_=new QPushButton(this);saveTransform_->setObjectName("aftermarket-inspect-transform-save");saveTransform_->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));saveTransform_->setToolTip("Save new transform preset");saveTransform_->setAccessibleName("Save transform preset");
 loadTransform_=new QPushButton(this);loadTransform_->setObjectName("aftermarket-inspect-transform-load");loadTransform_->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));loadTransform_->setToolTip("Load named transform preset");loadTransform_->setAccessibleName("Load transform preset");
 deleteTransform_=new QPushButton(this);deleteTransform_->setIcon(style()->standardIcon(QStyle::SP_TrashIcon));deleteTransform_->setToolTip("Delete named transform preset");deleteTransform_->setAccessibleName("Delete transform preset");
 for(auto *button:{saveTransform_,loadTransform_,deleteTransform_})button->setFixedWidth(qMax(button->sizeHint().height(),style()->pixelMetric(QStyle::PM_SmallIconSize)+14));
 presetRow->addWidget(saveTransform_);presetRow->addWidget(loadTransform_);presetRow->addWidget(deleteTransform_);transformLayout->addLayout(presetRow);
 feedback_=new QLabel(this);feedback_->setTextFormat(Qt::PlainText);feedback_->setWordWrap(true);feedback_->setObjectName("aftermarket-inspect-feedback");root->addWidget(feedback_);
 editor_->onChanged=[this]{updateEditorActions();};
 refreshPresetNames();
 connect(saveTransform_,&QPushButton::clicked,this,[this]{
  if(editor_->dirty()||!currentTargetStillValid())return;
  const auto name=transformPresets_->currentText().trimmed();
  const auto data=readItemTransform(target_);
  if(data.isEmpty()||!presets_.save("transform:v1",name,data,false)){
   label(feedback_,"Choose a new preset name and an unlocked top-level scene item.");return;
  }
  refreshPresetNames();transformPresets_->setCurrentText(name);label(feedback_,"Transform preset saved.");
 });
 connect(loadTransform_,&QPushButton::clicked,this,[this]{
  if(editor_->dirty()||!currentTargetStillValid())return;
  const auto data=presets_.read("transform:v1",transformPresets_->currentText().trimmed());
  if(data.isEmpty()||!applyItemTransform(target_,data)){label(feedback_,"Preset unavailable or target changed.");return;}
  label(feedback_,"Transform loaded. Undo from OBS Edit menu.");refresh();
 });
 connect(deleteTransform_,&QPushButton::clicked,this,[this]{
  const auto name=transformPresets_->currentText().trimmed();
  if(!presets_.names("transform:v1").contains(name))return;
  auto *prompt=new QMessageBox(QMessageBox::Question,"Delete transform preset","Delete this named transform preset?",QMessageBox::Yes|QMessageBox::No,this);
  prompt->setDefaultButton(QMessageBox::No);prompt->setAttribute(Qt::WA_DeleteOnClose);
  connect(prompt,&QMessageBox::finished,this,[this,name](int result){
   if(result!=QMessageBox::Yes)return;
   if(presets_.remove("transform:v1",name)){refreshPresetNames();label(feedback_,"Preset deleted.");}
  });prompt->open();
 });
 search_=new QLineEdit(this);search_->setPlaceholderText("Search filters…");search_->setClearButtonEnabled(true);
 auto *viewRow=new QHBoxLayout;viewRow->addWidget(search_,1);
 graphToggle_=new QPushButton("Graph",this);graphToggle_->setObjectName("aftermarket-inspect-filter-graph-toggle");graphToggle_->setCheckable(true);graphToggle_->setToolTip("Switch native filter list / graph");viewRow->addWidget(graphToggle_);root->addLayout(viewRow);

 filterList_=new QListWidget(this);filterList_->setObjectName("aftermarket-inspect-filter-list");root->addWidget(filterList_,1);
 filterGraph_=new FilterGraphView(this,QFileInfo(presetFile).dir().filePath("filter-graph-layouts.json"));root->addWidget(filterGraph_,1);filterGraph_->hide();
 graphToolbar_=new QWidget(this);auto *graphRows=new QVBoxLayout(graphToolbar_);graphRows->setContentsMargins(0,0,0,0);graphRows->setSpacing(3);
 auto *graphTools=new QHBoxLayout;graphTools->setSpacing(3);graphRows->addLayout(graphTools);
 auto *layoutTools=new QHBoxLayout;layoutTools->setSpacing(3);graphRows->addLayout(layoutTools);
 auto *zoomOut=new CompactActionButton("−",graphToolbar_),*zoomIn=new CompactActionButton("+",graphToolbar_);
 auto *fit=new QPushButton("Fit width",graphToolbar_);
 fit->setObjectName("aftermarket-filter-graph-fit-node");
 auto *fitAll=new QPushButton("All",graphToolbar_);fitAll->setObjectName("aftermarket-filter-graph-fit-all");fitAll->setToolTip("Fit entire graph in view");
 auto *focusNode=new QPushButton("Focus",graphToolbar_);focusNode->setObjectName("aftermarket-filter-graph-focus");focusNode->setToolTip("Focus selected filter");
 auto *direction=new QPushButton("Horizontal",graphToolbar_);direction->setObjectName("aftermarket-filter-graph-direction");direction->setCheckable(true);
 direction->setToolTip("Switch between vertical and horizontal filter flow");
 zoomOut->setAccessibleName("Zoom graph out");zoomIn->setAccessibleName("Zoom graph in");
 auto *reload=new QPushButton(graphToolbar_);reload->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));reload->setAccessibleName("Reload graph settings");reload->setToolTip("Reload node settings and property metadata");
 connect(reload,&QPushButton::clicked,this,[this]{filterGraph_->reload();});
 auto *freeLayout=new QPushButton("Free",graphToolbar_);freeLayout->setObjectName("aftermarket-filter-graph-free");freeLayout->setCheckable(true);
 freeLayout->setToolTip("Free node placement; drag grips without changing processing order");
 auto *resetLayout=new QPushButton(graphToolbar_);resetLayout->setObjectName("aftermarket-filter-graph-reset");
 resetLayout->setIcon(style()->standardIcon(QStyle::SP_DialogResetButton));resetLayout->setAccessibleName("Reset graph layout");resetLayout->setToolTip("Reset positions for this source and direction");
 connect(freeLayout,&QPushButton::toggled,this,[this](bool on){filterGraph_->setFreeLayout(on);});
 connect(resetLayout,&QPushButton::clicked,this,[this]{filterGraph_->resetLayout();});
 auto *tidy=new QPushButton("Tidy",graphToolbar_);tidy->setObjectName("aftermarket-filter-graph-tidy");tidy->setToolTip("Separate overlapping cards without changing filter order");tidy->setEnabled(false);
 connect(freeLayout,&QPushButton::toggled,tidy,&QPushButton::setEnabled);
 connect(tidy,&QPushButton::clicked,this,[this]{filterGraph_->tidyLayout();});
 filterGraph_->layoutFeedback=[this](const QString&message){label(feedback_,message);};
 graphTools->addWidget(zoomOut);graphTools->addWidget(fit,1);graphTools->addWidget(zoomIn);graphTools->addWidget(fitAll);graphTools->addWidget(focusNode);
 auto *overview=new QPushButton("Overview",graphToolbar_);overview->setObjectName("aftermarket-filter-graph-overview");overview->setCheckable(true);
 overview->setToolTip("Compact signal-flow overview; expand individual filters without changing the normal detail layout");
 connect(overview,&QPushButton::toggled,this,[this](bool on){filterGraph_->setOverview(on);});
 layoutTools->addWidget(direction,1);layoutTools->addWidget(freeLayout);layoutTools->addWidget(resetLayout);layoutTools->addWidget(tidy);layoutTools->addWidget(overview);layoutTools->addWidget(reload);root->addWidget(graphToolbar_);graphToolbar_->hide();
 connect(zoomOut,&QPushButton::clicked,this,[this]{filterGraph_->zoomBy(1/1.2);});
 connect(zoomIn,&QPushButton::clicked,this,[this]{filterGraph_->zoomBy(1.2);});
 connect(fit,&QPushButton::clicked,this,[this]{filterGraph_->fitWidth();});
 connect(fitAll,&QPushButton::clicked,this,[this]{filterGraph_->fitAll();});
 connect(focusNode,&QPushButton::clicked,this,[this]{filterGraph_->focusSelected();});
 connect(direction,&QPushButton::toggled,this,[this,direction,fit](bool horizontal){filterGraph_->setHorizontal(horizontal);direction->setText(horizontal?"Vertical":"Horizontal");fit->setText(horizontal?"Fit nodes":"Fit width");});
 connect(graphToggle_,&QPushButton::toggled,this,[this,transformArea](bool graph){
  if(graph&&editor_->dirty()){
   QSignalBlocker blocker(graphToggle_);graphToggle_->setChecked(false);
   label(feedback_,"Apply or discard the transform draft before switching to graph.");return;
  }
  if(graph)search_->clear();
  transformArea->setVisible(!graph);detail_->setVisible(!graph);usageButton_->setVisible(!graph);usage_->setVisible(!graph);

  search_->setVisible(!graph);filterList_->setVisible(!graph);filterGraph_->setVisible(graph);graphToolbar_->setVisible(graph);
  graphToggle_->setText(graph?"List":"Graph");
  if(graph){updateFilterGraph();filterGraph_->fitWidth();}
 });
 filterGraph_->select=[this](const QString&owner,const QString&id){
  if(owner!=target_.source||!currentTargetStillValid())return;
  for(int i=0;i<filterList_->count();++i)if(filterList_->item(i)->data(Qt::UserRole).toString()==id){filterList_->setCurrentRow(i);break;}
 };
 filterGraph_->bypass=[this](const QString&owner,const QString&id,bool on){
  if(owner==target_.source&&currentTargetStillValid()){
   if(!setInspectorFilterEnabled(owner,id,on))label(feedback_,"Filter no longer available.");
   schedule();
  }
 };
 filterGraph_->actionButton=[this](const QString&owner,const QString&id,const QString&key,const QByteArray&rev){
  if(owner!=target_.source||!currentTargetStillValid())return;
  QPointer<SourceInspectorDock> guard(this);
  const bool invoked=invokeFilterGraphButton(owner,id,key,rev);
  if(guard&&guard->target_.source==owner&&guard->currentTargetStillValid()){
   label(guard->feedback_,invoked?"Native action invoked":"Action unavailable or settings changed");
   QTimer::singleShot(0,guard.data(),[guard]{if(guard)guard->refresh();});
  }
 };
 filterGraph_->edit=[this](const QString&owner,const QString&id,const QString&key,const QVariant&value,const QByteArray&expected){
  if(owner!=target_.source||!currentTargetStillValid())return;
  label(feedback_,applyFilterGraphProperty(owner,id,key,value,expected)?"Filter setting changed. Undo from OBS Edit menu.":"Setting changed externally or unavailable. Reloaded node.");
  schedule();
 };
 filterGraph_->reorder=[this](const QString&owner,const QString&id,const QStringList&expected,int destination){
  if(owner!=target_.source||!currentTargetStillValid())return;
  label(feedback_,dragInspectorFilter(owner,id,expected,destination)?"Filter reordered. Undo from OBS Edit menu.":"Drop refused: filter category or chain changed.");
  schedule();
 };
 filterGraph_->bindAux=[this](const QString&owner,const QString&id,int slot,const QString&source,const QByteArray&expected){
  if(owner!=target_.source||!currentTargetStillValid())return;
  label(feedback_,bindFilterGraphAux(owner,id,slot,source,expected)?"External binding changed. Undo from OBS Edit menu.":"External binding refused: source or filter changed.");
  schedule();
 };
 filterGraph_->addFilter=[this](const QString&owner,const QString&type){
  if(owner!=target_.source||!currentTargetStillValid())return;
  label(feedback_,addInspectorFilter(owner,type)?"Filter added. Undo from OBS Edit menu.":"Filter unavailable or could not be created.");refresh();
 };
 filterGraph_->removeFilter=[this](const QString&owner,const QString&id){
  if(owner==target_.source&&currentTargetStillValid()&&filterList_->currentItem()&&filterList_->currentItem()->data(Qt::UserRole).toString()==id)confirmRemoveFilter();
 };
 filterGraph_->openNative=[this](const QString&owner){
  if(owner!=target_.source||!currentTargetStillValid())return;
  OBSSourceAutoRelease source=obs_get_source_by_uuid(owner.toUtf8().constData());
  if(source&&!obs_source_removed(source))obs_frontend_open_source_filters(source);
 };
 attachNoteRows(filterList_,[this](QListWidgetItem *row){editFilterNote(row);});
 filterList_->setContextMenuPolicy(Qt::CustomContextMenu);
 connect(filterList_,&QListWidget::customContextMenuRequested,this,[this](const QPoint &p){
  auto *row=filterList_->itemAt(p);if(!row)return;
  // A persistent model index survives selection changes, not row removal.
  const auto id=row->data(Qt::UserRole).toString(),owner=target_.source;
  QMenu menu(this);menu.addAction(row->data(NoteTextRole).toString().isEmpty()?"Add note…":"Edit note…",this,[this,id,owner]{
   if(target_.source!=owner)return;
   for(int i=0;i<filterList_->count();++i)if(filterList_->item(i)->data(Qt::UserRole).toString()==id){editFilterNote(filterList_->item(i));break;}
  });menu.exec(filterList_->viewport()->mapToGlobal(p));
 });
 auto *orderRow=new QHBoxLayout;
 up_=new QPushButton(this);up_->setIcon(style()->standardIcon(QStyle::SP_ArrowUp));up_->setObjectName("aftermarket-inspect-filter-up");up_->setAccessibleName("Move filter up");
 down_=new QPushButton(this);down_->setIcon(style()->standardIcon(QStyle::SP_ArrowDown));down_->setObjectName("aftermarket-inspect-filter-down");down_->setAccessibleName("Move filter down");
 addFilter_=new QPushButton("+",this);addFilter_->setObjectName("aftermarket-inspect-filter-add");addFilter_->setAccessibleName("Add filter");addFilter_->setToolTip("Add a compatible OBS filter");
 removeFilter_=new QPushButton(this);removeFilter_->setIcon(style()->standardIcon(QStyle::SP_TrashIcon));removeFilter_->setObjectName("aftermarket-inspect-filter-remove");removeFilter_->setAccessibleName("Remove selected filter");removeFilter_->setToolTip("Remove selected filter");
 orderRow->addWidget(up_);orderRow->addWidget(down_);orderRow->addStretch();orderRow->addWidget(addFilter_);orderRow->addWidget(removeFilter_);root->addLayout(orderRow);
 connect(addFilter_,&QPushButton::clicked,this,[this]{openFilterPicker();});
 connect(removeFilter_,&QPushButton::clicked,this,[this]{confirmRemoveFilter();});
 connect(up_,&QPushButton::clicked,this,[this]{changeFilterOrder(true);});
 connect(down_,&QPushButton::clicked,this,[this]{changeFilterOrder(false);});
 connect(filterList_,&QListWidget::itemChanged,this,[this](QListWidgetItem *item){
  if(updating_||!item)return;
  if(!currentTargetStillValid()){schedule();return;}
  const auto id=item->data(Qt::UserRole).toString();
  if(!setInspectorFilterEnabled(target_.source,id,item->checkState()==Qt::Checked))label(feedback_,"Filter no longer available.");
  schedule();
 });
 connect(filterList_,&QListWidget::currentItemChanged,this,[this]{const bool selected=filterList_->currentItem()!=nullptr;up_->setEnabled(selected);down_->setEnabled(selected);removeFilter_->setEnabled(selected);if(filterGraph_)filterGraph_->setSelected(selected?filterList_->currentItem()->data(Qt::UserRole).toString():QString{});});
 usageButton_=new QPushButton("Find scene usage",this);root->addWidget(usageButton_);
 usage_=new QLabel(this);usage_->setWordWrap(true);usage_->setTextFormat(Qt::PlainText);usage_->setObjectName("aftermarket-inspect-usage");root->addWidget(usage_);
 connect(pin_,&QPushButton::toggled,this,[this](bool on){setPinned(on);schedule();});
 connect(search_,&QLineEdit::textChanged,this,[this]{updateFilterList();});
 connect(usageButton_,&QPushButton::clicked,this,[this]{updateUsage();});
 auto openNative=[this](bool filter){
  OBSSourceAutoRelease source=obs_get_source_by_uuid(target_.source.toUtf8().constData());
  if(!source||obs_source_removed(source))return;
  if(filter)obs_frontend_open_source_filters(source);else obs_frontend_open_source_properties(source);
 };
 connect(properties_,&QPushButton::clicked,this,[openNative]{openNative(false);});
 connect(filters_,&QPushButton::clicked,this,[openNative]{openNative(true);});
 historySeen_=inspectorHistoryNotice().serial;
 refreshTimer_.setInterval(750);connect(&refreshTimer_,&QTimer::timeout,this,[this]{refresh();});
 coalesce_.setSingleShot(true);coalesce_.setInterval(40);connect(&coalesce_,&QTimer::timeout,this,[this]{refresh();});
 if(main)if(auto *tree=main->findChild<QAbstractItemView*>("sources"))
  if(tree->selectionModel())connect(tree->selectionModel(),&QItemSelectionModel::selectionChanged,this,[this]{schedule();});
 clearSelection();
}
void SourceInspectorDock::setPinned(bool pinned){
 pinned_=pinned&&!target_.source.isEmpty();
 const QSignalBlocker block(pin_);pin_->setChecked(pinned_);pin_->setText(pinned_?"Unpin":"Pin");
}
void SourceInspectorDock::clearSelection(){
 if(!historySource_.isEmpty()&&feedback_->text()==historyMessage_)label(feedback_,{});
 historySource_.clear();historyMessage_.clear();
 historySeen_=inspectorHistoryNotice().serial;
 resetEditor();target_={};sourceNote_->hide();itemNote_->hide();setPinned(false);label(heading_,"Select one source");label(detail_,"Select a source in the Sources list, or search with @ in the Command Center to inspect a source.");label(transform_,{});label(usage_,{});
 if(!filterRows_.isEmpty()||filterList_->count()){filterRows_.clear();updateFilterList();}updateFilterGraph();setTransformAvailable(false);addFilter_->setEnabled(false);removeFilter_->setEnabled(false);up_->setEnabled(false);down_->setEnabled(false);pin_->setEnabled(false);properties_->setEnabled(false);filters_->setEnabled(false);usageButton_->setEnabled(false);
}
void SourceInspectorDock::schedule(){if(isVisible()&&!coalesce_.isActive())coalesce_.start();}
void SourceInspectorDock::showEvent(QShowEvent *e){QWidget::showEvent(e);schedule();refreshTimer_.start();}
void SourceInspectorDock::hideEvent(QHideEvent *e){refreshTimer_.stop();coalesce_.stop();QWidget::hideEvent(e);}
bool SourceInspectorDock::inspect(const QuickFindEntry &entry){
 if(entry.kind!=QuickFindEntry::Source||editor_->dirty())return false;
 OBSSourceAutoRelease source=obs_get_source_by_uuid(entry.id.toUtf8().constData());
 if(!source||obs_source_removed(source))return false;
 resetEditor();target_={entry.id,{},-1};label(usage_,{});setPinned(true);refresh();return true;
}
void SourceInspectorDock::refresh(){
 if(!isVisible())return;
 if(!editorCollection_.isEmpty()&&editorCollection_!=currentCollection()){clearSelection();}
 if(!pinned_){
  OBSSourceAutoRelease current=obs_frontend_preview_program_mode_active()?obs_frontend_get_current_preview_scene():obs_frontend_get_current_scene();
  Selection s;selected(obs_scene_from_source(current),s);
  const bool same=s.count==1&&s.visited<=25000&&target_.source==s.source&&target_.scene==s.scene&&target_.item==s.item;
  if(!same&&editor_->dirty()){
   label(feedback_,"Selection changed. Return to the original item or discard the transform draft.");
  }else{
   if(s.count!=1||s.visited>25000){clearSelection();if(s.count>1)label(heading_,"Select one source (multiple selected)");return;}
   if(!same){resetEditor();label(usage_,{});}
   target_={s.source,s.scene,s.item};
  }
 }
 OBSSourceAutoRelease source=obs_get_source_by_uuid(target_.source.toUtf8().constData());
 if(!source||obs_source_removed(source)){clearSelection();return;}
 QString description=utf(obs_source_get_display_name(obs_source_get_id(source)))+
    QString(" · %1 × %2").arg(obs_source_get_width(source)).arg(obs_source_get_height(source));
 label(heading_,utf(obs_source_get_name(source)));label(detail_,description);
 pin_->setEnabled(true);properties_->setEnabled(true);filters_->setEnabled(true);usageButton_->setEnabled(true);
 if(target_.item>=0){
  OBSSourceAutoRelease owner=obs_get_source_by_uuid(target_.scene.toUtf8().constData());
  auto *scene=owner&&!obs_source_removed(owner)?obs_scene_from_source(owner):nullptr;
  if(!scene&&owner&&!obs_source_removed(owner))scene=obs_group_from_source(owner);
  auto *item=scene?obs_scene_find_sceneitem_by_id(scene,target_.item):nullptr;
  if(!item||uuid(obs_sceneitem_get_source(item))!=target_.source){clearSelection();return;}
  const bool editable=!obs_sceneitem_locked(item)&&!obs_sceneitem_is_group(item)&&obs_scene_from_source(owner)!=nullptr;
  setTransformAvailable(editable);refreshEditor(editable);
  vec2 pos,scale;obs_sceneitem_get_pos(item,&pos);obs_sceneitem_get_scale(item,&scale);
  label(transform_,QString("Scene item · %1%2\nPosition %3, %4 · Scale %5, %6 · Rotation %7°")
     .arg(utf(obs_source_get_name(owner)),obs_sceneitem_locked(item)?" · Locked":"")
     .arg(pos.x,0,'f',1).arg(pos.y,0,'f',1).arg(scale.x,0,'f',2).arg(scale.y,0,'f',2).arg(obs_sceneitem_get_rot(item),0,'f',1));
 }else{setTransformAvailable(false);refreshEditor(false);label(transform_,"Shared source · select a scene item for its transform");}
 QList<FilterRow> rows;
 obs_source_enum_filters(source,[](obs_source_t*,obs_source_t *filter,void *p){
  auto *list=static_cast<QList<FilterRow>*>(p);
  if(list->size()<257)list->append({uuid(filter),utf(obs_source_get_name(filter)),utf(obs_source_get_unversioned_id(filter)),obs_source_enabled(filter),(obs_source_get_output_flags(filter)&OBS_SOURCE_ASYNC)!=0,obs_source_get_output_flags(filter)&(OBS_SOURCE_AUDIO|OBS_SOURCE_VIDEO)});
 },&rows);
 addFilter_->setEnabled(rows.size()<256);
 if(rows.size()>256)rows.clear();
 if(rows!=filterRows_){filterRows_=rows;updateFilterList();}
 updateFilterGraph();if(filterGraph_->isVisible())filterGraph_->refreshSettings();
 if(!historySource_.isEmpty()&&historySource_!=target_.source){
  if(feedback_->text()==historyMessage_)label(feedback_,{});
  historySource_.clear();historyMessage_.clear();
 }
 const auto notice=inspectorHistoryNotice();
 if(notice.serial!=historySeen_){
  historySeen_=notice.serial;
  if(notice.collection==currentCollection()&&notice.source==target_.source){
   historySource_=notice.source;historyMessage_=notice.message;label(feedback_,notice.message);
  }
 }
 refreshNotes();
}
bool SourceInspectorDock::currentTargetStillValid()const{
 if(target_.source.isEmpty())return false;
 if(!editorCollection_.isEmpty()&&editorCollection_!=currentCollection())return false;
 if(pinned_)return true;
 OBSSourceAutoRelease current=obs_frontend_preview_program_mode_active()?obs_frontend_get_current_preview_scene():obs_frontend_get_current_scene();
 Selection s;selected(obs_scene_from_source(current),s);
 return s.count==1&&s.visited<=25000&&s.source==target_.source&&s.scene==target_.scene&&s.item==target_.item;
}
void SourceInspectorDock::refreshPresetNames(){
 const auto current=transformPresets_->currentText();
 const QSignalBlocker block(transformPresets_);
 transformPresets_->clear();transformPresets_->addItems(presets_.names("transform:v1"));transformPresets_->setCurrentText(current);
}
void SourceInspectorDock::setTransformAvailable(bool available){
 transformPresets_->setEnabled(available&&!editor_->dirty());saveTransform_->setEnabled(available&&!editor_->dirty());
 loadTransform_->setEnabled(available&&!editor_->dirty());deleteTransform_->setEnabled(available&&!editor_->dirty());
 editorToggle_->setEnabled(available||editor_->dirty());
}
void SourceInspectorDock::resetEditor(){
 editorBase_.clear();editorCollection_.clear();editor_->invalidate();
}
void SourceInspectorDock::updateEditorActions(){
 const bool dirty=editor_->dirty();
 editorDiscard_->setEnabled(dirty);
 editorApply_->setEnabled(dirty&&editor_->available());
 if(dirty)setTransformAvailable(editor_->available());
}
void SourceInspectorDock::refreshEditor(bool available){
 const auto live=available?readItemTransform(target_):QByteArray{};
 if(editor_->dirty()){
  editor_->setLocked(live.isEmpty());
  updateEditorActions();return;
 }
 if(live.isEmpty()){
  resetEditor();updateEditorActions();return;
 }
 if(live!=editorBase_){
  loam_inspector::TransformState state;
  if(!decodeTransform(live,state.info,state.crop)){resetEditor();return;}
  editorBase_=live;editorCollection_=currentCollection();editor_->load(state,false);
 }else editor_->setLocked(false);
 setTransformAvailable(true);updateEditorActions();
}
void SourceInspectorDock::changeFilterOrder(bool up){
 auto *item=filterList_->currentItem();if(!item||!currentTargetStillValid())return;
 if(!moveInspectorFilter(target_.source,item->data(Qt::UserRole).toString(),up))label(feedback_,"No further filter in this native category.");
 else label(feedback_,"Filter reordered. Undo from OBS Edit menu.");
 refresh();
}
void SourceInspectorDock::openFilterPicker(){
 if(!currentTargetStillValid())return;
 if(auto *existing=findChild<QInputDialog*>("aftermarket-inspect-filter-picker");existing&&existing->isVisible())return;
 const auto source=target_.source;
 const auto types=inspectorFilterTypes(source);
 QMap<QString,QString> choices;
 for(const auto &type:types){
  auto name=type.name;if(choices.contains(name))name+=" ("+type.id+")";
  choices.insert(name,type.id);
 }
 if(choices.isEmpty()){label(feedback_,"No compatible filter types available.");return;}
 auto *picker=new QInputDialog(this);
 picker->setObjectName("aftermarket-inspect-filter-picker");picker->setWindowTitle("Add OBS filter");picker->setLabelText("Filter type");
 picker->setComboBoxItems(choices.keys());picker->setComboBoxEditable(false);
 if(auto *combo=picker->findChild<QComboBox*>()){
  const PluginThemeIcons pluginIcons;
  for(int i=0;i<combo->count();++i){
   PalettePluginIcons::bind(combo,combo->model()->index(i,combo->modelColumn()),
       pluginIcons.filter(choices.value(combo->itemText(i))),QPalette::ButtonText);
  }
 }
 picker->setAttribute(Qt::WA_DeleteOnClose);
 connect(picker,&QInputDialog::accepted,this,[this,picker,source,choices]{
  if(!isVisible()||target_.source!=source||!currentTargetStillValid())return;
  const auto type=choices.value(picker->textValue());
  label(feedback_,addInspectorFilter(source,type)?"Filter added. Undo from OBS Edit menu.":"Filter unavailable or could not be created.");
  refresh();
 });picker->open();
}
void SourceInspectorDock::confirmRemoveFilter(){
 auto *row=filterList_->currentItem();
 if(!row||!currentTargetStillValid())return;
 if(auto *existing=findChild<QMessageBox*>("aftermarket-inspect-filter-remove-confirm");existing&&existing->isVisible())return;
 const auto source=target_.source,id=row->data(Qt::UserRole).toString();
 auto *prompt=new QMessageBox(QMessageBox::Question,"Remove filter","Remove "+row->text()+" from this shared source?",QMessageBox::Yes|QMessageBox::No,this);
 prompt->setTextFormat(Qt::PlainText);prompt->setObjectName("aftermarket-inspect-filter-remove-confirm");
 prompt->setDefaultButton(QMessageBox::No);prompt->setAttribute(Qt::WA_DeleteOnClose);
 connect(prompt,&QMessageBox::finished,this,[this,source,id](int result){
  if(result!=QMessageBox::Yes||!isVisible()||target_.source!=source||!currentTargetStillValid())return;
  label(feedback_,removeInspectorFilter(source,id)?"Filter removed. Undo from OBS Edit menu.":"Cannot safely remove this filter; use the native Filters dialog.");
  refresh();
 });prompt->open();
}
void SourceInspectorDock::updateFilterList(){
 const auto current=filterList_->currentItem()?filterList_->currentItem()->data(Qt::UserRole).toString():QString{};
 const QScopedValueRollback<bool> guard(updating_,true);
 const QSignalBlocker blocker(filterList_);
 filterList_->clear();
 const PluginThemeIcons pluginIcons;
 for(const auto &row:filterRows_)if(row.name.contains(search_->text(),Qt::CaseInsensitive)){
  auto *item=new QListWidgetItem(row.name,filterList_);
  PalettePluginIcons::bind(filterList_,filterList_->model()->index(filterList_->count()-1,0),pluginIcons.filter(row.type));
  item->setData(Qt::UserRole,row.id);item->setFlags(item->flags()|Qt::ItemIsUserCheckable);
  item->setCheckState(row.enabled?Qt::Checked:Qt::Unchecked);
  item->setData(NoteTextRole,notes_?notes_->get(noteKey("filter",row.id,target_.source)):QString{});
  if(!current.isEmpty()&&current==row.id)filterList_->setCurrentItem(item);
 }
 const bool selected=filterList_->currentItem()!=nullptr;up_->setEnabled(selected);down_->setEnabled(selected);removeFilter_->setEnabled(selected);
}
void SourceInspectorDock::updateFilterGraph(){
 if(!filterGraph_->isVisible())return;
 const auto*row=filterList_->currentItem();
 OBSSourceAutoRelease source=obs_get_source_by_uuid(target_.source.toUtf8().constData());
 filterGraph_->setChain(target_.source,heading_->text(),filterRows_,row?row->data(Qt::UserRole).toString():QString{},source?obs_source_get_output_flags(source)&(OBS_SOURCE_AUDIO|OBS_SOURCE_VIDEO):0);
}
void SourceInspectorDock::refreshNotes(){
 if(!notes_)return;
 const QSignalBlocker block(filterList_);
 const auto target=target_;
 OBSSourceAutoRelease source=obs_get_source_by_uuid(target.source.toUtf8().constData());
 const auto kind=source&&obs_source_get_type(source)==OBS_SOURCE_TYPE_SCENE?"scene":"source";
 auto update=[this](QToolButton *button,const QString &key){
  const auto note=notes_->get(key);const auto tip=note.isEmpty()?QString{}:noteTooltip(note);if(button->toolTip()!=tip)button->setToolTip(tip);if(button->isHidden()!=note.isEmpty())button->setVisible(!note.isEmpty());
 };
 update(sourceNote_,noteKey(kind,target.source));
 update(itemNote_,noteKey("item",target.source,target.scene,target.item));
 for(int i=0;i<filterList_->count();++i){
  auto *row=filterList_->item(i);
  const auto note=notes_->get(noteKey("filter",row->data(Qt::UserRole).toString(),target.source));
  if(row->data(NoteTextRole).toString()!=note)row->setData(NoteTextRole,note);
 }
}
void SourceInspectorDock::editSourceNote(bool item){
 if(!notes_||!currentTargetStillValid())return;
 const auto target=target_;const auto collection=noteCollection();
 OBSSourceAutoRelease source=obs_get_source_by_uuid(target.source.toUtf8().constData());
 if(!source||obs_source_removed(source))return;
 QuickFindEntry entry;entry.kind=obs_source_get_type(source)==OBS_SOURCE_TYPE_SCENE?QuickFindEntry::Scene:QuickFindEntry::Source;entry.id=target.source;
 const auto key=item?noteKey("item",target.source,target.scene,target.item):entryNoteKey(entry);
 const QPointer<SourceInspectorDock> self(this);
 editContextNote(this,notes_,key,utf(obs_source_get_name(source))+(item?" · Scene item":" · Shared source"),
  [self,collection,target,entry,item]{return self&&collection==noteCollection()&&(item?noteItemExists(target):noteEntryExists(entry));},
  [self]{if(self)self->refreshNotes();});
}
void SourceInspectorDock::editFilterNote(QListWidgetItem *row){
 if(!row||!notes_||!currentTargetStillValid())return;
 QuickFindEntry entry;entry.kind=QuickFindEntry::Filter;entry.id=row->data(Qt::UserRole).toString();entry.ownerId=target_.source;
 const auto collection=noteCollection();const QPointer<SourceInspectorDock> self(this);
 editContextNote(this,notes_,entryNoteKey(entry),row->text()+" · Filter",
  [self,collection,entry]{return self&&collection==noteCollection()&&noteEntryExists(entry);},
  [self]{if(self)self->refreshNotes();});
}
void SourceInspectorDock::updateUsage(){
 if(target_.source.isEmpty())return;
 const auto catalog=collectObsQuickFind();
 for(const auto &entry:catalog)if(entry.kind!=QuickFindEntry::Filter&&entry.id==target_.source){
  label(usage_,entry.location.isEmpty()?"No scene references found in the bounded catalog.":"Scene references (bounded): "+entry.location);return;
 }
 label(usage_,"Source not found in the current collection catalog.");
}
}
