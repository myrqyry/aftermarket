#include "augment.h"
#include "gradient.h"
#include <QApplication>
#include <QSlider>
#include <QDockWidget>
#include <QTabBar>
#include <QPainter>
#include <QMainWindow>
#include <QLabel>
#include <QProgressBar>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonArray>
#include <QThread>
#include <QElapsedTimer>
#include <QTimer>
#include <QVBoxLayout>
#include <iostream>
#define REQUIRE(x) do { if (!(x)) { std::cerr << "FAILED line " << __LINE__ << ": " << #x << '\n'; return 1; } } while(false)
static int colored(const QImage &im,QRect rect) {
    int n=0;for(int y=rect.top();y<=rect.bottom();++y)for(int x=rect.left();x<=rect.right();++x) {
        if(!im.rect().contains(x,y))continue;
        auto c=im.pixelColor(x,y); if(c.red()>170 && c.blue()>140 && c.green()<90)++n;
    }return n;
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);app.setStyle("Fusion");
    const QVector<QColor> palette{QColor("#31748f"),QColor("#c4a7e7"),QColor("#ebbcba")};
    for(const QString &pattern:QStringList{"drift","aurora","tide","bloom"}){
        REQUIRE(augment::GradientSpec::patterns().contains(pattern));
        augment::GradientSpec parsed;
        REQUIRE(augment::GradientSpec::parse(QJsonObject{{"pattern",pattern},{"period",60000}},parsed));
        REQUIRE(parsed.pattern==pattern&&parsed.period==60000);
        const auto a=augment::gradientPatternStops(palette,pattern,0.);
        const auto b=augment::gradientPatternStops(palette,pattern,.31);
        REQUIRE(a.size()>=25&&a.size()<=65&&a!=b);
        REQUIRE(a.first().first==0.&&a.last().first==1.);
        REQUIRE(a.first().second==a.last().second&&b.first().second==b.last().second);
        REQUIRE(a==augment::gradientPatternStops(palette,pattern,1.));
        REQUIRE(b==augment::gradientPatternStops(palette,pattern,1.31));
        const auto near=augment::gradientPatternStops(palette,pattern,.9999);
        for(int i=0;i<a.size();++i){
            auto c=a[i].second,d=near[i].second;
            REQUIRE(qAbs(c.red()-d.red())<=2&&qAbs(c.green()-d.green())<=2&&qAbs(c.blue()-d.blue())<=2);
        }
        auto uniform=augment::gradientPatternStops({QColor("#336699"),QColor("#336699")},pattern,.37);
        for(auto stop:uniform)REQUIRE(stop.second==QColor("#336699"));
    }
    augment::GradientSpec scaleSpec;
    REQUIRE(augment::GradientSpec::parse(QJsonObject{},scaleSpec)&&scaleSpec.scale==100);
    REQUIRE(augment::GradientSpec::parse(QJsonObject{{"scale",300}},scaleSpec)&&scaleSpec.scale==300);
    for(auto invalid:{QJsonValue(49),QJsonValue(401),QJsonValue(100.5),QJsonValue("200")})
        REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"scale",invalid}},scaleSpec));
    REQUIRE(augment::GradientSpec::parse(QJsonObject{},scaleSpec)&&scaleSpec.titlebarStrength==100&&scaleSpec.accentStrength==100);
    REQUIRE(augment::GradientSpec::parse(QJsonObject{{"titlebarStrength",175},{"accentStrength",45}},scaleSpec));
    REQUIRE(scaleSpec.titlebarStrength==175&&scaleSpec.accentStrength==45);
    REQUIRE(augment::GradientSpec::parse(QJsonObject{{"titlebarStrength",300}},scaleSpec)&&scaleSpec.titlebarStrength==300);
    for(const auto &key:QStringList{"titlebarStrength","accentStrength"})
        for(auto invalid:{QJsonValue(-1),QJsonValue(301),QJsonValue(20.5),QJsonValue("50")})
            REQUIRE(!augment::GradientSpec::parse(QJsonObject{{key,invalid}},scaleSpec));
    REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"accentStrength",101}},scaleSpec));
    for(const auto &pattern:QStringList{"orbit","nebula","vortex","ripple"}){
        REQUIRE(augment::GradientSpec::patterns().contains(pattern));
        REQUIRE(augment::isSpatialGradient(pattern));
        auto a=augment::gradientFieldImage(palette,pattern,0.);
        auto b=augment::gradientFieldImage(palette,pattern,.31);
        REQUIRE(!a.isNull()&&a.size()==b.size()&&a.width()<=128&&a.height()<=64&&a!=b);
        REQUIRE(a==augment::gradientFieldImage(palette,pattern,1.));
        REQUIRE(b==augment::gradientFieldImage(palette,pattern,1.31));
        auto near=augment::gradientFieldImage(palette,pattern,.9999);
        auto broad=augment::gradientFieldImage(palette,pattern,.31,300);
        REQUIRE(broad!=b&&broad==augment::gradientFieldImage(palette,pattern,1.31,300));
        REQUIRE(augment::gradientFieldImage(palette,pattern,.31,50)!=broad);
        REQUIRE(augment::gradientFieldImage(palette,pattern,.31,100)==b);
        REQUIRE(augment::spatialGradientBrush(palette,pattern,.31,QRectF(0,0,100,40),300).textureImage()!=augment::spatialGradientBrush(palette,pattern,.31,QRectF(0,0,100,40),100).textureImage());
        bool variesX=false,variesY=false;
        for(int y=0;y<a.height();++y)for(int x=0;x<a.width();++x){
            const auto c=a.pixelColor(x,y),d=near.pixelColor(x,y);
            REQUIRE(c.alpha()==255);
            REQUIRE(qAbs(c.red()-d.red())<=3&&qAbs(c.green()-d.green())<=3&&qAbs(c.blue()-d.blue())<=3);
            if(x) variesX|=a.pixel(x,y)!=a.pixel(x-1,y);
            if(y) variesY|=a.pixel(x,y)!=a.pixel(x,y-1);
        }
        REQUIRE(variesX&&variesY);
        auto uniform=augment::gradientFieldImage({QColor("#336699"),QColor("#336699")},pattern,.37);
        for(int y=0;y<uniform.height();++y)for(int x=0;x<uniform.width();++x)REQUIRE(uniform.pixelColor(x,y)==QColor("#336699"));
    }
    augment::GradientSpec parsed;REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"period",60001}},parsed));
    // Unknown keys used to be accepted without any effect. Dithering must be
    // a real optional, strictly typed gradient setting.
    REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"dither", "true"}},parsed));
    REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"dither", 1}},parsed));
    REQUIRE(augment::GradientSpec::parse(QJsonObject{},parsed)&&!parsed.dither);
    REQUIRE(augment::GradientSpec::parse(QJsonObject{{"dither",true}},parsed)&&parsed.dither);
    for(auto invalid:{QJsonValue(-1),QJsonValue(101),QJsonValue(50.5),QJsonValue("50"),QJsonValue(true)})
        REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"ditherStrength",invalid}},parsed));
    REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"ditherPattern","unknown"}},parsed));
    for(auto invalid:{QJsonValue(0),QJsonValue(33),QJsonValue(3.5),QJsonValue("8"),QJsonValue(true)})
        REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"ditherColorStep",invalid}},parsed));
    REQUIRE(augment::GradientSpec::parse(QJsonObject{{"ditherColorStep",16}},parsed));
    for(auto invalid:{QJsonValue(0),QJsonValue(17),QJsonValue(2.5),QJsonValue("4"),QJsonValue(true)})
        REQUIRE(!augment::GradientSpec::parse(QJsonObject{{"ditherPixelSize",invalid}},parsed));
    REQUIRE(augment::GradientSpec::parse(QJsonObject{{"ditherPixelSize",4}},parsed));
    REQUIRE(augment::GradientSpec::parse(QJsonObject{{"ditherStrength",50},{"ditherPattern","bayer4"}},parsed));
    // A one-code-value ramp should distribute fractional levels across
    // physical pixels rather than switch the whole column at once.
    QLinearGradient faint(0,0,64,0);faint.setColorAt(0,QColor(40,80,120));faint.setColorAt(1,QColor(41,81,121));
    const QRectF area(0,0,64,16);
    const auto dithered=augment::ditheredGradientBrush(QBrush(faint),area).textureImage();
    REQUIRE(dithered.size()==QSize(64,16));
    REQUIRE(dithered==augment::ditheredGradientBrush(QBrush(faint),area).textureImage());
    int mixed=0;
    for(int x=0;x<64;++x){
        int high=0;
        for(int y=0;y<16;++y){auto c=dithered.pixelColor(x,y);REQUIRE(c.red()==40||c.red()==41);high+=c.red()==41;REQUIRE(c.green()==c.red()+40&&c.blue()==c.red()+80);}
        mixed+=high>0&&high<16;

    }
    REQUIRE(mixed>32);
    // Ordered thresholds are balanced over a full 8x8 tile, not an
    // individual column. Verify local mean and exact quantization bounds.
    for(int x=0;x<64;x+=8){
        int high=0;for(int y=0;y<16;++y)for(int xx=x;xx<x+8;++xx)high+=dithered.pixelColor(xx,y).red()==41;
        REQUIRE(qAbs(high/128.-(x+4.)/64.)<.035);
    }
    REQUIRE(augment::GradientSpec::parse(QJsonObject{{"dither",true}},parsed)&&parsed.ditherStrength==100&&parsed.ditherPattern=="bayer8");
    REQUIRE(augment::ditheredGradientBrush(QBrush(faint),area,1.,0)==QBrush(faint));
    auto countMixed=[](const QImage &image){int mixed=0;for(int x=0;x<image.width();++x){int n=0;for(int y=0;y<image.height();++y)n+=image.pixelColor(x,y).red()==41;mixed+=n>0&&n<image.height();}return mixed;};
    const auto reduced=augment::ditheredGradientBrush(QBrush(faint),area,1.,35,"bayer8").textureImage();
    REQUIRE(reduced!=dithered&&countMixed(reduced)<countMixed(dithered)&&countMixed(reduced)>0);
    QVector<QImage> patterns;
    for(const auto &mode:augment::GradientSpec::ditherPatterns()){
        const auto result=augment::ditheredGradientBrush(QBrush(faint),area,1.,100,mode).textureImage();
        REQUIRE(result==augment::ditheredGradientBrush(QBrush(faint),area,1.,100,mode).textureImage());
        REQUIRE(!patterns.contains(result));patterns.append(result);
        const auto flat=augment::ditheredGradientBrush(QBrush(QColor(40,80,120)),area,2.,100,mode).textureImage();
        for(int y=0;y<flat.height();++y)for(int x=0;x<flat.width();++x)REQUIRE(flat.pixelColor(x,y)==QColor(40,80,120));
        for(int y=0;y<result.height();++y)for(int x=0;x<result.width();++x){auto c=result.pixelColor(x,y);REQUIRE(c.red()==40||c.red()==41);REQUIRE(c.green()==c.red()+40&&c.blue()==c.red()+80);}
    }
    // A constant half-code level isolates the threshold cells from gradient
    // variation. At DPR 2, a 4px cell must still be exactly 4 physical pixels.
    const QBrush fractional(QColor::fromRgbF(40.5/255.,80.5/255.,120.5/255.));
    for(const auto &mode:augment::GradientSpec::ditherPatterns()){
        const auto fine=augment::ditheredGradientBrush(fractional,area,2.,100,mode,1).textureImage();
        const auto coarse=augment::ditheredGradientBrush(fractional,area,2.,100,mode,4).textureImage();
        REQUIRE(fine.size()==QSize(128,32)&&coarse.size()==fine.size()&&fine!=coarse);
        int low=0,high=0;
        for(int y=0;y<coarse.height();++y)for(int x=0;x<coarse.width();++x){
            const auto c=coarse.pixelColor(x,y);REQUIRE(c==fine.pixelColor(x/4,y/4));
            REQUIRE(c.red()==40||c.red()==41);low+=c.red()==40;high+=c.red()==41;
        }
        REQUIRE(low>0&&high>0);
        REQUIRE(augment::ditheredGradientBrush(QBrush(faint),area,2.,0,mode,16)==QBrush(faint));
    }
    // Deliberate quantization must yield visible adjacent color levels,
    // not merely enlarged 1-code rounding thresholds. Flat midpoint input
    // also isolates the pattern from the underlying gradient slope.
    const QBrush midpoint(QColor(88,88,88));
    for(const auto &mode:augment::GradientSpec::ditherPatterns()){
        auto retro=augment::ditheredGradientBrush(midpoint,area,1.,100,mode,2,16).textureImage();
        int dark=0,light=0;
        for(int y=0;y<retro.height();++y)for(int x=0;x<retro.width();++x){auto c=retro.pixelColor(x,y);REQUIRE(c==QColor(80,80,80)||c==QColor(96,96,96));dark+=c.red()==80;light+=c.red()==96;}
        REQUIRE(dark>0&&light>0);REQUIRE(qAbs(light/double(dark+light)-.5)<.15);
        REQUIRE(retro==augment::ditheredGradientBrush(midpoint,area,1.,100,mode,2,16).textureImage());
    }
    auto endpoints=augment::ditheredGradientBrush(QBrush(QColor(255,0,255)),area,1.,100,"bayer8",1,32).textureImage();
    for(int y=0;y<endpoints.height();++y)for(int x=0;x<endpoints.width();++x)REQUIRE(endpoints.pixelColor(x,y)==QColor(255,0,255));
    auto solid=augment::ditheredGradientBrush(QBrush(QColor(40,80,120)),area,2.).textureImage();
    REQUIRE(solid.size()==QSize(128,32));
    for(int y=0;y<solid.height();++y)for(int x=0;x<solid.width();++x)REQUIRE(solid.pixelColor(x,y)==QColor(40,80,120));
    const auto field=augment::spatialGradientBrush({QColor(40,80,120),QColor(41,81,121)},"nebula",.3,area,100,true);
    REQUIRE(field.textureImage().format()==QImage::Format_RGBX64);
    const auto fieldDither=augment::ditheredGradientBrush(field,area).textureImage();
    int low=0,high=0;
    for(int y=0;y<fieldDither.height();++y)for(int x=0;x<fieldDither.width();++x){auto c=fieldDither.pixelColor(x,y);REQUIRE(c.red()==40||c.red()==41);low+=c.red()==40;high+=c.red()==41;}
    REQUIRE(low>100&&high>100);
    QTemporaryDir tmp;auto path=tmp.filePath("rules.json");
    QFile f(path);REQUIRE(f.open(QIODevice::WriteOnly));f.write(R"({"enabled":true,"motion":true,"rules":[]})");f.close();
    augment::Controller controller(path);
    QWidget host;auto *layout=new QVBoxLayout(&host);
    auto *slider=new QSlider(Qt::Horizontal,&host);slider->setRange(0,100);slider->setValue(40);layout->addWidget(slider);
    auto *progress=new QProgressBar(&host);progress->setTextVisible(false);progress->setRange(0,100);progress->setValue(40);layout->addWidget(progress);
    auto *vertical=new QSlider(Qt::Vertical,&host);vertical->setRange(0,100);vertical->setValue(55);layout->addWidget(vertical);
    host.resize(360,300);host.show();app.processEvents();
    auto wait=[&](int ms){QElapsedTimer t;t.start();while(t.elapsed()<ms){app.processEvents();QThread::msleep(4);}app.processEvents();};
    REQUIRE(!slider->findChild<QWidget*>("aftermarket-gradient"));
    QJsonObject spec{{"enabled",true},{"period",1000},{"colors",QJsonArray{"#ff00ff","#d000bb","#ff00ff"}}};
    REQUIRE(controller.setGradientSettings(spec));
    wait(60);
    auto *overlay=slider->findChild<QWidget*>("aftermarket-gradient");
    REQUIRE(overlay && overlay->isVisible() && overlay->testAttribute(Qt::WA_TransparentForMouseEvents));
    auto fill=augment::gradientFill(slider);REQUIRE(fill.isValid() && fill.width()<slider->width()/2);
    auto im=slider->grab().toImage();REQUIRE(colored(im,fill)>10);
    REQUIRE(colored(im,QRect(slider->width()*3/4,0,slider->width()/4,slider->height()))==0);
    auto before=progress->grab().toImage();wait(160);auto after=progress->grab().toImage();REQUIRE(before!=after);
    REQUIRE(colored(after,augment::gradientFill(progress))>10);
    REQUIRE(augment::gradientFill(vertical).center().y()>vertical->height()/2);
    slider->setValue(80);wait(40);REQUIRE(augment::gradientFill(slider).width()>fill.width());
    slider->setInvertedAppearance(true);slider->setValue(25);wait(40);
    REQUIRE(augment::gradientFill(slider).center().x()>slider->width()/2);
    slider->setValue(0);wait(40);REQUIRE(!augment::gradientFill(slider).isValid() && !overlay->isVisible());
    progress->setRange(0,0);wait(60);REQUIRE(!augment::gradientFill(progress).isValid());
    progress->setRange(0,100);progress->setValue(60);
    slider->setValue(50);wait(60);
    REQUIRE(controller.setMotionEnabled(false));wait(60);
    before=progress->grab().toImage();wait(160);REQUIRE(before==progress->grab().toImage());
    progress->setTextVisible(true);wait(40);
    REQUIRE(augment::gradientFill(progress).height()<=3);
    slider->setDisabled(true);wait(40);REQUIRE(!overlay->isVisible());
    REQUIRE(!controller.setGradientSettings(QJsonObject{{"enabled",true},{"period",0}}));
    REQUIRE(controller.gradientSettings().value("period").toInt()==1000);
    slider->setEnabled(true);slider->setInvertedAppearance(false);slider->setValue(50);
    slider->setStyleSheet("QSlider::groove:horizontal { background:#29233a; height:14px; border-radius:7px; } QSlider::sub-page:horizontal { background:#31748f; } QSlider::handle:horizontal { background:white; width:14px; height:14px; margin:0px; border-radius:7px; }");
    wait(60);
    const auto styledFill=augment::gradientFill(slider);
    std::cout<<"Stylesheet fill "<<styledFill.width()<<"x"<<styledFill.height()<<" @ "<<styledFill.x()<<","<<styledFill.y()<<"\n";
    REQUIRE(styledFill.isValid() && styledFill.height()==14);
    REQUIRE(colored(slider->grab().toImage(),styledFill)>10);
    // Match Colorway: a round white handle on a cyan native filled page.
    slider->setStyleSheet("QSlider::groove:horizontal { background:#29233a; height:14px; border-radius:7px; } QSlider::sub-page:horizontal { background:#00ffff; border-top-left-radius:7px; border-bottom-left-radius:7px; } QSlider::add-page:horizontal { background:#29233a; border-top-right-radius:7px; border-bottom-right-radius:7px; } QSlider::handle:horizontal { background:white; width:14px; height:14px; margin:0px; border-radius:7px; }");
    auto checkJoin=[&](QSlider *target,int value,bool reverse) {
        target->setValue(value);wait(40);
        QStyleOptionSlider opt;opt.initFrom(target);opt.orientation=target->orientation();
        const bool h=opt.orientation==Qt::Horizontal;
        if(h)opt.state|=QStyle::State_Horizontal;
        opt.minimum=target->minimum();opt.maximum=target->maximum();opt.sliderPosition=value;opt.sliderValue=value;
        opt.upsideDown=reverse;opt.direction=Qt::LeftToRight;opt.subControls=QStyle::SC_All;
        auto thumb=target->style()->subControlRect(QStyle::CC_Slider,&opt,QStyle::SC_SliderHandle,target);
        auto joined=target->grab().toImage();
        const auto filled=augment::gradientFill(target);
        auto zone=thumb.adjusted(h&&!reverse?-6:0,!h&&!reverse?-6:0,h&&reverse?6:0,!h&&reverse?6:0).intersected(filled);
        // Exclude the physical groove's outer cap, not the thumb's corners.
        if(h)zone=zone.intersected(target->rect().adjusted(7,1,-7,-1));
        else zone=zone.intersected(target->rect().adjusted(1,7,-1,-7));
        int cyan=0;
        for(int y=zone.top();y<=zone.bottom();++y)for(int x=zone.left();x<=zone.right();++x) {
            const auto c=joined.pixelColor(x,y);
            if(c.red()<80&&c.green()>170&&c.blue()>170)++cyan;
        }
        std::cout<<"Native cyan seam pixels ("<<value<<", "<<h<<", "<<reverse<<"): "<<cyan<<"\n";
        return cyan==0&&joined.pixelColor(thumb.center())==QColor(Qt::white);
    };
    for(int value:{5,50,95,100})REQUIRE(checkJoin(slider,value,false));
    slider->setInvertedAppearance(true);
    slider->setStyleSheet("QSlider::groove:horizontal { background:#29233a; height:14px; border-radius:7px; } QSlider::sub-page:horizontal { background:#29233a; } QSlider::add-page:horizontal { background:#00ffff; border-top-right-radius:7px; border-bottom-right-radius:7px; } QSlider::handle:horizontal { background:white; width:14px; height:14px; margin:0px; border-radius:7px; }");
    REQUIRE(checkJoin(slider,50,true));
    slider->setInvertedAppearance(false);slider->setLayoutDirection(Qt::RightToLeft);
    REQUIRE(checkJoin(slider,50,true));
    vertical->setStyleSheet("QSlider::groove:vertical { background:#29233a; width:14px; border-radius:7px; } QSlider::sub-page:vertical { background:#29233a; } QSlider::add-page:vertical { background:#00ffff; border-bottom-left-radius:7px; border-bottom-right-radius:7px; } QSlider::handle:vertical { background:white; width:14px; height:14px; margin:0px; border-radius:7px; }");
    REQUIRE(checkJoin(vertical,55,true));
    QMainWindow main;main.setCentralWidget(new QLabel("Preview"));
    auto *dock=new QDockWidget("Sources",&main);dock->setWidget(new QLabel("Native sources"));
    main.addDockWidget(Qt::LeftDockWidgetArea,dock);main.resize(600,360);main.show();wait(60);
    const auto title=dock->windowTitle();auto *native=dock->widget();
    REQUIRE(controller.setMotionEnabled(true));
    spec["titlebars"]=true;spec["sliders"]=true;spec["progress"]=true;
    spec["colors"]=QJsonArray{"#ff00ff","#4820c0","#ff00ff"};
    for(const auto &pattern:augment::GradientSpec::patterns()){
        spec["pattern"]=pattern;
        REQUIRE(controller.setGradientSettings(spec));wait(60);
        auto *stripe=dock->findChild<QWidget*>("aftermarket-title-gradient");
        REQUIRE(stripe&&stripe->isVisible()&&stripe->height()<=3);
        REQUIRE(stripe->geometry().bottom()<native->geometry().top());
        REQUIRE(stripe->testAttribute(Qt::WA_TransparentForMouseEvents)&&stripe->focusPolicy()==Qt::NoFocus);
        const auto a=stripe->grab().toImage(),b=progress->grab().toImage();
        const bool animated=pattern!="static";
        bool stripeChanged=false,progressChanged=false;
        // Bounce/breathe can revisit the same pixels at symmetric phases.
        // Sample several points rather than requiring two arbitrary phases
        // to differ. Static must remain identical throughout.
        for(int sample=0;sample<6;++sample){
            wait(117);
            stripeChanged|=a!=stripe->grab().toImage();
            progressChanged|=b!=progress->grab().toImage();
            if(animated&&stripeChanged&&progressChanged)break;
        }
        if(stripeChanged!=animated||progressChanged!=animated)
            std::cerr<<"Pattern "<<pattern.toStdString()<<" title changed="<<stripeChanged<<" progress changed="<<progressChanged<<'\n';
        REQUIRE(stripeChanged==animated);
        REQUIRE(progressChanged==animated);
        REQUIRE(dock->windowTitle()==title&&dock->widget()==native&&dock->titleBarWidget()==nullptr);
    }
    auto invalid=spec;invalid["pattern"]="unknown";
    REQUIRE(!controller.setGradientSettings(invalid));
    spec["pattern"]="flow";REQUIRE(controller.setGradientSettings(spec));wait(60);
    auto *stripe=dock->findChild<QWidget*>("aftermarket-title-gradient");
    REQUIRE(controller.setMotionEnabled(false));wait(60);
    auto still=stripe->grab().toImage();wait(150);REQUIRE(still==stripe->grab().toImage());
    for(const auto &pattern:QStringList{"flow","nebula"}){
        spec["pattern"]=pattern;spec["scale"]=100;REQUIRE(controller.setGradientSettings(spec));wait(60);
        auto narrow=stripe->grab().toImage();
        spec["scale"]=300;REQUIRE(controller.setGradientSettings(spec));wait(60);
        REQUIRE(narrow!=stripe->grab().toImage());auto broad=stripe->grab().toImage();wait(100);
        REQUIRE(broad==stripe->grab().toImage());
    }
    dock->setFloating(true);wait(60);REQUIRE(!stripe->isVisible());
    dock->setFloating(false);wait(60);REQUIRE(stripe->isVisible());
    spec["titlebars"]=false;REQUIRE(controller.setGradientSettings(spec));wait(40);
    REQUIRE(!dock->findChild<QWidget*>("aftermarket-title-gradient"));
    dock->setMinimumWidth(250);
    dock->setStyleSheet("QDockWidget::title { background: #282828; color: #eeeeee; padding: 4px; }");
    wait(40);
    const auto plain=dock->grab().toImage();
    spec["titlebarFill"]=true;spec["pattern"]="static";
    REQUIRE(controller.setGradientSettings(spec));wait(60);
    auto *header=dock->findChild<QWidget*>("aftermarket-title-gradient");
    REQUIRE(header&&header->isVisible()&&header->height()>10);
    REQUIRE(header->geometry().bottom()<native->geometry().top());
    auto decorated=dock->grab().toImage();
    int changed=0,ink=0,damaged=0;
    for(int y=0;y<native->geometry().top();++y)for(int x=0;x<dock->width();++x){
        const auto p=plain.pixelColor(x,y),q=decorated.pixelColor(x,y);
        if(p!=q)++changed;
        if(y>=1&&y<native->geometry().top()-2&&x<100&&p!=QColor("#282828")){++ink;if(p!=q)++damaged;}
    }
    std::cerr<<"header changed="<<changed<<" ink="<<ink<<" damaged="<<damaged<<" body top="<<native->geometry().top()<<" layer="<<header->geometry().x()<<","<<header->geometry().y()<<","<<header->width()<<","<<header->height()<<"\n";
    REQUIRE(changed>100&&ink>5&&damaged>0);
    auto difference=[](const QImage &a,const QImage &b,QRect region){
        qint64 sum=0;
        for(int y=region.top();y<=region.bottom();++y)for(int x=region.left();x<=region.right();++x){
            const auto p=a.pixelColor(x,y),q=b.pixelColor(x,y);
            sum+=qAbs(p.red()-q.red())+qAbs(p.green()-q.green())+qAbs(p.blue()-q.blue());
        }
        return sum;
    };
    const QRect headerArea(0,0,dock->width(),native->geometry().top());
    const auto defaultDelta=difference(plain,decorated,headerArea);
    const auto defaultSlider=slider->grab().toImage();
    const auto defaultProgress=progress->grab().toImage();
    spec["dither"]=true;REQUIRE(controller.setGradientSettings(spec));wait(60);
    const auto ditherHeader=dock->grab().toImage();
    REQUIRE(ditherHeader!=decorated&&slider->grab().toImage()!=defaultSlider&&progress->grab().toImage()!=defaultProgress);
    wait(100);REQUIRE(ditherHeader==dock->grab().toImage());
    REQUIRE(difference(ditherHeader,decorated,QRect(0,native->geometry().top(),dock->width(),dock->height()-native->geometry().top()))==0);
    spec["ditherColorStep"]=1;REQUIRE(controller.setGradientSettings(spec));wait(60);
    const auto subtleDither=dock->grab().toImage();
    spec["ditherColorStep"]=24;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(difference(dock->grab().toImage(),decorated,headerArea)>3*difference(subtleDither,decorated,headerArea));
    spec["ditherColorStep"]=8;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(dock->grab().toImage()==ditherHeader);
    spec["ditherPattern"]="noise";REQUIRE(controller.setGradientSettings(spec));wait(60);
    const auto noiseHeader=dock->grab().toImage();REQUIRE(noiseHeader!=ditherHeader);
    wait(100);REQUIRE(noiseHeader==dock->grab().toImage());
    spec["ditherPixelSize"]=4;REQUIRE(controller.setGradientSettings(spec));wait(60);
    const auto coarseHeader=dock->grab().toImage();REQUIRE(coarseHeader!=noiseHeader);
    spec["ditherStrength"]=35;REQUIRE(controller.setGradientSettings(spec));wait(60);REQUIRE(dock->grab().toImage()!=coarseHeader);
    spec["ditherStrength"]=0;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(dock->grab().toImage()==decorated&&slider->grab().toImage()==defaultSlider&&progress->grab().toImage()==defaultProgress);
    spec["dither"]=false;REQUIRE(controller.setGradientSettings(spec));wait(60);
    spec.remove("ditherStrength");spec.remove("ditherPattern");spec.remove("ditherPixelSize");spec.remove("ditherColorStep");
    REQUIRE(dock->grab().toImage()==decorated&&slider->grab().toImage()==defaultSlider&&progress->grab().toImage()==defaultProgress);

    spec["titlebarStrength"]=0;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(difference(plain,dock->grab().toImage(),headerArea)==0);
    REQUIRE(slider->grab().toImage()==defaultSlider);
    spec["titlebarStrength"]=50;REQUIRE(controller.setGradientSettings(spec));wait(60);
    const auto subtleDelta=difference(plain,dock->grab().toImage(),headerArea);
    REQUIRE(subtleDelta>0&&subtleDelta<defaultDelta);
    spec["titlebarStrength"]=200;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(difference(plain,dock->grab().toImage(),headerArea)>defaultDelta);
    const auto strongHeader=dock->grab().toImage();
    // The title's solid pixels must retain readable ink, while its
    // antialiasing blends into the new surface rather than the old one.
    const auto inkColor=dock->property("aftermarket-title-ink").value<QColor>();
    REQUIRE(inkColor.isValid());
    // Qt can resolve the native title ink from its palette rather than
    // the QSS declaration. Measure actual rendered coverage, not a guessed
    // exact RGB triplet (subpixel antialiasing also prevents exact matches).
    int core=0,covered=0;
    for(int y=header->geometry().top();y<=header->geometry().bottom();++y)
        for(int x=header->geometry().left();x<100;++x){
            const auto original=plain.pixelColor(x,y);
            if(qMax(original.red(),qMax(original.green(),original.blue()))>24)continue;
            ++core;
            const auto c=strongHeader.pixelColor(x,y);
            const auto distance=qAbs(c.red()-inkColor.red())+qAbs(c.green()-inkColor.green())+qAbs(c.blue()-inkColor.blue());
            if(distance<160)++covered;
        }
    std::cerr<<"native title core="<<core<<" recomposited="<<covered<<"\n";
    REQUIRE(core>5&&covered*2>=core);
    // Boost is pigment intensity, not opacity clamped at the old maximum.
    spec["colors"]=QJsonArray{"#557090","#806090"};
    REQUIRE(controller.setGradientSettings(spec));wait(60);
    const auto muted200=dock->grab().toImage();const auto slider200=slider->grab().toImage();
    spec["titlebarStrength"]=300;REQUIRE(controller.setGradientSettings(spec));wait(60);
    const auto boosted300=dock->grab().toImage();
    REQUIRE(boosted300!=muted200&&slider->grab().toImage()==slider200);
    const QRect sample(header->geometry().right()-75,header->geometry().top()+4,40,header->height()-8);
    auto chroma=[&](const QImage &im){qint64 sum=0;for(int y=sample.top();y<=sample.bottom();++y)for(int x=sample.left();x<=sample.right();++x){auto c=im.pixelColor(x,y);sum+=qMax(c.red(),qMax(c.green(),c.blue()))-qMin(c.red(),qMin(c.green(),c.blue()));}return sum;};
    REQUIRE(chroma(boosted300)>chroma(muted200));
    spec["titlebarStrength"]=200;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(dock->grab().toImage()==muted200);
    spec["colors"]=QJsonArray{"#ff00ff","#4820c0","#ff00ff"};REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(dock->grab().toImage()==strongHeader);
    spec["accentStrength"]=0;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(!slider->findChild<QWidget*>("aftermarket-gradient")||!slider->findChild<QWidget*>("aftermarket-gradient")->isVisible());
    REQUIRE(dock->grab().toImage()==strongHeader);
    spec["accentStrength"]=50;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(slider->grab().toImage()!=defaultSlider);
    REQUIRE(dock->grab().toImage()==strongHeader);
    spec["titlebarStrength"]=100;spec["accentStrength"]=100;REQUIRE(controller.setGradientSettings(spec));wait(60);
    REQUIRE(dock->grab().toImage()==decorated);
    REQUIRE(slider->grab().toImage()==defaultSlider);
    header=dock->findChild<QWidget*>("aftermarket-title-gradient");
    REQUIRE(header&&header->isVisible());
    REQUIRE(dock->widget()==native&&dock->windowTitle()==title&&!dock->titleBarWidget());
    dock->setFloating(true);wait(60);REQUIRE(!header->isVisible());
    dock->setFloating(false);wait(60);REQUIRE(header->isVisible());
    spec["pattern"]="nebula";REQUIRE(controller.setGradientSettings(spec));wait(60);
    const auto spatial=dock->grab().toImage();REQUIRE(spatial!=decorated);
    REQUIRE(dock->property("aftermarket-title-ink").value<QColor>().isValid());
    spec["titlebarFill"]=false;REQUIRE(controller.setGradientSettings(spec));wait(40);
    REQUIRE(!dock->findChild<QWidget*>("aftermarket-title-gradient"));
    // A title-tab strip shares the same gradient controller and clock.
    QTabBar tabHeader(&main);tabHeader.addTab("Sources");tabHeader.addTab("Scenes");
    QPixmap tabGlyph(14,14);tabGlyph.fill(Qt::transparent);
    {QPainter p(&tabGlyph);p.fillRect(3,3,8,8,Qt::white);}
    tabHeader.setIconSize(QSize(14,14));
    tabHeader.setTabIcon(0,QIcon(tabGlyph));
    tabHeader.setStyleSheet("QTabBar::tab { background:#282828; color:#ffffff; padding:4px 12px; border-radius:8px; }");
    tabHeader.resize(240,32);tabHeader.move(280,0);tabHeader.show();wait(40);
    auto nativeTabs=tabHeader.grab().toImage();
    tabHeader.setProperty("aftermarket-title-tabs",true);
    spec["titlebars"]=true;spec["pattern"]="static";
    REQUIRE(controller.setGradientSettings(spec));wait(50);
    auto *tabStripe=tabHeader.findChild<QWidget*>("aftermarket-title-gradient");
    REQUIRE(!tabStripe);
    REQUIRE(tabHeader.grab().toImage()==nativeTabs);
    spec["titlebarFill"]=true;REQUIRE(controller.setGradientSettings(spec));wait(50);
    tabStripe=tabHeader.findChild<QWidget*>("aftermarket-title-gradient");
    REQUIRE(tabStripe&&tabStripe->geometry()==tabHeader.rect()&&tabStripe->testAttribute(Qt::WA_TransparentForMouseEvents));
    const auto tintedTabs=tabHeader.grab().toImage();
    REQUIRE(tintedTabs.copy(tabHeader.tabRect(1))==nativeTabs.copy(tabHeader.tabRect(1)));

    // Gradient fill cannot square off the native rounded tab corners.
    for(int i=0;i<tabHeader.count();++i){
        const auto r=tabHeader.tabRect(i);
        REQUIRE(tintedTabs.pixelColor(r.topLeft())==nativeTabs.pixelColor(r.topLeft()));
        REQUIRE(tintedTabs.pixelColor(r.bottomRight())==nativeTabs.pixelColor(r.bottomRight()));
    }

    int tabChanged=0,tabInk=0,tabDamaged=0;
    for(int y=0;y<nativeTabs.height();++y)for(int x=0;x<nativeTabs.width();++x){
        auto before=nativeTabs.pixelColor(x,y),after=tintedTabs.pixelColor(x,y);
        if(before!=after)++tabChanged;
        if((tabHeader.tabRect(0).contains(x,y)||tabHeader.tabRect(1).contains(x,y))&&
           before.red()>200&&before.green()>200&&before.blue()>200){++tabInk;if(before!=after)++tabDamaged;}
    }
    std::cerr<<"tab changed="<<tabChanged<<" ink="<<tabInk<<" damaged="<<tabDamaged<<"\n";
    REQUIRE(tabChanged>100&&tabInk>5);
    REQUIRE(tabHeader.property("aftermarket-title-ink").value<QColor>().isValid());
    const auto originalTabMask=tabStripe->grab().toImage();
    tabHeader.setTabText(0,"Changed");
    wait(40);
    REQUIRE(tabStripe->grab().toImage()!=originalTabMask);
    tabHeader.setCurrentIndex(1);wait(40);
    REQUIRE(tabStripe->isVisible()&&tabHeader.currentIndex()==1);
    tabHeader.setProperty("aftermarket-title-tabs",false);wait(40);
    REQUIRE(!tabHeader.findChild<QWidget*>("aftermarket-title-gradient"));
    REQUIRE(controller.setGradientSettings(QJsonObject{{"enabled",false}}));wait(40);
    REQUIRE(!slider->findChild<QWidget*>("aftermarket-gradient"));
    REQUIRE(!progress->findChild<QWidget*>("aftermarket-gradient"));
    std::cout<<"gradient pixels, fill boundaries, native position, visibility and reduced motion passed\n";
}
