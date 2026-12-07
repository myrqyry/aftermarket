#include "spatial-tools.h"
#include <QApplication>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolButton>
#include <cmath>
namespace augment {
QRectF spatialCanvas(QSize canvas,QSize viewport,qreal dpr){
    if(canvas.isEmpty()||viewport.isEmpty()||!std::isfinite(dpr)||dpr<=0)return {};
    const QSize physical=viewport*dpr;
    if(physical.width()<=20||physical.height()<=20)return {};
    const qreal scale=qMin(qreal(physical.width()-20)/canvas.width(),qreal(physical.height()-20)/canvas.height());
    const QSizeF size(canvas.width()*scale/dpr,canvas.height()*scale/dpr);
    return QRectF(QPointF((viewport.width()-size.width())/2.,(viewport.height()-size.height())/2.),size);
}
namespace {
class InkLayer final:public QWidget{
public:
    explicit InkLayer(QWidget *parent):QWidget(parent,Qt::Tool|Qt::FramelessWindowHint|Qt::WindowDoesNotAcceptFocus|Qt::WindowTransparentForInput){
        setObjectName("aftermarket-spatial-private-layer");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setFocusPolicy(Qt::NoFocus);
    }
    QVector<SpatialMark> marks;
    QRectF canvas;
protected:
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.setClipRect(canvas);
        const auto map=[&](QPointF v){return canvas.topLeft()+QPointF(v.x()*canvas.width(),v.y()*canvas.height());};
        const QColor color=palette().color(QPalette::Highlight);
        for(const auto &mark:marks){
            if(mark.points.size()<2)continue;
            const QPointF start=map(mark.points.first()),end=map(mark.points.last());
            p.setPen(QPen(color,2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);
            if(mark.mode==SpatialMode::Region){
                QColor fill=color;fill.setAlpha(30);p.setBrush(fill);
                p.drawRoundedRect(QRectF(start,end).normalized(),3,3);
            }else if(mark.mode==SpatialMode::Arrow){
                p.drawLine(start,end);
                QLineF line(start,end);
                if(line.length()>1){
                    const QPointF unit=(end-start)/line.length(),normal(-unit.y(),unit.x());
                    p.drawLine(end,end-unit*12+normal*6);p.drawLine(end,end-unit*12-normal*6);
                }
            }else{
                QPainterPath path(start);for(const auto &v:mark.points)path.lineTo(map(v));p.drawPath(path);
            }
        }
    }
};
}
SpatialTools::SpatialTools(QWidget *b,QWidget *p,CanvasProvider provider,bool surfaceSupported)
    :bar(b),preview(p),canvas(std::move(provider)),supported(surfaceSupported){
    if(!bar||!preview)return;
    auto *layout=qobject_cast<QBoxLayout*>(bar->layout());
    if(!layout)return;
    rail=new QWidget(bar);rail->setObjectName("aftermarket-spatial-toolbar");
    auto *row=new QHBoxLayout(rail);row->setContentsMargins(0,0,0,0);row->setSpacing(2);
    auto *group=new QButtonGroup(rail);group->setExclusive(true);
    auto button=[&](const QString &id,const QString &label,const QString &tip,bool checkable){
        auto *v=new QToolButton(rail);v->setObjectName("aftermarket-spatial-"+id);v->setText(label);
        v->setToolTip(tip);v->setAccessibleName(tip);v->setAutoRaise(true);v->setCheckable(checkable);
        row->addWidget(v);if(checkable)group->addButton(v);return v;
    };
    edit=button("edit","Edit","Native select, move and transform",true);
    region=button("region","Region","Draw a private layout region",true);
    arrow=button("arrow","Arrow","Draw a private movement arrow",true);
    ink=button("ink","Ink","Draw private freehand intent",true);
    undo=button("undo","↶","Undo last private mark",false);
    clear=button("clear","Clear","Clear private marks",false);
    status=new QLabel(rail);status->setObjectName("aftermarket-spatial-status");status->setToolTip("Private operator annotations; never included in broadcast");
    status->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    status->setMinimumWidth(0);row->addWidget(status);
    layout->insertWidget(0,rail);
    QObject::connect(edit,&QToolButton::clicked,this,[this]{select(SpatialMode::Edit);});
    QObject::connect(region,&QToolButton::clicked,this,[this]{select(SpatialMode::Region);});
    QObject::connect(arrow,&QToolButton::clicked,this,[this]{select(SpatialMode::Arrow);});
    QObject::connect(ink,&QToolButton::clicked,this,[this]{select(SpatialMode::Ink);});
    QObject::connect(undo,&QToolButton::clicked,this,[this]{cancelStroke();if(!objects.isEmpty())objects.removeLast();sync();});
    QObject::connect(clear,&QToolButton::clicked,this,[this]{cancelStroke();objects.clear();sync();});
    preview->installEventFilter(this);bar->installEventFilter(this);
    timer.setInterval(100);connect(&timer,&QTimer::timeout,this,[this]{sync();});timer.start();
    select(SpatialMode::Edit);
}
SpatialTools::~SpatialTools(){
    timer.stop();if(preview){preview->removeEventFilter(this);if(mode!=SpatialMode::Edit)preview->unsetCursor();}
    if(bar)bar->removeEventFilter(this);
    delete layer.data();delete rail.data();
}
void SpatialTools::cancelStroke(){strokeValid=false;stroke.points.clear();}
void SpatialTools::reset(){cancelStroke();objects.clear();markCanvas={};select(SpatialMode::Edit);}
void SpatialTools::select(SpatialMode m){
    if(!edit||!preview)return;
    if(m!=SpatialMode::Edit&&(!supported||!canvas||canvas().isEmpty()||nativePress||QApplication::mouseButtons()!=Qt::NoButton))
        m=mode;
    cancelStroke();
    mode=m;
    if(m==SpatialMode::Edit){edit->setChecked(true);preview->unsetCursor();}
    else{(m==SpatialMode::Region?region:m==SpatialMode::Arrow?arrow:ink)->setChecked(true);preview->setCursor(Qt::CrossCursor);preview->setFocus(Qt::OtherFocusReason);}
    sync();
}
void SpatialTools::sync(){
    if(!preview||!rail||!bar)return;
    const QSize size=supported&&canvas?canvas():QSize{};
    if(!markCanvas.isEmpty()&&!size.isEmpty()&&markCanvas!=size){objects.clear();cancelStroke();markCanvas={};}
    const bool usable=supported&&!size.isEmpty()&&bar->isVisible()&&preview->isVisible();
    if(!usable&&mode!=SpatialMode::Edit){cancelStroke();mode=SpatialMode::Edit;edit->setChecked(true);preview->unsetCursor();}
    for(auto *v:{region.data(),arrow.data(),ink.data()})v->setEnabled(usable&&!nativePress);
    undo->setEnabled(!objects.isEmpty());clear->setEnabled(!objects.isEmpty()||strokeValid);
    const QString hint=!supported?"Unavailable":!usable?"Fit preview":mode==SpatialMode::Edit?QString{}:"PRIVATE";
    if(status->text()!=hint)status->setText(hint);
    repaintLayer();
}
QPointF SpatialTools::normalized(QPointF point,const QRectF &r)const{
    return {qBound(0.,(point.x()-r.x())/r.width(),1.),qBound(0.,(point.y()-r.y())/r.height(),1.)};
}
void SpatialTools::repaintLayer(){
    if(!preview||!bar)return;
    const auto size=canvas?canvas():QSize{};
    const bool show=supported&&bar->isVisible()&&preview->isVisible()&&!size.isEmpty()&&
        preview->window()->isActiveWindow()&&!QApplication::activeModalWidget()&&!QApplication::activePopupWidget()&&
        (!objects.isEmpty()||strokeValid);
    if(!show){if(layer)layer->hide();return;}
    if(!layer)layer=new InkLayer(preview);
    const QRect geometry(preview->mapToGlobal(QPoint()),preview->size());
    if(layer->geometry()!=geometry)layer->setGeometry(geometry);
    auto *surface=static_cast<InkLayer*>(layer.data());
    const auto mapped=spatialCanvas(size,preview->size(),preview->devicePixelRatioF());
    auto marks=objects;if(strokeValid)marks.append(stroke);
    if(surface->canvas!=mapped||surface->marks!=marks||surface->palette()!=preview->palette()){
        surface->canvas=mapped;surface->marks=std::move(marks);
        surface->setPalette(preview->palette());surface->update();
    }
    if(!surface->isVisible()){surface->show();surface->raise();}
}
bool SpatialTools::eventFilter(QObject *o,QEvent *e){
    if(o==bar&&e->type()==QEvent::Hide){reset();return false;}
    if(o!=preview)return false;
    const auto type=e->type();
    if(type==QEvent::Hide||type==QEvent::FocusOut||type==QEvent::UngrabMouse){nativePress=false;cancelStroke();if(type==QEvent::Hide)reset();repaintLayer();return false;}
    if(type==QEvent::KeyPress&&mode!=SpatialMode::Edit&&static_cast<QKeyEvent*>(e)->key()==Qt::Key_Escape){select(SpatialMode::Edit);return true;}
    if(type!=QEvent::MouseButtonPress&&type!=QEvent::MouseButtonDblClick&&type!=QEvent::MouseMove&&type!=QEvent::MouseButtonRelease)return false;
    auto *m=static_cast<QMouseEvent*>(e);
    if(!ownedPress&&mode==SpatialMode::Edit){
        if(type==QEvent::MouseButtonPress||type==QEvent::MouseButtonDblClick)nativePress=true;
        if(type==QEvent::MouseButtonRelease)nativePress=m->buttons()!=Qt::NoButton;
        return false;
    }
    if(type==QEvent::MouseButtonPress||type==QEvent::MouseButtonDblClick){
        if(m->button()!=Qt::LeftButton)return true;
        ownedPress=true;cancelStroke();
        const auto size=canvas?canvas():QSize{};
        const auto rect=spatialCanvas(size,preview->size(),preview->devicePixelRatioF());
        if(mode!=SpatialMode::Edit&&rect.isValid()&&rect.contains(m->position())&&objects.size()<128){
            stroke={mode,{normalized(m->position(),rect)}};strokeCanvas=size;strokeRect=rect;strokeValid=true;
        }
    }else if(ownedPress){
        const auto size=canvas?canvas():QSize{};
        if(strokeValid&&(size!=strokeCanvas||spatialCanvas(size,preview->size(),preview->devicePixelRatioF())!=strokeRect))cancelStroke();
        if(strokeValid){
            const QPointF point=normalized(m->position(),strokeRect);
            if(stroke.mode==SpatialMode::Ink){
                if(stroke.points.size()<1024&&point!=stroke.points.last())stroke.points.append(point);
            }else if(stroke.points.size()==1)stroke.points.append(point);
            else stroke.points.last()=point;
        }
        if(type==QEvent::MouseButtonRelease&&m->button()==Qt::LeftButton){
            if(strokeValid&&stroke.points.size()>1&&(stroke.mode==SpatialMode::Ink||QLineF(stroke.points.first(),stroke.points.last()).length()>.001)){
                markCanvas=strokeCanvas;objects.append(stroke);
            }
            ownedPress=false;cancelStroke();sync();
        }
    }
    repaintLayer();return true;
}
}
