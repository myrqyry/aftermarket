#include "command-center.h"
#include "popup-placement.h"
#include "shared-qt/popup-geometry.hpp"
#include <QApplication>
#include <QMainWindow>
#include <QMenuBar>
#include <QMenu>
#include <QLineEdit>
#include <QListWidget>
#include <QDialog>
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QLabel>
#include <QKeyEvent>
#include <QInputMethodEvent>
#include <QTimer>
#include <QScreen>
#include <QEventLoop>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<"\n";return 1;}}while(0)
static void settle(){QEventLoop loop;QTimer::singleShot(80,&loop,&QEventLoop::quit);loop.exec();}
int main(int argc,char **argv){
 QApplication app(argc,argv);
 // User's stacked-screen arrangement and a negative-origin screen: the
 // caller selects the anchor monitor, never the popup's proposed corner.
 for(const QRect work:{QRect(905,2160,1920,1080),QRect(-1920,-1080,1920,1080)}){
  const QRect edge(work.right()-100,work.bottom()-40,80,20);
  const auto above=augment::anchoredPopup(edge,QSize(560,360),work);
  CHECK(work.contains(above)&&above.bottom()<edge.top());
  const QRect top(work.left()+20,work.top()+20,80,20);
  const auto below=augment::anchoredPopup(top,QSize(560,360),work);
  CHECK(work.contains(below)&&below.top()>top.bottom());
  CHECK(work.contains(augment::anchoredPopup(top,QSize(3000,2000),work)));
 }

 // Shared geometry is independent of screen origin and QWidget lifetime.
 using namespace loam::qt;
 const QRect tiny(-50,20,3,2);
 CHECK(fitPopupSize(QSize(380,400),tiny,8)==QSize(1,1));
 CHECK(fitPopupSize(QSize(380,400),QRect(),8).isEmpty());
 CHECK(fitPopupSize(QSize(0,0),tiny,8)==QSize(1,1));
 CHECK(preferPositiveSide(100,200,100));
 CHECK(!preferPositiveSide(99,100,100));
 CHECK(preferPositiveSide(60,60,100));
 CHECK(!preferPositiveSide(59,60,100));
 CHECK(clampPopupOrigin(QPoint(-100,100),QSize(20,20),tiny)==tiny.topLeft());
 const QRect exact(-300,100,200,100);
 const QRect exactAnchor(-250,110,30,20);
 const auto belowExact=augment::anchoredPopup(exactAnchor,QSize(40,66),exact,4);
 CHECK(exact.contains(belowExact)&&belowExact.top()==exactAnchor.bottom()+5);
 CHECK(augment::anchoredPopup(exactAnchor,QSize(40,66),QRect())==QRect(exactAnchor.bottomLeft(),QSize(40,66)));

 QMainWindow main;main.menuBar()->addMenu("File");main.menuBar()->addMenu("Edit");
 // Exercise the supported launcher geometry independently of default font DPI.
 // The launcher deliberately hides below a 20px menu bar.
 main.menuBar()->setMinimumHeight(24);
 auto *corner=new QLabel("Action strip");corner->setFixedWidth(180);main.menuBar()->setCornerWidget(corner);
 main.resize(1000,500);main.show();settle();
 int searches=0,commands=0,runs=0,inspections=0;QString invoked;
 augment::CommandCenter center(&main,[&]{++searches;return QList<augment::QuickFindEntry>{
  {augment::QuickFindEntry::Source,"mic-id",{},"Microphone","audio"},
  {augment::QuickFindEntry::Filter,"f-id","mic-id","Noise suppression","filter"}
 };},[&](const auto &entry){invoked=entry.id;++runs;return true;},
 [&]{++commands;return QList<augment::CommandChoice>{{"workspace","Workspace","Aftermarket",false},{"record","Start recording","OBS hotkey",true}};},
 [&](const QString &id){invoked=id;++runs;return true;},{},
 [&](const auto &entry){invoked=entry.id;++inspections;return true;});
 settle();
 auto *field=main.findChild<QLineEdit*>("aftermarket-command-center");CHECK(field&&field->isVisible());
 CHECK(field->geometry().left()>main.menuBar()->actionGeometry(main.menuBar()->actions().last()).right());
 CHECK(field->geometry().right()<corner->geometry().left());
 // Theme fixture intentionally makes read-only fields muted and ordinary
 // fields tall. The launcher is interactive, not a disabled display.
 app.setStyleSheet("QLineEdit { color:#ffeedd; background:#654321; min-height:32px; border:2px solid #abcdef; padding:4px; margin:1px; } QLineEdit:read-only { background:#112233; color:#334455; }");
 settle();
 CHECK(field->isVisible()&&main.menuBar()->rect().contains(field->geometry()));
 auto image=field->grab().toImage();
 CHECK(image.pixelColor(8,field->height()/2)==QColor("#654321"));
 app.setStyleSheet("QLineEdit { background:#176a52; color:#ffffff; min-height:32px; }");
 settle();
 CHECK(field->grab().toImage().pixelColor(8,field->height()/2)==QColor("#176a52"));
 app.setStyleSheet({});settle();
 CHECK(searches==0&&commands==0);
 center.open();settle();
 auto *initialPopup=main.findChild<QDialog*>("aftermarket-command-popup");
 CHECK(initialPopup&&initialPopup->findChild<QListWidget*>()->count()==2&&searches==0&&commands==0);
 initialPopup->reject();
 const QRect work=main.screen()->availableGeometry();
 main.move(work.left()+10,work.bottom()-130);settle();
 center.open();settle();
 const QRect anchor(field->mapToGlobal(QPoint()),field->size());
 CHECK(work.contains(initialPopup->geometry())&&initialPopup->geometry().bottom()<anchor.top());
 initialPopup->reject();main.move(work.left()+20,work.top()+20);settle();
 // Qt can send empty input-method updates while restoring focus or
 // updating the input cursor's global geometry after a window move.
 field->setFocus();settle();
 main.move(main.pos()+QPoint(20,30));
 QInputMethodEvent update;
 QApplication::sendEvent(field,&update);
 settle();CHECK(!initialPopup->isVisible());
 QInputMethodEvent preedit("a",{});
 QApplication::sendEvent(field,&preedit);
 settle();CHECK(!initialPopup->isVisible());
 QInputMethodEvent commit;
 commit.setCommitString("@mic");
 QApplication::sendEvent(field,&commit);
 settle();CHECK(initialPopup->isVisible()&&initialPopup->findChild<QLineEdit*>()->text()=="@mic");
 initialPopup->reject();searches=0;

 center.open("@mic");settle();
 auto *popup=main.findChild<QDialog*>("aftermarket-command-popup");
 auto *input=popup?popup->findChild<QLineEdit*>():nullptr;
 auto *list=popup?popup->findChild<QListWidget*>():nullptr;
 CHECK(popup&&popup->isVisible()&&input&&list&&list->count()==1&&searches==1&&runs==0);
 input->setText("@noise");CHECK(list->count()==1&&searches==1);
 QMetaObject::invokeMethod(input,"returnPressed");settle();
 CHECK(invoked=="f-id"&&runs==1&&!popup->isVisible());
 center.open("@noise");settle();
 QKeyEvent inspect(QEvent::KeyPress,Qt::Key_Return,Qt::ShiftModifier);
 QApplication::sendEvent(input,&inspect);settle();
 CHECK(inspections==1&&invoked=="f-id"&&runs==1&&!popup->isVisible());
 center.open("@mic");settle();
 auto *inspectButton=popup->findChild<QPushButton*>("aftermarket-command-inspect-keys");CHECK(inspectButton&&inspectButton->isEnabled());
 inspectButton->click();settle();CHECK(inspections==2&&invoked=="mic-id");
 center.open("@mic");settle();
 QKeyEvent staleInspect(QEvent::KeyPress,Qt::Key_Return,Qt::ShiftModifier);
 QApplication::sendEvent(input,&staleInspect);
 center.invalidateCollection();
 settle();CHECK(inspections==2&&!popup->isVisible());
 center.open("@mic");settle();
 const int staleRuns=runs;const QString staleInvoked=invoked;
 QMetaObject::invokeMethod(input,"returnPressed");
 center.invalidateCollection();
 settle();CHECK(runs==staleRuns&&invoked==staleInvoked);

 center.open("o");settle();
 CHECK(list->count()==6&&list->item(0)->text()=="Sources, Scenes & Filters"&&!(list->item(0)->flags()&Qt::ItemIsEnabled));
 CHECK(list->item(1)->text().contains("Microphone")&&list->item(3)->text()=="Commands & Hotkeys"&&
       !(list->item(3)->flags()&Qt::ItemIsEnabled)&&list->item(4)->text().contains("Workspace")&&inspectButton->isVisible());
 center.open("workspace");settle();
 CHECK(list->count()==2&&list->item(0)->text()=="Commands & Hotkeys"&&list->item(1)->text().contains("Workspace")&&!inspectButton->isVisible());
 QKeyEvent tab(QEvent::KeyPress,Qt::Key_Tab,Qt::NoModifier);
 QApplication::sendEvent(input,&tab);settle();
 CHECK(input->text()=="/workspace"&&list->count()==1&&commands==2&&runs==1);
 input->setText("workspace");QMetaObject::invokeMethod(input,"returnPressed");settle();
 CHECK(runs==2&&invoked=="workspace");
 center.open("/workspace");settle();CHECK(list->count()==1&&commands==3&&!inspectButton->isVisible());
 QMetaObject::invokeMethod(input,"returnPressed");settle();CHECK(invoked=="workspace"&&runs==3);
 center.open("/record");settle();CHECK(list->count()==1);
 QMetaObject::invokeMethod(input,"returnPressed");settle();CHECK(runs==3);
 auto *confirm=main.findChild<QMessageBox*>("aftermarket-command-confirm");CHECK(confirm&&confirm->isVisible());
 confirm->button(QMessageBox::No)->click();settle();CHECK(runs==3);
 center.open("/record");settle();QMetaObject::invokeMethod(input,"returnPressed");settle();
 confirm=main.findChild<QMessageBox*>("aftermarket-command-confirm");CHECK(confirm);
 confirm->button(QMessageBox::Yes)->click();settle();CHECK(runs==4&&invoked=="record");
 center.open("/missing");settle();CHECK(list->count()==1&&!(list->item(0)->flags()&Qt::ItemIsEnabled)&&list->item(0)->text().contains("No matching commands"));
 QMetaObject::invokeMethod(input,"returnPressed");settle();CHECK(runs==4);
 popup->reject();main.resize(300,500);settle();CHECK(!field->isVisible());
 center.open("/workspace");settle();CHECK(popup->isVisible()&&list->count()==1);popup->reject();
 main.resize(1000,500);settle();CHECK(field->isVisible());
 main.menuBar()->setFixedHeight(18);settle();CHECK(!field->isVisible());
 main.menuBar()->setFixedHeight(24);settle();CHECK(field->isVisible());
 center.open("/workspace");settle();
 const int staleCommandRuns=runs;const QString staleCommandInvoked=invoked;
 QMetaObject::invokeMethod(input,"returnPressed");
 center.invalidateCollection();
 settle();CHECK(runs==staleCommandRuns&&invoked==staleCommandInvoked);
 center.detach();CHECK(!main.findChild<QLineEdit*>("aftermarket-command-center")&&main.menuBar()->cornerWidget()==corner);
 return 0;
}
