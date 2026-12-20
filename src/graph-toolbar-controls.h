#pragma once
#include <QPushButton>
#include <QToolButton>
#include <QMenu>
#include <QAction>
#include <QApplication>
#include <QStyle>
#include <QStyleOptionButton>
#include <QImage>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QScrollBar>
#include <QResizeEvent>
#include <QTimer>
#include <QEvent>
#include <QFontMetrics>
#include <QString>
#include <algorithm>

namespace augment {
// Use native assets whenever a matching OBS action exists. The graph-only
// glyphs are deliberately separate: OBS has no fit-node, minimap or graph
// arrangement icons. Paint them at device resolution using the button ink.
inline QIcon graphGlyph(const QWidget *w,const QString &id,const QColor &ink){
    QIcon result;
    for(qreal dpr:{1.,2.,w->devicePixelRatioF()})for(auto mode:{QIcon::Normal,QIcon::Active,QIcon::Selected,QIcon::Disabled}){
        QPixmap pix(qRound(24*dpr),qRound(24*dpr));pix.setDevicePixelRatio(dpr);pix.fill(Qt::transparent);
        QPainter p(&pix);p.setRenderHint(QPainter::Antialiasing);p.scale(1.,1.);
        auto group=mode==QIcon::Disabled?QPalette::Disabled:QPalette::Active;
        auto color=mode==QIcon::Disabled?w->palette().color(group,QPalette::ButtonText):ink;
        p.setPen(QPen(color,1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);
        auto line=[&](qreal x,qreal y,qreal a,qreal b){p.drawLine(QPointF(x,y),QPointF(a,b));};
        auto box=[&](qreal x,qreal y,qreal a,qreal b){p.drawRoundedRect(QRectF(x,y,a,b),1.5,1.5);};
        auto corners=[&]{for(int x:{3,21})for(int y:{3,21}){line(x,y,x+(x==3?4:-4),y);line(x,y,x,y+(y==3?4:-4));}};
        if(id=="fit-node"){line(3,5,3,19);line(21,5,21,19);box(7,6,10,12);}
        else if(id=="fit-all"){corners();box(6,9,4,6);box(14,9,4,6);line(10,12,14,12);}
        else if(id=="focus"){corners();p.drawEllipse(QPointF(12,12),3.5,3.5);}
        else if(id=="map"){box(3,4,18,16);box(6,7,4,4);box(14,13,4,4);line(10,9,16,9);line(16,9,16,13);}
        else if(id=="free"){line(3,12,21,12);line(12,3,12,21);line(3,12,6,9);line(3,12,6,15);line(21,12,18,9);line(21,12,18,15);line(12,3,9,6);line(12,3,15,6);line(12,21,9,18);line(12,21,15,18);}
        else if(id=="tidy"){line(3,5,21,5);box(4,9,6,11);box(14,9,6,8);}
        else if(id=="overview"){box(3,5,7,5);box(14,5,7,5);box(3,14,7,5);box(14,14,7,5);line(10,7.5,14,7.5);line(10,16.5,14,16.5);}
        else if(id=="list"){for(int y:{5,12,19}){line(3,y,5,y);line(9,y,21,y);}}
        else if(id=="graph"){box(2,8,6,8);box(16,3,6,6);box(16,15,6,6);line(8,12,12,12);line(12,6,12,18);line(12,6,16,6);line(12,18,16,18);}
        p.end();result.addPixmap(pix,mode);
    }
    return result;
}
class GraphControllerButton final:public QPushButton{
public:
    explicit GraphControllerButton(const QString &text,QWidget *parent=nullptr):QPushButton(text,parent){
        setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
        connect(this,&QPushButton::toggled,this,[this]{refreshGlyph();});
    }
    void setGraphGlyph(const QString &id){glyph_=id;refreshGlyph();}
    void refreshShape(){
        if(refreshing_)return;refreshing_=true;
        // One common diameter accommodates the percentage readout as well
        // as native icons. Density/font changes never squeeze the circle.
        const int base=qMax(30,QFontMetrics(QApplication::font()).height()+8);
        const int side=base+(base%2);
        const int iconSide=side*3/4;
        const auto sheet=QString("QPushButton { margin: 0px; padding: 0px; min-height: 0px; min-width: 0px; border-radius: %1px; icon-size: %2px; font-size: %3px; }").arg(side/2).arg(iconSide).arg(qMax(10,side/3));
        if(styleSheet()!=sheet)setStyleSheet(sheet);
        if(minimumSize()!=QSize(side,side)||maximumSize()!=QSize(side,side))setFixedSize(side,side);
        if(iconSize()!=QSize(iconSide,iconSide))setIconSize(QSize(iconSide,iconSide));
        refreshGlyph();refreshing_=false;
    }
protected:
    bool event(QEvent *event)override{
        const auto type=event->type();const bool handled=QPushButton::event(event);
        if(type==QEvent::StyleChange||type==QEvent::FontChange||type==QEvent::PaletteChange||type==QEvent::ScreenChangeInternal||type==QEvent::Show)
            refreshShape();
        return handled;
    }
private:
    QString glyph_;bool refreshing_=false;
    void refreshGlyph(){
        if(glyph_.isEmpty())return;
        // QSS checked tool buttons may use hover ink rather than the
        // selection palette. Sample the native styled label, not a guess.
        QStyleOptionButton opt;initStyleOption(&opt);opt.rect=QRect(0,0,80,40);
        opt.icon=QIcon();opt.text="MMM";
        QImage sample(opt.rect.size(),QImage::Format_ARGB32_Premultiplied),blank(sample.size(),sample.format());
        for(auto *im:{&sample,&blank}){
            im->fill(Qt::transparent);if(im==&blank)opt.text.clear();
            QPainter p(im);p.setFont(font());style()->drawControl(QStyle::CE_PushButtonLabel,&opt,&p,this);
        }
        QColor ink=palette().color(QPalette::ButtonText);int strength=0;
        for(int y=0;y<sample.height();++y)for(int x=0;x<sample.width();++x){
            const auto a=sample.pixelColor(x,y),b=blank.pixelColor(x,y);
            if(!a.alpha()||a==b)continue;
            const int score=b.alpha()==0?a.alpha()*a.alpha():qAbs(a.red()-b.red())*qAbs(a.red()-b.red())+qAbs(a.green()-b.green())*qAbs(a.green()-b.green())+qAbs(a.blue()-b.blue())*qAbs(a.blue()-b.blue());
            if(score>strength){strength=score;ink=a;ink.setAlpha(255);}
        }
        setIcon(graphGlyph(this,glyph_,ink));
    }
};
// Subtle vertical rule separating primary graph-control groups without
// adding widgets or replacing native button styling.
class GraphToolbarSeparator final:public QWidget{
public:
    explicit GraphToolbarSeparator(QWidget *parent=nullptr):QWidget(parent){
        setProperty("amGraphToolbarSeparator",true);
        setFixedWidth(9);setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Expanding);
        setFocusPolicy(Qt::NoFocus);setAttribute(Qt::WA_TransparentForMouseEvents,true);
    }
    QSize sizeHint()const override{return QSize(9,0);}
    QSize minimumSizeHint()const override{return QSize(9,0);}
protected:
    void paintEvent(QPaintEvent*)override{
        const auto pal=palette();
        const auto window=pal.color(QPalette::Window),ink=pal.color(QPalette::Text);
        QColor line(qRound(window.red()*.72+ink.red()*.28),qRound(window.green()*.72+ink.green()*.28),qRound(window.blue()*.72+ink.blue()*.28));
        QPainter p(this);p.setPen(QPen(line,1));
        const int top=3,bottom=std::max(top,height()-3);
        p.drawLine(width()/2,top,width()/2,bottom);
    }
};
inline QWidget *graphToolbarSeparator(QWidget *parent,const QString &objectName){
    auto *separator=new GraphToolbarSeparator(parent);separator->setObjectName(objectName);return separator;
}
// A narrow dock scrolls horizontally rather than compressing buttons or
// wrapping to another row. The scroll bar only occupies space on overflow.
class GraphToolbarScroll final:public QScrollArea{
public:
    explicit GraphToolbarScroll(QWidget *parent=nullptr):QScrollArea(parent){
        setFrameShape(QFrame::NoFrame);setWidgetResizable(true);
        setObjectName("aftermarket-graph-toolbar-scroll");
        setStyleSheet("QScrollArea { border: 0; padding: 0; margin: 0; }");
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        setMinimumWidth(0);setFocusPolicy(Qt::NoFocus);
    }
    void setRow(QWidget *row){setWidget(row);row->installEventFilter(this);adjustHeight();}
    QSize sizeHint()const override{return QSize(0,minimumHeight());}
    QSize minimumSizeHint()const override{return QSize(0,minimumHeight());}
protected:
    void resizeEvent(QResizeEvent *e)override{QScrollArea::resizeEvent(e);adjustHeight();}
    bool eventFilter(QObject *o,QEvent *e)override{
        if(o==widget()&&(e->type()==QEvent::LayoutRequest||e->type()==QEvent::StyleChange||e->type()==QEvent::FontChange)){
            if(!queued_){queued_=true;QTimer::singleShot(0,this,[this]{queued_=false;adjustHeight();});}
        }
        return QScrollArea::eventFilter(o,e);
    }
private:
    bool queued_=false;
    void adjustHeight(){
        if(!widget())return;
        const auto hint=widget()->minimumSizeHint();
        const int height=hint.height()+(hint.width()>viewport()->width()?horizontalScrollBar()->sizeHint().height():0);
        if(height>0&&minimumHeight()!=height)setFixedHeight(height);
    }
};
inline void graphController(QPushButton *button,const QString &tip,const QString &asset={},const QString &glyph={}){
    button->setAutoDefault(false);button->setDefault(false);
    button->setToolTip(tip);button->setAccessibleName(tip);
    button->setProperty("class",asset.isEmpty()?QString("btn-tool"):QString("btn-tool icon-")+asset);
    if(!asset.isEmpty()){
        const auto fallback=QIcon(":/res/images/"+asset+".svg");
        if(!fallback.isNull())button->setIcon(fallback);
    }
    button->style()->unpolish(button);button->style()->polish(button);
    if(auto *round=dynamic_cast<GraphControllerButton*>(button)){
        round->setGraphGlyph(glyph);round->refreshShape();
    }
    button->updateGeometry();
}
inline void graphDirection(QPushButton *button,bool horizontal){
    button->setText({});
    graphController(button,horizontal?"Horizontal flow · switch to vertical":"Vertical flow · switch to horizontal",
                    horizontal?"layout-horizontal":"layout-vertical");
}
inline void graphModeButton(QPushButton *button,bool graph){
    button->setText({});
    graphController(button,graph?"Return to native Filters list":"Switch to filter graph",{},graph?"list":"graph");
}
inline QToolButton *graphViewMenuButton(QWidget *parent,const QString &objectName){
    auto *button=new QToolButton(parent);
    button->setObjectName(objectName);
    button->setText("View");
    button->setToolTip("Graph layout and view options");
    button->setAccessibleName("Graph layout and view options");
    button->setPopupMode(QToolButton::InstantPopup);
    button->setFocusPolicy(Qt::StrongFocus);
    auto *menu=new QMenu(button);
    menu->setObjectName(objectName+"-menu");
    button->setMenu(menu);
    return button;
}
inline QAction *graphViewAction(QMenu *menu,const QString &text,const QString &objectName){
    auto *action=menu->addAction(text);
    action->setObjectName(objectName);
    return action;
}
inline void graphZoomReadout(QPushButton *button,double scale){
    const int percent=qRound(scale*100.);
    const auto value=percent<1?QString("<1%"):QString::number(percent)+"%";
    if(button->text()!=value)button->setText(value);
}
}
