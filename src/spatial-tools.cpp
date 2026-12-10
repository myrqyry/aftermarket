#include "spatial-tools.h"
#include <QApplication>
#include <QColorDialog>
#include <QIcon>
#include <QPixmap>
#include "spatial-render.h"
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
#include <QSettings>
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
        QPainter p(this);
        paintSpatialMarks(p,canvas,marks);
    }
};
}
SpatialTools::SpatialTools(QWidget *b,QWidget *p,CanvasProvider provider,bool surfaceSupported,Publish publish,Sample sample,QString settingsPath)
    :bar(b),preview(p),canvas(std::move(provider)),publisher(std::move(publish)),sampler(std::move(sample)),settingsPath_(std::move(settingsPath)),supported(surfaceSupported){
    if(!bar||!preview)return;
    auto *layout=qobject_cast<QBoxLayout*>(bar->layout());
    if(!layout)return;
    if(!settingsPath_.isEmpty())
        expanded_=QSettings(settingsPath_,QSettings::IniFormat).value("drawing/expanded",false).toBool();
    shell=new QWidget(bar);shell->setObjectName("aftermarket-spatial-shell");
    auto *shellLayout=new QHBoxLayout(shell);shellLayout->setContentsMargins(0,0,0,0);shellLayout->setSpacing(2);
    draw=new QToolButton(shell);draw->setObjectName("aftermarket-spatial-draw");draw->setText("Draw");
    draw->setCheckable(true);draw->setChecked(expanded_);draw->setAutoRaise(true);
    draw->setAccessibleName("Toggle preview drawing tools");
    draw->setToolTip("Expand or collapse preview drawing tools. Collapsing returns to native editing without clearing marks or changing live output.");
    shellLayout->addWidget(draw,0,Qt::AlignTop);
    rail=new QWidget(shell);rail->setObjectName("aftermarket-spatial-toolbar");
    shellLayout->addWidget(rail,1);shellLayout->addStretch(0);
    rail->setVisible(expanded_);
    QObject::connect(draw,&QToolButton::clicked,this,[this](bool on){
        if(!setExpanded(on)){draw->setChecked(expanded_);draw->setToolTip("Could not save drawing toolbar preference. Check file permissions and free space.");}
    });
    auto *rows=new QVBoxLayout(rail);rows->setContentsMargins(0,0,0,0);rows->setSpacing(1);
    auto *row=new QHBoxLayout;row->setContentsMargins(0,0,0,0);row->setSpacing(2);rows->addLayout(row);
    auto *group=new QButtonGroup(rail);group->setExclusive(true);
    auto button=[&](const QString &id,const QString &label,const QString &tip,bool checkable){
        auto *v=new QToolButton(rail);v->setObjectName("aftermarket-spatial-"+id);v->setText(label);
        v->setToolTip(tip);v->setAccessibleName(tip);v->setAutoRaise(true);v->setCheckable(checkable);
        row->addWidget(v);if(checkable)group->addButton(v);return v;
    };
    edit=button("edit","Edit","Native select, move and transform",true);
    region=button("region","Region","Draw a layout region on the selected layer",true);
    arrow=button("arrow","Arrow","Draw a movement arrow on the selected layer",true);
    ink=button("ink","Ink","Draw freehand on the selected layer",true);
    pick=button("eyedropper","Pick","Sample a color from the visible preview",true);
    colorButton=button("color","","Choose ink color",false);
    colorButton->setIconSize(QSize(18,18));
    undo=button("undo","↶","Undo last mark on selected layer",false);
    clear=button("clear","Clear","Clear selected layer",false);
    row->addStretch(1);
    row=new QHBoxLayout;row->setContentsMargins(0,0,0,0);row->setSpacing(2);rows->addLayout(row);
    studio=button("studio","Private","Private operator-only notes (not included in OBS program output)",false);
    live=button("live","Live","Edit audience-visible broadcast ink",false);
    auto *layers=new QButtonGroup(rail);layers->setExclusive(true);
    for(auto *v:{studio.data(),live.data()}){v->setCheckable(true);layers->addButton(v);}
    studio->setChecked(true);
    air=button("air","On air","Show or hide live ink on program output",false);air->setCheckable(true);
    status=new QLabel(rail);status->setObjectName("aftermarket-spatial-status");status->setToolTip("Private marks are operator-only. Live marks are separate and can appear on program output.");
    status->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    status->setMinimumWidth(0);row->addWidget(status);
    layout->insertWidget(0,shell);
    QObject::connect(edit,&QToolButton::clicked,this,[this]{select(SpatialMode::Edit);});
    QObject::connect(region,&QToolButton::clicked,this,[this]{select(SpatialMode::Region);});
    QObject::connect(arrow,&QToolButton::clicked,this,[this]{select(SpatialMode::Arrow);});
    QObject::connect(ink,&QToolButton::clicked,this,[this]{select(SpatialMode::Ink);});
    QObject::connect(pick,&QToolButton::clicked,this,[this]{select(SpatialMode::Eyedropper);});
    QObject::connect(colorButton,&QToolButton::clicked,this,[this]{
        if(chooser){chooser->raise();return;}
        auto *dialog=new QColorDialog(inkColor,bar->window());
        chooser=dialog;dialog->setObjectName("aftermarket-spatial-color-dialog");
        dialog->setOption(QColorDialog::DontUseNativeDialog);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        connect(dialog,&QColorDialog::colorSelected,this,[this](const QColor &c){setColor(c);});
        dialog->open();
    });
    QObject::connect(studio,&QToolButton::clicked,this,[this]{selectLayer(false);});
    QObject::connect(live,&QToolButton::clicked,this,[this]{selectLayer(true);});
    QObject::connect(air,&QToolButton::clicked,this,[this](bool on){
        if(on&&liveCanvas.isEmpty()&&canvas)liveCanvas=canvas();
        liveVisible=on;liveDirty=true;publishLive(true);sync();
    });
    QObject::connect(undo,&QToolButton::clicked,this,[this]{cancelStroke();auto &marks=selectedMarks();if(!marks.isEmpty())marks.removeLast();if(liveSelected){liveDirty=true;publishLive(true);}sync();});
    QObject::connect(clear,&QToolButton::clicked,this,[this]{cancelStroke();selectedMarks().clear();if(liveSelected){liveDirty=true;publishLive(true);}sync();});
    preview->installEventFilter(this);bar->installEventFilter(this);
    timer.setInterval(100);connect(&timer,&QTimer::timeout,this,[this]{sync();});timer.start();
    setColor(inkColor);select(SpatialMode::Edit);
}
SpatialTools::~SpatialTools(){
    timer.stop();if(publisher)publisher({},liveCanvas,false);delete chooser.data();if(preview){preview->removeEventFilter(this);if(mode!=SpatialMode::Edit)preview->unsetCursor();}
    if(bar)bar->removeEventFilter(this);
    delete layer.data();delete shell.data();
}
bool SpatialTools::setExpanded(bool expanded){
    if(!draw||!rail)return false;
    if(expanded_==expanded)return true;
    if(!settingsPath_.isEmpty()){
        QSettings settings(settingsPath_,QSettings::IniFormat);
        settings.setValue("drawing/expanded",expanded);
        settings.sync();
        if(settings.status()!=QSettings::NoError)return false;
    }
    expanded_=expanded;
    draw->setChecked(expanded_);
    if(!expanded_){
        ++colorEpoch;delete chooser.data();
        select(SpatialMode::Edit);
        if(liveSelected&&liveVisible)publishLive(true);
    }
    rail->setVisible(expanded_);
    sync();
    return true;
}
void SpatialTools::cancelStroke(){strokeValid=false;stroke.points.clear();}
void SpatialTools::setColor(QColor c){
    if(!c.isValid())return;
    ++colorEpoch;c.setAlpha(255);inkColor=c;
    if(colorButton){QPixmap swatch(18,18);swatch.fill(c);colorButton->setIcon(QIcon(swatch));colorButton->setToolTip("Ink color "+c.name().toUpper()+" · choose color");}
}
void SpatialTools::publishLive(bool force){
    if(!publisher||(!force&&!liveDirty))return;
    auto visibleMarks=liveObjects;
    // At most one interim update per 100 ms GUI tick. Pointer input never
    // enters OBS graphics, and release immediately publishes the final path.
    if(liveVisible&&liveSelected&&strokeValid&&strokeCanvas==liveCanvas&&stroke.points.size()>1)
        visibleMarks.append(stroke);
    if(!publisher(visibleMarks,liveCanvas,liveVisible)){
        liveVisible=false;publisher({},liveCanvas,false);
        if(status)status->setToolTip("Live output unavailable: no free output channel, or ownership lost. Private notes are unaffected.");
    }
    liveDirty=false;
    if(air)air->setChecked(liveVisible);
}
void SpatialTools::selectLayer(bool on){
    cancelStroke();
    if(on&&!publisher)on=false;
    liveSelected=on;
    if(on&&!liveVisible&&liveObjects.isEmpty()){
        liveCanvas=canvas?canvas():QSize{};
        liveVisible=true;publishLive(true);
    }
    (liveSelected?live:studio)->setChecked(true);
    sync();
}
void SpatialTools::reset(){
    ++colorEpoch;cancelStroke();objects.clear();liveObjects.clear();markCanvas={};
    liveVisible=false;liveSelected=false;publishLive(true);liveCanvas={};
    if(studio)studio->setChecked(true);
    select(SpatialMode::Edit);
}
void SpatialTools::select(SpatialMode m){
    if(!edit||!preview)return;
    if(m!=SpatialMode::Edit&&(!expanded_||!supported||!canvas||canvas().isEmpty()||nativePress||QApplication::mouseButtons()!=Qt::NoButton))
        m=mode;
    cancelStroke();
    mode=m;
    if(m==SpatialMode::Edit){edit->setChecked(true);preview->unsetCursor();}
    else{(m==SpatialMode::Region?region:m==SpatialMode::Arrow?arrow:m==SpatialMode::Eyedropper?pick:ink)->setChecked(true);preview->setCursor(Qt::CrossCursor);preview->setFocus(Qt::OtherFocusReason);}
    sync();
}
void SpatialTools::sync(){
    if(!preview||!rail||!bar)return;
    const QSize size=supported&&canvas?canvas():QSize{};
    if(!markCanvas.isEmpty()&&!size.isEmpty()&&markCanvas!=size){objects.clear();cancelStroke();markCanvas={};}
    if(!liveCanvas.isEmpty()&&!size.isEmpty()&&liveCanvas!=size){liveObjects.clear();liveVisible=false;publishLive(true);liveCanvas={};cancelStroke();}
    const bool usable=supported&&!size.isEmpty()&&bar->isVisible()&&preview->isVisible();
    if(!usable&&mode!=SpatialMode::Edit){cancelStroke();mode=SpatialMode::Edit;edit->setChecked(true);preview->unsetCursor();}
    if(liveVisible)publishLive(true);
    if(draw){const QString title=liveVisible&&!expanded_?"Draw · LIVE ON":"Draw";if(draw->text()!=title)draw->setText(title);}
    for(auto *v:{region.data(),arrow.data(),ink.data()})v->setEnabled(usable&&!nativePress);
    pick->setEnabled(usable&&!nativePress&&bool(sampler));
    live->setEnabled(usable&&bool(publisher));air->setEnabled(bool(publisher)&&(usable||liveVisible));
    air->setChecked(liveVisible);
    undo->setEnabled(!selectedMarks().isEmpty());clear->setEnabled(!selectedMarks().isEmpty()||strokeValid);
    const QString hint=!supported?"Unavailable":!usable?"Fit preview":liveSelected?(liveVisible?"LIVE":"LIVE HIDDEN"):(liveVisible?"PRIVATE · LIVE ON":"PRIVATE");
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
        (!selectedMarks().isEmpty()||strokeValid);
    if(!show){if(layer)layer->hide();return;}
    if(!layer)layer=new InkLayer(preview);
    const QRect geometry(preview->mapToGlobal(QPoint()),preview->size());
    if(layer->geometry()!=geometry)layer->setGeometry(geometry);
    auto *surface=static_cast<InkLayer*>(layer.data());
    const auto mapped=spatialCanvas(size,preview->size(),preview->devicePixelRatioF());
    auto marks=liveSelected?(liveVisible?QVector<SpatialMark>{}:liveObjects):objects;if(strokeValid)marks.append(stroke);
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
        if(mode==SpatialMode::Eyedropper&&rect.isValid()&&rect.contains(m->position())){
            if(sampler){
                const auto epoch=++colorEpoch;
                QPointer<SpatialTools> guard(this);
                sampler(normalized(m->position(),rect),[guard,epoch](QColor c){
                    if(!guard||guard->colorEpoch!=epoch)return;
                    if(c.isValid())guard->setColor(c);
                    else if(guard->colorButton)guard->colorButton->setToolTip("Color sample unavailable; click to choose ink color.");
                });
            }
            select(SpatialMode::Edit);
        }else if(mode!=SpatialMode::Edit&&mode!=SpatialMode::Eyedropper&&rect.isValid()&&rect.contains(m->position())&&selectedMarks().size()<128){
            stroke={mode,{normalized(m->position(),rect)},inkColor};strokeCanvas=size;strokeRect=rect;strokeValid=true;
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
                if(liveSelected){liveCanvas=strokeCanvas;liveObjects.append(stroke);liveDirty=true;}
                else{markCanvas=strokeCanvas;objects.append(stroke);}
            }
            ownedPress=false;cancelStroke();if(liveSelected)publishLive(true);sync();
        }
    }
    repaintLayer();return true;
}
}
