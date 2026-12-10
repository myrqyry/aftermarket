#include "spatial-tools.h"
#include <QApplication>
#include <QMouseEvent>
#include <QToolButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QTemporaryDir>
#include <QSettings>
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
 QTemporaryDir temp;
 REQUIRE(temp.isValid());
 const auto path=temp.filePath("drawing.ini");
 bool allowed=true;
 QVector<augment::SpatialMark> aired;
 bool airing=false;
 augment::SpatialTools tools(bar,preview,[&]{return allowed?QSize(1920,1080):QSize{};},true,
     [&](const QVector<augment::SpatialMark>& marks,QSize,bool enabled){aired=marks;airing=enabled;return true;},
     [](QPointF,std::function<void(QColor)> complete){complete(QColor("#123456"));},path);
 auto *region=bar->findChild<QToolButton*>("aftermarket-spatial-region");
 auto *edit=bar->findChild<QToolButton*>("aftermarket-spatial-edit");
 auto *arrow=bar->findChild<QToolButton*>("aftermarket-spatial-arrow");
 auto *undo=bar->findChild<QToolButton*>("aftermarket-spatial-undo");
 REQUIRE(region&&edit&&arrow&&undo&&edit->isChecked());
 app.processEvents();
 auto *draw=bar->findChild<QToolButton*>("aftermarket-spatial-draw");
 auto *status=bar->findChild<QLabel*>("aftermarket-spatial-status");
 REQUIRE(draw&&draw->isVisible()&&!draw->isChecked()&&!region->isVisible()&&!airing&&!tools.expanded());
 draw->click();app.processEvents();
 REQUIRE(draw->isChecked()&&region->isVisible()&&tools.expanded()&&status&&status->text()=="PRIVATE");
 REQUIRE(QSettings(path,QSettings::IniFormat).value("drawing/expanded").toBool());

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
 pick->click();mouse(preview,QEvent::MouseButtonPress,z);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(tools.color()==QColor("#123456")&&tools.marks().size()==1);
 const QSize beforeLive=preview->size();
 live->click();app.processEvents();REQUIRE(live->isChecked()&&airing&&aired.isEmpty()&&draw->text()=="Draw"&&preview->size()==beforeLive);
 arrow->click();mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(tools.liveMarks().size()==1&&aired.size()==1&&aired.first().color==QColor("#123456"));
 draw->click();app.processEvents();
 REQUIRE(!tools.expanded()&&edit->isChecked()&&!arrow->isVisible()&&airing&&aired.size()==1&&draw->text().contains("LIVE ON"));
 const auto collapsedRect=augment::spatialCanvas(QSize(1920,1080),preview->size(),1);
 mouse(preview,QEvent::MouseButtonPress,collapsedRect.center());mouse(preview,QEvent::MouseButtonRelease,collapsedRect.center());
 REQUIRE(preview->presses==2&&preview->releases==2&&tools.liveMarks().size()==1);
 draw->click();app.processEvents();
 REQUIRE(tools.expanded()&&live->isChecked()&&airing);
 REQUIRE(studio->text()=="Private");

 REQUIRE(tools.marks().size()==1);
 studio->click();REQUIRE(studio->isChecked()&&aired.size()==1&&airing);
 air->click();REQUIRE(!airing&&tools.liveMarks().size()==1);
 air->click();REQUIRE(airing&&aired.size()==1);
 arrow->click();
 mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(tools.marks().size()==2);
 undo->click(); REQUIRE(tools.marks().size()==1);
 tools.reset(); REQUIRE(tools.marks().isEmpty()&&tools.liveMarks().isEmpty()&&!airing&&edit->isChecked());
 region->click();mouse(preview,QEvent::MouseButtonPress,a);
 allowed=false;mouse(preview,QEvent::MouseMove,z);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(tools.marks().isEmpty()&&preview->releases==2);
 edit->click();mouse(preview,QEvent::MouseButtonPress,a);mouse(preview,QEvent::MouseButtonRelease,z);
 REQUIRE(preview->presses==3&&preview->releases==3);
 std::cout<<"Private spatial mode ownership, normalized geometry, undo and invalidation passed\n";
}
