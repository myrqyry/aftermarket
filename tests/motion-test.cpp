#include "augment.h"
#include "motion.h"
#include "dock-header-button.h"
#include <QApplication>
#include <QMenu>
#include <QTemporaryDir>
#include <QFile>
#include <QElapsedTimer>
#include <QTimer>
#include <QEventLoop>
#include <QThread>
#include <QImage>
#include <QJsonObject>
#include <iostream>
#define REQUIRE(x) do { if (!(x)) { std::cerr << "FAILED line " << __LINE__ << ": " << #x << '\n'; return 1; } } while(false)
int main(int argc,char **argv) {
 QApplication app(argc,argv);
 app.setStyle("Fusion");
 REQUIRE(augment::shapeRadius(QRectF(0,0,24,18))==8.);
 REQUIRE(augment::shapeRadius(QRectF(0,0,10,6))==3.);
 REQUIRE(augment::shapeRadius(QRectF())==0.);
 // Raised faces have a small contact-shadow shoulder, while pressed
 // faces remain inset. Test actual raster output on both palette tones.
 for(const auto surface:{QColor("#242932"),QColor("#eee5da")}){
    auto render=[&](bool pressed,qreal dpr){
        QImage im(QSize(qRound(48*dpr),qRound(48*dpr)),QImage::Format_ARGB32_Premultiplied);
        im.setDevicePixelRatio(dpr);im.fill(Qt::transparent);
        {QPainter p(&im);p.setRenderHint(QPainter::Antialiasing);
         augment::paintSoftSurface(p,QRectF(12,12,24,24),surface,pressed,5);}
        return im;
    };
    for(qreal dpr:{1.,2.}){
        auto raised=render(false,dpr),pressed=render(true,dpr);
        auto alpha=[&](const QImage &im,int x,int y){return im.pixelColor(qRound(x*dpr),qRound(y*dpr)).alpha();};
        REQUIRE(alpha(raised,24,36)>0&&alpha(raised,24,11)>0);
        REQUIRE(alpha(pressed,24,36)==0&&alpha(pressed,24,11)==0);
        REQUIRE(alpha(raised,24,39)==0&&alpha(raised,24,8)==0);
        REQUIRE(alpha(raised,24,24)==255&&alpha(pressed,24,24)==255);
        REQUIRE(raised!=pressed);
    }
 }
 // Like the RikkaHub inset rim, the pressed shadow must leave the
 // central bed untouched, including on wide and circular controls.
 for(const auto surface:{QColor("#242932"),QColor("#eee5da")}){
    for(const auto face:{QRectF(12,12,24,24),QRectF(12,12,56,18)}){
        for(qreal radius:{-1.,5.}){
            QImage im(84,48,QImage::Format_ARGB32_Premultiplied);
            im.fill(Qt::transparent);
            {QPainter p(&im);p.setRenderHint(QPainter::Antialiasing);
             augment::paintSoftSurface(p,face,surface,true,radius);}
            auto center=face.center().toPoint();
            REQUIRE(im.pixelColor(center)==surface);
            REQUIRE(im.pixelColor(center+QPoint(2,0))==surface);
            const auto top=im.pixelColor(center.x(),int(face.top()+1));
            const auto bottom=im.pixelColor(center.x(),int(face.bottom()-2));
            REQUIRE(top.lightnessF()<surface.lightnessF());
            REQUIRE(bottom.lightnessF()>surface.lightnessF());
            REQUIRE(im.pixelColor(center.x(),int(face.top()-1)).alpha()==0);
        }
    }
 }
 // On a theme with colliding roles, the real painted pointer and
 // inactive scale still need to separate from their material surface.
 auto contrast=[](QColor a,QColor b){
    auto luminance=[](QColor c){
        auto linear=[](double v){return v<=.04045?v/12.92:std::pow((v+.055)/1.055,2.4);};
        return .2126*linear(c.redF())+.7152*linear(c.greenF())+.0722*linear(c.blueF());
    };
    auto x=luminance(a),y=luminance(b);
    return (qMax(x,y)+.05)/(qMin(x,y)+.05);
 };
 // Saturated blue needs contrast repair without drifting toward violet.
 // Independent OKLab hue calculation; compare the actual 8-bit ink.
 auto hue=[](QColor c){
    auto linear=[](double v){return v<=.04045?v/12.92:std::pow((v+.055)/1.055,2.4);};
    const double r=linear(c.redF()),g=linear(c.greenF()),b=linear(c.blueF());
    const double l=std::cbrt(.4122214708*r+.5363325363*g+.0514459929*b);
    const double m=std::cbrt(.2119034982*r+.6806995451*g+.1073969566*b);
    const double z=std::cbrt(.0883024619*r+.2817188376*g+.6299787005*b);
    return std::atan2(.0259040371*l+.7827717662*m-.8086757660*z,
        1.9779984951*l-2.4285922050*m+.4505937099*z)*180./3.14159265358979323846;
 };
 const QColor blue("#0000ff"),gray("#303030");
 const auto repaired=augment::materialInk(blue,gray,4.5,true);
 REQUIRE(contrast(repaired,gray)>=4.5);
 REQUIRE(std::abs(std::remainder(hue(repaired)-hue(blue),360.))<2.);
 REQUIRE(augment::materialInk(QColor("#ffddaa"),gray,4.5,true)==QColor("#ffddaa"));
 for(auto bg:{QColor("#18181a"),QColor("#777777"),QColor("#eeeeee")})
    for(auto seed:{QColor("#ff0044"),QColor("#00ff44"),QColor("#0000ff"),bg})
        REQUIRE(contrast(augment::materialInk(seed,bg,4.5,true),bg)>=4.5);
 app.setStyleSheet("/* colorway-soft-touch-v1: material */");
 for(const auto surface:{QColor("#242932"),QColor("#eee5da")}){
    QPalette collision;
    for(auto role:{QPalette::Window,QPalette::Button,QPalette::ButtonText,QPalette::Mid,QPalette::Highlight,QPalette::Link})
        collision.setColor(role,surface);
    QImage image(80,80,QImage::Format_ARGB32_Premultiplied);
    image.fill(surface);
    {QPainter p(&image);p.setRenderHint(QPainter::Antialiasing);
     augment::paintRotaryFace(p,QRectF(10,10,60,60),QRectF(22,22,36,36),collision,QPalette::Active,
        QBrush(surface),180,-270,180,-90,0,1.,false,true);}
    REQUIRE(contrast(image.pixelColor(49,39),surface)>=3.);
    REQUIRE(contrast(image.pixelColor(69,39),surface)>=1.5);
    REQUIRE(contrast(image.pixelColor(39,10),surface)>=3.);
 }
 // Strong, identical native Mid/Highlight roles must not erase
 // the boundary between the unfilled scale and the current value.
 for(const auto surface:{QColor("#242932"),QColor("#eee5da")}){
    const auto ink=surface.lightnessF()<.5?QColor(Qt::white):QColor(Qt::black);
    QPalette palette;
    palette.setColor(QPalette::Window,surface);palette.setColor(QPalette::Button,surface);
    palette.setColor(QPalette::Mid,ink);palette.setColor(QPalette::Highlight,ink);
    QImage image(80,80,QImage::Format_ARGB32_Premultiplied);image.fill(surface);
    {QPainter p(&image);p.setRenderHint(QPainter::Antialiasing);
     augment::paintRotaryFace(p,QRectF(10,10,60,60),QRectF(22,22,36,36),palette,QPalette::Active,
        QBrush(ink),180,-270,180,-90,0,1.,false,false);}
    REQUIRE(contrast(image.pixelColor(69,39),surface)>=1.5);
    REQUIRE(contrast(image.pixelColor(39,10),image.pixelColor(69,39))>=1.75);
 }
 app.setStyleSheet(QString());
 QWidget panel;QWidget transparent(&panel);
 auto panelPalette=panel.palette();
 panelPalette.setColor(QPalette::Window,QColor("#faf4ed"));panelPalette.setColor(QPalette::Button,QColor("#f2e9e1"));
 panel.setPalette(panelPalette);
 auto clearPalette=panelPalette;clearPalette.setColor(QPalette::Window,Qt::transparent);clearPalette.setColor(QPalette::Button,Qt::transparent);
 transparent.setPalette(clearPalette);
 REQUIRE(augment::materialSurface(&transparent,QPalette::Active)==augment::materialSurface(&panel,QPalette::Active));
 clearPalette.setColor(QPalette::Window,Qt::black);clearPalette.setColor(QPalette::Button,Qt::black);
 transparent.setPalette(clearPalette);
 REQUIRE(augment::materialSurface(&transparent,QPalette::Active)==QColor(Qt::black));
 augment::MotionTrack track;
 track.reset(0);
 track.retarget(1, 0, 200);
 const auto mid=track.value(70);
 REQUIRE(mid>0 && mid<1);
 track.retarget(0,70,200);
 REQUIRE(qAbs(track.value(70)-mid)<0.0001);
 REQUIRE(track.value(140)<mid && track.value(300)==0 && !track.running(300));
 augment::MotionFrameBudget budget;
 int updates=0;
 for(int t=1;t<=210;++t)if(budget.advance(t,210))++updates;
 REQUIRE(updates==6);
 augment::MotionFrameBudget skipped;
 REQUIRE(skipped.advance(100,210));
 REQUIRE(!skipped.advance(101,210));
 REQUIRE(skipped.advance(210,210));
 REQUIRE(!skipped.advance(210,210));
 // Fast layout animation retains the usual Qt ~60 Hz cadence, while
 // still rejecting duplicate/retired ticks and accepting its endpoint.
 augment::MotionFrameBudget fast{16};
 int fastUpdates=0;
 for(int t=0;t<=160;++t)if(fast.advance(t,160))++fastUpdates;
 REQUIRE(fastUpdates==10&&fast.progress(160)==1.);
 REQUIRE(!fast.advance(140,160)&&!fast.advance(160,160));
 fast.reset();
 REQUIRE(fast.advance(16,160)&&fast.progress(160)==.1);
 augment::MotionFrameBudget instant{16};
 REQUIRE(instant.advance(0,0)&&instant.progress(0)==1.);
 REQUIRE(!instant.advance(0,0));

 bool allowed=false;
 augment::DockHeaderButton header(augment::DockHeaderGlyph::Knobs);
 header.setMotionProvider([&]{return allowed;});
 header.show();app.processEvents();
 auto *feedback=header.findChild<QTimer*>("aftermarket-feedback-clock");
 REQUIRE(feedback&&!feedback->isActive());
 allowed=true;header.setChecked(true);
 REQUIRE(feedback->isActive());
 QEventLoop feedbackLoop;QTimer::singleShot(200,&feedbackLoop,&QEventLoop::quit);feedbackLoop.exec();
 REQUIRE(!feedback->isActive());
 header.setChecked(false);REQUIRE(feedback->isActive());
 header.hide();REQUIRE(!feedback->isActive());
 header.show();app.processEvents();allowed=false;
 header.setChecked(false);REQUIRE(!feedback->isActive());
 const auto standard=header.grab().toImage();
 const auto originalSize=header.size();
 app.setStyleSheet("/* colorway-soft-touch-v1: material */");app.processEvents();
 const auto raised=header.grab().toImage();
 REQUIRE(raised!=standard&&header.size()==originalSize&&!header.isChecked());
 header.setDown(true);app.processEvents();const auto recessed=header.grab().toImage();
 REQUIRE(recessed!=raised&&!header.isChecked()&&!feedback->isActive());
 header.setDown(false);header.setChecked(true);app.processEvents();
 REQUIRE(header.grab().toImage()!=recessed&&header.size()==originalSize);
 header.setChecked(false);app.setStyleSheet(QString());app.processEvents();
 REQUIRE(header.grab().toImage()==standard);

 // The generic dock overflow can be rebound to a mixer-owned popup.
 QWidget overflowHost;overflowHost.resize(400,200);
 augment::DockHeaderButton overflow(augment::DockHeaderGlyph::More,&overflowHost);
 overflow.move(320,150);overflow.setFocusPolicy(Qt::NoFocus);
 QMenu original,replacement;
 original.addAction("Original");replacement.addAction("Mixer options");
 overflow.setMenu(&original);overflow.setDockHoverReveal(true);
 overflowHost.show();overflow.show();app.processEvents();overflow.clearFocus();
 overflow.setAttribute(Qt::WA_UnderMouse,false);
 const auto hidden=overflow.grab().toImage();
 overflow.setHeaderHovered(true);REQUIRE(overflow.grab().toImage()!=hidden);
 overflow.setHeaderHovered(false);REQUIRE(overflow.grab().toImage()==hidden);
 overflow.setMenu(&replacement);overflow.setDockHoverReveal(true);
 // Isolate signal rebinding from platform-dependent popup focus. Actual
 // popup visibility and pointer behavior are checked by the OBS probe.
 QMetaObject::invokeMethod(&replacement,"aboutToShow",Qt::DirectConnection);
 REQUIRE(overflow.grab().toImage()!=hidden);
 QMetaObject::invokeMethod(&replacement,"aboutToHide",Qt::DirectConnection);
 REQUIRE(overflow.grab().toImage()==hidden);
 QMetaObject::invokeMethod(&original,"aboutToShow",Qt::DirectConnection);
 REQUIRE(overflow.grab().toImage()==hidden);
 QMetaObject::invokeMethod(&original,"aboutToHide",Qt::DirectConnection);
 overflow.hide();
 QTemporaryDir temp;
 auto path=temp.filePath("rules.json");
 QFile f(path);REQUIRE(f.open(QIODevice::WriteOnly));
 f.write(R"({"enabled":true,"motion":true,"rules":[{"text":"Filters","icon":"sliders","color":"#ff00ff","animation":{"preset":"pop","duration":400}}]})");f.close();
 augment::Controller controller(path);
 QMenu menu;auto *a=menu.addAction("Filters");bool triggered=false;
 QObject::connect(a,&QAction::triggered,[&]{triggered=true;});
 auto wait=[&](int ms){QElapsedTimer t;t.start();while(t.elapsed()<ms){app.processEvents();QThread::msleep(4);}app.processEvents();};
 menu.popup(QPoint(40,40));app.processEvents();
 auto *overlay=menu.findChild<QWidget*>("aftermarket-overlay");
 REQUIRE(overlay && overlay->isVisible());
 auto *clock=overlay->findChild<QTimer*>("augment-motion-clock");
 REQUIRE(clock && clock->isActive());
 auto early=menu.grab().toImage();
 wait(470);
 auto settled=menu.grab().toImage();
 REQUIRE(early!=settled && !clock->isActive());
 menu.setActiveAction(a);wait(150);
 REQUIRE(clock->isActive());
 auto hovered=menu.grab().toImage();
 wait(450);
 REQUIRE(!clock->isActive() && hovered!=settled);
 menu.setActiveAction(nullptr);wait(50);
 menu.hide(); REQUIRE(!clock->isActive() && a->icon().isNull());
 REQUIRE(controller.setMotionEnabled(false));
 REQUIRE(!controller.cachedMotionEnabled());
 menu.popup(QPoint(40,40));app.processEvents();
 REQUIRE(!clock->isActive());
 a->trigger();REQUIRE(triggered);
 menu.hide();
 REQUIRE(controller.setMotionEnabled(true));
 REQUIRE(controller.cachedMotionEnabled());
 augment::MotionSpec spec;
 for(const auto *preset:{"fade","lift"}) {
     REQUIRE(augment::MotionSpec::parse(QJsonObject{{"preset",preset},{"duration",180}},spec));
     REQUIRE(spec.preset==preset&&spec.duration==180);
     REQUIRE(controller.saveRule(QJsonObject{{"text","Filters"},{"icon","sliders"},{"color","#ff00ff"},{"animation",QJsonObject{{"preset",preset},{"duration",180}}}}));
     menu.popup(QPoint(40,40));app.processEvents();
     REQUIRE(clock->isActive());
     const auto beginning=menu.grab().toImage();
     wait(250);REQUIRE(!clock->isActive()&&beginning!=menu.grab().toImage());
     menu.hide();
 }
 menu.popup(QPoint(40,40));app.processEvents();
 REQUIRE(clock->isActive());
 REQUIRE(controller.setMotionEnabled(false));REQUIRE(!clock->isActive());menu.hide();
 REQUIRE(controller.setMotionEnabled(true));
 // All ordinary native action rows get paint-only motion, even with no
 // custom icon rule. No entrance timer runs until an action is highlighted.
 QMenu plain;auto *first=plain.addAction("Ordinary action");auto *second=plain.addAction("Other action");
 plain.popup(QPoint(40,40));app.processEvents();
 auto *plainOverlay=plain.findChild<QWidget*>("aftermarket-overlay");
 REQUIRE(plainOverlay&&plainOverlay->isVisible());
 auto *plainClock=plainOverlay->findChild<QTimer*>("augment-motion-clock");REQUIRE(plainClock&&!plainClock->isActive());
 plain.setActiveAction(first);app.processEvents();REQUIRE(plainClock->isActive());
 auto entering=plain.grab().toImage();wait(220);REQUIRE(!plainClock->isActive()&&entering!=plain.grab().toImage());
 plain.setActiveAction(second);app.processEvents();REQUIRE(plainClock->isActive());
 plain.hide();REQUIRE(!plainClock->isActive()&&first->icon().isNull()&&second->icon().isNull());
 overflow.show();overflow.setAttribute(Qt::WA_UnderMouse,false);overflow.setMotionProvider([]{return true;});
 overflow.setHeaderHovered(true);auto *revealClock=overflow.findChild<QTimer*>("aftermarket-feedback-clock");
 REQUIRE(revealClock&&revealClock->isActive());const auto revealing=overflow.grab().toImage();
 wait(200);REQUIRE(!revealClock->isActive()&&revealing!=overflow.grab().toImage());overflow.hide();
 auto broken=QJsonObject{{"text","Filters"},{"icon","sliders"},{"animation",QJsonObject{{"preset","spin"},{"duration",-1}}}};
 REQUIRE(!controller.saveRule(broken));
 std::cout<<"motion retarget, rendered frames, idle clock, reduced motion, native action passed\n";
}
