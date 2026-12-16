#include "command-center.h"
#include "context-notes.h"
#include "popup-placement.h"
#include <QMainWindow>
#include <QMenuBar>
#include <QAction>
#include <QLineEdit>
#include <QListWidget>
#include <QDialog>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QScreen>
#include <QApplication>
#include <QClipboard>
#include <QInputMethodEvent>
#include <QSignalBlocker>
#include <QPushButton>
namespace augment {
CommandCenter::CommandCenter(QMainWindow *main,QuickFind::Provider sources,SourceRunner sourceRunner,Commands commands,Runner runner,SourceRunner noteRunner,SourceRunner inspectRunner)
 :main_(main),sourceProvider_(std::move(sources)),sourceRunner_(std::move(sourceRunner)),noteRunner_(std::move(noteRunner)),inspectRunner_(std::move(inspectRunner)),commandProvider_(std::move(commands)),runner_(std::move(runner)){
 if(!main)return;
 bar_=main->menuBar();
 if(bar_&&!bar_->isNativeMenuBar()){
 field_=new QLineEdit(bar_);field_->setObjectName("aftermarket-command-center");
 // This is an interactive launcher, not a read-only data display.
 // Use the host's enabled input face (including material state rules).
 // Only the compact geometry is local; never hardcode theme colors.
 field_->setStyleSheet("QLineEdit#aftermarket-command-center { min-height:0px; margin:0px; padding:0px 6px; }");
 field_->setContextMenuPolicy(Qt::NoContextMenu);field_->setAcceptDrops(false);
 field_->setPlaceholderText("Search or run a command…");
 field_->setAccessibleName("Aftermarket command center");
 field_->setToolTip("@ sources, scenes and filters · / commands and hotkeys");
 field_->installEventFilter(this);
 bar_->installEventFilter(this);
 }
 main_->installEventFilter(this);
 popup_=new QDialog(main,Qt::Popup|Qt::FramelessWindowHint);
 popup_->setObjectName("aftermarket-command-popup");popup_->setWindowModality(Qt::NonModal);
 auto *layout=new QVBoxLayout(popup_);
 input_=new QLineEdit(popup_);input_->setObjectName("aftermarket-command-input");
 input_->setPlaceholderText("@ Search sources · / Commands and hotkeys");
 input_->setClearButtonEnabled(true);layout->addWidget(input_);
 list_=new QListWidget(popup_);list_->setObjectName("aftermarket-command-results");layout->addWidget(list_,1);
 if(inspectRunner_){
  inspectButton_=new QPushButton("View source properties (read-only)",popup_);
  inspectButton_->setObjectName("aftermarket-command-inspect-keys");
  inspectButton_->setAutoDefault(false);
  inspectButton_->hide();
  layout->addWidget(inspectButton_);
  connect(inspectButton_,&QPushButton::clicked,this,[this]{inspectCurrent();});
  connect(list_,&QListWidget::currentRowChanged,this,[this](int){
   updateInspectButton();
  });
 }
 if(noteRunner_){
  attachNoteRows(list_,[this](QListWidgetItem *row){editNote(row);});
  list_->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(list_,&QListWidget::customContextMenuRequested,this,[this](const QPoint &p){editNote(list_->itemAt(p));});
 }
 auto *hint=new QLabel(noteRunner_?"↑ ↓ Select  ·  Enter Open  ·  Right-click Note  ·  Esc Close":"↑ ↓ Select  ·  Enter Open  ·  Esc Close",popup_);if(inspectRunner_)hint->setText(hint->text()+"  ·  Shift+Enter View properties");layout->addWidget(hint);
 input_->installEventFilter(this);list_->installEventFilter(this);
 connect(input_,&QLineEdit::textChanged,this,[this]{updateResults();});
 connect(input_,&QLineEdit::returnPressed,this,[this]{activate();});
 connect(list_,&QListWidget::itemActivated,this,[this]{activate();});
 scheduleLayout();
}
CommandCenter::~CommandCenter(){detach();}
void CommandCenter::detach(){
 if(confirm_)delete confirm_.data();
 if(popup_)delete popup_.data();
 if(field_)delete field_.data();
 if(bar_)bar_->removeEventFilter(this);
 if(main_)main_->removeEventFilter(this);
 bar_.clear();main_.clear();
}
void CommandCenter::scheduleLayout(){
 if(scheduled_)return;scheduled_=true;
 QTimer::singleShot(0,this,[this]{scheduled_=false;layoutField();});
}
void CommandCenter::layoutField(){
 if(!bar_||!field_)return;
 // Do not reserve space in the menu bar's native layout or claim its
 // corner widget. Only occupy the proven unused interval.
 int left=6,right=bar_->width()-6;
 for(auto *a:bar_->actions())if(a->isVisible())left=qMax(left,bar_->actionGeometry(a).right()+8);
 if(auto *corner=bar_->cornerWidget(Qt::TopLeftCorner);corner&&corner->isVisible())left=qMax(left,corner->geometry().right()+8);
 if(auto *corner=bar_->cornerWidget(Qt::TopRightCorner);corner&&corner->isVisible())right=qMin(right,corner->geometry().left()-8);
 if(right-left<180||bar_->height()<20||!bar_->isVisible()){
  field_->hide();if(popup_&&popup_->isVisible())popup_->hide();return;
 }
 const int width=qMin(420,right-left);
 const int x=qBound(left,(bar_->width()-width)/2,right-width);
 const int height=qMin(bar_->height()-4,qMax(field_->minimumSizeHint().height(),field_->fontMetrics().height()+4));
 if(height<field_->minimumHeight()||height<field_->fontMetrics().height()){
  field_->hide();return;
 }
 const QRect rect(x,(bar_->height()-height)/2,width,height);
 if(field_->geometry()!=rect)field_->setGeometry(rect);
 if(!field_->isVisible()){field_->show();field_->raise();}
}
void CommandCenter::open(const QString &initial){
 if(!main_||!popup_||confirm_)return;
 sourceLoaded_=commandsLoaded_=false;sources_.clear();commands_.clear();
 {const QSignalBlocker blocker(input_);input_->setText(initial);}
 updateResults();
 const int width=qMin(560,qMax(260,main_->width()-16));
 const auto *anchor=field_&&field_->isVisible()?static_cast<QWidget*>(field_):static_cast<QWidget*>(main_);
 const auto rect=field_&&field_->isVisible()?globalRect(anchor):QRect(main_->mapToGlobal(QPoint(main_->width()/2,36)),QSize(1,1));
 auto *screen=anchorScreen(anchor);
 if(screen)popup_->setGeometry(anchoredPopup(rect,QSize(width,360),screen->availableGeometry()));
 else {popup_->resize(width,360);popup_->move(rect.bottomLeft());}
 popup_->show();popup_->raise();input_->setFocus();input_->setCursorPosition(input_->text().size());
}
void CommandCenter::updateResults(){
 if(!list_||!input_)return;
 QString query=input_->text().trimmed();
 commandMode_=query.startsWith('/');
 commandSuggestion_=false;
 if(inspectButton_)inspectButton_->hide();
 if(query.isEmpty()){
  list_->clear();hits_.clear();commandHits_.clear();
  list_->addItem("@  Search sources, scenes and filters");
  list_->addItem("/  Commands and OBS hotkeys");
  list_->setCurrentRow(0);updateInspectButton();return;
 }
 if(query.startsWith('@')||commandMode_)query.remove(0,1);
 query=query.trimmed();list_->clear();hits_.clear();commandHits_.clear();
 if(commandMode_){
  if(!commandsLoaded_){commands_=commandProvider_?commandProvider_():QList<CommandChoice>{};commandsLoaded_=true;}
  const auto words=query.split(' ',Qt::SkipEmptyParts);
  for(const auto &entry:commands_){
   const QString search=entry.label+" "+entry.group;
   bool match=true;for(const auto &word:words)match&=search.contains(word,Qt::CaseInsensitive);
   if(!match)continue;
   commandHits_.append(entry);list_->addItem(entry.label+"  ·  "+entry.group);
   if(commandHits_.size()>=80)break;
  }
 }else{
  if(!sourceLoaded_){sources_=sourceProvider_?sourceProvider_():QList<QuickFindEntry>{};sourceLoaded_=true;}
  hits_=QuickFind::search(sources_,query);
  for(const auto &entry:hits_){
   const QString type=entry.kind==QuickFindEntry::Scene?"Scene":entry.kind==QuickFindEntry::Filter?"Filter":"Source";
   auto *row=new QListWidgetItem(entry.name+"  ·  "+type+(entry.location.isEmpty()?QString{}:"  ·  "+entry.location),list_);
   row->setData(NoteTextRole,entry.note);
  }
 }
 if(commandMode_&&commandHits_.isEmpty()){
  auto *row=new QListWidgetItem("No matching commands or hotkeys.",list_);
  row->setFlags(Qt::NoItemFlags);
 }else if(!commandMode_&&hits_.isEmpty()){
  if(!query.isEmpty()&&!input_->text().trimmed().startsWith('@')){
   commandSuggestion_=true;
   list_->addItem("No matching sources. Press Tab or Enter to search /"+query);
  }else{
   auto *row=new QListWidgetItem("No matching sources, scenes or filters.",list_);
   row->setFlags(Qt::NoItemFlags);
  }
 }
 if(list_->count()&&(list_->item(0)->flags()&Qt::ItemIsEnabled))list_->setCurrentRow(0);
 updateInspectButton();
}
void CommandCenter::updateInspectButton(){
 if(!inspectButton_)return;
 const bool available=!commandMode_&&list_&&list_->currentRow()>=0&&list_->currentRow()<hits_.size();
 inspectButton_->setEnabled(available);
 inspectButton_->setVisible(available);
}
bool CommandCenter::switchEmptySearchToCommands(){
 if(!commandSuggestion_||!input_)return false;
 const auto query=input_->text().trimmed();
 if(query.isEmpty()||query.startsWith('@')||query.startsWith('/'))return false;
 input_->setText("/"+query);input_->setFocus();return true;
}
void CommandCenter::editNote(QListWidgetItem *item){
 if(!item||!list_||!popup_||commandMode_||!noteRunner_)return;
 const int row=list_->row(item);if(row<0||row>=hits_.size())return;
 const auto entry=hits_[row];popup_->hide();
 const auto generation=collectionGeneration_;
 QTimer::singleShot(0,this,[this,entry,generation]{if(noteRunner_&&generation==collectionGeneration_)noteRunner_(entry);});
}
void CommandCenter::invalidateCollection(){
 ++collectionGeneration_;commandSuggestion_=false;
 if(popup_)popup_->hide();
 if(confirm_)confirm_->reject();
 sourceLoaded_=commandsLoaded_=false;sources_.clear();commands_.clear();hits_.clear();commandHits_.clear();
 if(list_)list_->clear();
}
void CommandCenter::inspectCurrent(){
 if(!inspectRunner_||!popup_||!popup_->isVisible()||commandMode_||!list_)return;
 const int row=list_->currentRow();if(row<0||row>=hits_.size())return;
 const auto entry=hits_[row];popup_->hide();
 const auto generation=collectionGeneration_;
 QTimer::singleShot(0,this,[this,entry,generation]{if(inspectRunner_&&generation==collectionGeneration_)inspectRunner_(entry);});
}
void CommandCenter::activate(){
 if(!list_||!popup_||!popup_->isVisible())return;
 const int row=list_->currentRow();
 if(row<0)return;
 if(switchEmptySearchToCommands())return;
 if(input_->text().trimmed().isEmpty()){
  input_->setText(row==0?"@":"/");input_->setFocus();return;
 }
 if(commandMode_){
  if(row>=commandHits_.size())return;
  const auto choice=commandHits_[row];popup_->hide();
  if(choice.confirm){
   const auto generation=collectionGeneration_;
   confirm_=new QMessageBox(QMessageBox::Question,"Run command?",choice.label+"\n"+choice.group,QMessageBox::Yes|QMessageBox::No,main_);
   confirm_->setTextFormat(Qt::PlainText);
   confirm_->setObjectName("aftermarket-command-confirm");confirm_->setDefaultButton(QMessageBox::No);
   confirm_->setAttribute(Qt::WA_DeleteOnClose);
   connect(confirm_,&QMessageBox::finished,this,[this,choice,generation](int result){
    confirm_.clear();
    if(result==QMessageBox::Yes)QTimer::singleShot(0,this,[this,choice,generation]{
     if(runner_&&generation==collectionGeneration_)runner_(choice.id);
    });
   });
   confirm_->open();
  }else{
   const auto generation=collectionGeneration_;
   QTimer::singleShot(0,this,[this,choice,generation]{if(runner_&&generation==collectionGeneration_)runner_(choice.id);});
  }
 }else{
  if(row>=hits_.size())return;
  const auto entry=hits_[row];popup_->hide();
  const auto generation=collectionGeneration_;
  QTimer::singleShot(0,this,[this,entry,generation]{if(sourceRunner_&&generation==collectionGeneration_)sourceRunner_(entry);});
 }
}
bool CommandCenter::eventFilter(QObject *object,QEvent *event){
 const auto type=event->type();
 if(object==bar_||object==main_){
  if(type==QEvent::Resize||type==QEvent::Show||type==QEvent::Hide||type==QEvent::LayoutRequest||
     type==QEvent::ActionAdded||type==QEvent::ActionRemoved||type==QEvent::ActionChanged||type==QEvent::ChildAdded||type==QEvent::ChildRemoved||
     type==QEvent::StyleChange||type==QEvent::PaletteChange||type==QEvent::FontChange||type==QEvent::ApplicationFontChange)scheduleLayout();
 }
 if(object==field_){
  if(type==QEvent::MouseButtonPress){open();return true;}
  if(type==QEvent::MouseButtonDblClick||type==QEvent::MouseButtonRelease||
     type==QEvent::ContextMenu||type==QEvent::Drop)return true;
  if(type==QEvent::InputMethod){
   auto *ime=static_cast<QInputMethodEvent*>(event);
   // Empty commits and preedit/cursor updates are generated by focus
   // restoration and window movement. They are not launcher activation.
   if(!ime->commitString().isEmpty())open(ime->commitString());
   return true;
  }
  if(type==QEvent::KeyPress){
   auto *key=static_cast<QKeyEvent*>(event);
   if(key->key()==Qt::Key_Tab||key->key()==Qt::Key_Backtab||key->key()==Qt::Key_Escape)
    return false;
   if(key->matches(QKeySequence::Paste)){open(QApplication::clipboard()->text());return true;}
   if(key->key()==Qt::Key_Return||key->key()==Qt::Key_Enter){open();return true;}
   if(!key->text().isEmpty()&&!(key->modifiers()&(Qt::ControlModifier|Qt::MetaModifier|Qt::AltModifier))){
    open(key->text());return true;
   }
   // All editing happens in the actual command popup.
   return true;
  }
 }
 if((object==input_||object==list_)&&type==QEvent::KeyPress){
  auto *key=static_cast<QKeyEvent*>(event);
  if(key->key()==Qt::Key_Escape){popup_->reject();return true;}
  if(key->key()==Qt::Key_Tab&&key->modifiers()==Qt::NoModifier&&switchEmptySearchToCommands())return true;
  if(inspectRunner_&&!commandMode_&&(key->modifiers()&Qt::ShiftModifier)&&
     (key->key()==Qt::Key_Return||key->key()==Qt::Key_Enter)){inspectCurrent();return true;}
  if(key->key()==Qt::Key_Down||key->key()==Qt::Key_Up){
   if(list_->count())list_->setCurrentRow(qBound(0,list_->currentRow()+(key->key()==Qt::Key_Down?1:-1),list_->count()-1));
   return true;
  }
 }
 return QObject::eventFilter(object,event);
}
}
