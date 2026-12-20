#include "spatial-tools.h"
#include <QApplication>
#include <QMouseEvent>
#include <QToolButton>
#include <QVBoxLayout>
#include <QLabel>
#include <iostream>
#define REQUIRE(x) do {if(!(x)){std::cerr<<"FAILED "<<__LINE__<<": "<<#x<<"\n";return 1;}}while(false)
class Preview : public QWidget {
public:
 int presses=0,moves=0,releases=0;
 void mousePressEvent(QMouseEvent*)override{++presses;}
 void mouseMoveEvent(QMouseEvent*)override{++moves;}
 void mouseReleaseEvent(QMouseEvent*)override{++releases;}
};
static void mouse(QWidget *w,QEvent::Type t,QPointF p){
 QMouseEvent e(t,p,w->mapToGlobal(p.toPoint()),t==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,t==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
 QApplication::sendEvent(w,&e);
}
int main(int argc,char **argv){
 QApplication app(argc,argv);
 QWidget host;auto *l=new QVBoxLayout(&host);
 auto *bar=new QWidget(&host);auto *b=new QHBoxLayout(bar);l->addWidget(bar);
 auto *preview=new Preview; l->addWidget(preview,1);host.resize(640,440);host.show();host.activateWindow();app.processEvents();
 bool allowed=true;
 QVector<augment::SpatialMark> aired;
 bool airing=false;
 augment::SpatialTools tools(bar,preview,[&]{return allowed?QSize(1920,1080):QSize{};},true,
     [&](const QVector<augment::SpatialMark>& marks,QSize,bool enabled){aired=marks;airing=enabled;return true;},
     [](QPointF,std::function<void(QColor)> complete){complete(QColor("#123456"));});
 auto *region=bar->findChild<QToolButton*>("aftermarket-spatial-region");
 auto *edit=bar->findChild<QToolButton*>("aftermarket-spatial-edit");
 auto *arrow=bar->findChild<QToolButton*>("aftermarket-spatial-arrow");
 auto *undo=bar->findChild<QToolButton*>("aftermarket-spatial-undo");
 REQUIRE(region&&edit&&arrow&&undo&&edit->isChecked());
 app.processEvents();
 auto *draw=bar->findChild<QToolButton*>("aftermarket-spatial-draw");
 auto *status=bar->findChild<QLabel*>("aftermarket-spatial-status");
 REQUIRE(!draw&&region->isVisible()&&!airing&&status&&status->text()=="PRIVATE");
 auto *rail=bar->findChild<QWidget*>("aftermarket-spatial-toolbar");
 REQUIRE(rail);
 const auto buttons=rail->findChildren<QToolButton*>(QString(),Qt::FindDirectChildrenOnly);
 REQUIRE(buttons.size()==11);
 for(const auto *id:{"edit","region","arrow","ink","eyedropper","undo","clear"}){
   auto *button=rail->findChild<QToolButton*>(QString("aftermarket-spatial-")+id);
   REQUIRE(button&&button->toolButtonStyle()==Qt::ToolButtonIconOnly&&!button->icon().isNull()&&
       button->text().isEmpty()&&!button->toolTip().isEmpty()&&!button->accessibleName().isEmpty());
 }
 const auto initialInk=edit->icon().pixmap(QSize(18,18)).toImage();
 auto changedPalette=edit->palette();changedPalette.setColor(QPalette::ButtonText,Qt::magenta);
 edit->setPalette(changedPalette);app.processEvents();
 REQUIRE(edit->icon().pixmap(QSize(18,18)).toImage()!=initialInk);

 const int center=edit->geometry().center().y();
 for(auto *button:buttons)
   REQUIRE(button->isVisible()&&button->width()>=(button->text().isEmpty()?button->iconSize().width():button->fontMetrics().horizontalAdvance(button->text()))+6&&qAbs(button->geometry().center().y()-center)<=1&&rail->rect().contains(button->geometry()));
 REQUIRE(qAbs(status->geometry().center().y()-center)<=1&&rail->rect().contains(status->geometry())&&status->width()>=status->fontMetrics().horizontalAdvance("PRIVATE · LIVE ON"));

 const auto rect=augment::spatialCanvas(QSize(1920,1080),preview->size(),1);
 REQUIRE(rect.isValid()&&rect.width()/rect.height()>1.77);
 QPointF a=rect.topLeft()+QPointF(20,20),z=rect.center();
 mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseMove,z);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(preview->presses==1&&preview->moves==1&&preview->releases==1);
 region->click();
 mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseMove,z);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(preview->presses==1&&preview->moves==1&&preview->releases==1);
 REQUIRE(tools.marks().size()==1&&tools.marks().first().points.last()==QPointF(.5,.5));
 auto *live=bar->findChild<QToolButton*>("aftermarket-spatial-live");
 auto *studio=bar->findChild<QToolButton*>("aftermarket-spatial-studio");
 auto *air=bar->findChild<QToolButton*>("aftermarket-spatial-air");
 auto *pick=bar->findChild<QToolButton*>("aftermarket-spatial-eyedropper");
 auto *color=bar->findChild<QToolButton*>("aftermarket-spatial-color");
 REQUIRE(live&&studio&&air&&pick&&color&&studio->isChecked()&&!airing&&aired.isEmpty());
 REQUIRE(!air->isEnabled()&&studio->geometry().right()+1==live->geometry().left());
 air->click();REQUIRE(!airing&&!air->isChecked());

 pick->click();mouse(preview,QEvent::MouseButtonPress,z);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(tools.color()==QColor("#123456")&&tools.marks().size()==1);
 const QSize beforeLive=preview->size();
 live->click();app.processEvents();
 REQUIRE(live->isChecked()&&!airing&&!air->isChecked()&&air->isEnabled()&&aired.isEmpty()&&preview->size()==beforeLive&&status->text()=="LIVE (OFF AIR)");
 arrow->click();mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(tools.liveMarks().size()==1&&!airing);
 air->click();app.processEvents();
 REQUIRE(airing&&air->isChecked()&&aired.size()==1&&aired.first().color==QColor("#123456"));
 edit->click();app.processEvents();
 REQUIRE(edit->isChecked()&&arrow->isVisible()&&airing&&aired.size()==1);
 mouse(preview,QEvent::MouseButtonPress,z);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(preview->presses==2&&preview->releases==2&&tools.liveMarks().size()==1);
 REQUIRE(live->isChecked()&&airing);
 REQUIRE(studio->text()=="Private");

 REQUIRE(tools.marks().size()==1);
 studio->click();REQUIRE(studio->isChecked()&&aired.size()==1&&airing&&!air->isEnabled()&&air->isChecked()&&status->text()=="PRIVATE · LIVE ON");
 air->click();REQUIRE(airing&&air->isChecked());
 live->click();REQUIRE(live->isChecked()&&air->isEnabled()&&air->isChecked());
 air->click();REQUIRE(!airing&&tools.liveMarks().size()==1);
 studio->click();REQUIRE(!air->isEnabled()&&!air->isChecked());
 live->click();REQUIRE(air->isEnabled()&&!air->isChecked()&&!airing);
 air->click();REQUIRE(airing&&aired.size()==1);
 studio->click();
 arrow->click();
 mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(tools.marks().size()==2);
 undo->click(); REQUIRE(tools.marks().size()==1);
 tools.reset(); REQUIRE(tools.marks().isEmpty()&&tools.liveMarks().isEmpty()&&!airing&&edit->isChecked());
 // Even an empty live layer must remember an explicit off state.
 live->click();
 REQUIRE(air->isEnabled()&&!air->isChecked()&&!airing&&status->text()=="LIVE (OFF AIR)"&&tools.liveMarks().isEmpty());
 air->click();REQUIRE(airing&&air->isChecked());
 air->click();studio->click();live->click();
 REQUIRE(air->isEnabled()&&!air->isChecked()&&!airing&&tools.liveMarks().isEmpty());
 tools.reset();REQUIRE(!air->isEnabled()&&!air->isChecked());

 region->click();mouse(preview,QEvent::MouseButtonPress,a);
 allowed=false;mouse(preview,QEvent::MouseMove,z);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(tools.marks().isEmpty()&&preview->releases==2);
 edit->click();mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(preview->presses==3&&preview->releases==3);
 allowed=true;
 region->click();mouse(preview,QEvent::MouseButtonPress,a);
 tools.reset();
 const int movesBefore=preview->moves;
 mouse(preview,QEvent::MouseMove,z);
 REQUIRE(preview->moves==movesBefore+1&&tools.marks().isEmpty());
 region->click();mouse(preview,QEvent::MouseButtonPress,a);
 QEvent ungrab(QEvent::UngrabMouse);QApplication::sendEvent(preview,&ungrab);
 edit->click();
 mouse(preview,QEvent::MouseMove,z);
 REQUIRE(preview->moves==movesBefore+2&&tools.marks().isEmpty());
 std::cout<<"Private spatial mode ownership, normalized geometry, undo and invalidation passed\n";
}
