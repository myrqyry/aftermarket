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
#include <cmath>
#include <optional>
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
// Familiar paint-tool silhouettes, drawn in palette ink at the actual DPR.
enum class PaintGlyph { Cursor, Rectangle, Arrow, Pencil, Eyedropper, Undo, Clear };
QPixmap paintGlyph(PaintGlyph glyph,QColor ink,qreal dpr){
    QPixmap pix(QSize(18,18)*dpr);
    pix.setDevicePixelRatio(dpr);pix.fill(Qt::transparent);
    QPainter p(&pix);p.setRenderHint(QPainter::Antialiasing);
    p.scale(18./24,18./24);
    p.setPen(QPen(ink,1.9,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    auto path=[&](std::initializer_list<QPointF> points,bool close=false){
        QPainterPath shape;bool first=true;
        for(const auto &point:points){if(first){shape.moveTo(point);first=false;}else shape.lineTo(point);}
        if(close)shape.closeSubpath();
        p.drawPath(shape);
    };
    switch(glyph){
    case PaintGlyph::Cursor:
        path({{5,3},{5,20},{10,15},{14,21},{17,19},{13,13},{20,12}},true);break;
    case PaintGlyph::Rectangle:
        p.drawRoundedRect(QRectF(3.5,5,17,14),1.5,1.5);break;
    case PaintGlyph::Arrow:
        path({{4,20},{20,4}});path({{12,4},{20,4},{20,12}});break;
    case PaintGlyph::Pencil:
        path({{4,20},{5.5,14.5},{16,4},{20,8},{9.5,18.5}},true);
        path({{13.5,6.5},{17.5,10.5}});break;
    case PaintGlyph::Eyedropper:
        path({{14,5},{17,2.5},{21.5,7},{18.5,10},{20,11.5}});
        path({{12.5,5.5},{18.5,11.5},{8.5,21},{4,21},{4,16.5},{12.5,8}});
        path({{3,21},{1.8,22.2}});break;
    case PaintGlyph::Undo:{
        path({{8,4},{3,9},{8,14}});
        QPainterPath curve;curve.moveTo(3,9);curve.lineTo(14,9);curve.cubicTo(23,9,23,20,14,20);curve.lineTo(10,20);p.drawPath(curve);break;
    }
    case PaintGlyph::Clear:
        path({{5,6},{19,6}});path({{9,6},{9,3},{15,3},{15,6}});
        path({{7,6},{8,21},{16,21},{17,6}});
        path({{10.5,10},{10.5,17}});path({{13.5,10},{13.5,17}});break;
    }
    return pix;
}
class PaintToolButton final:public QToolButton{
public:
    PaintToolButton(PaintGlyph glyph,QWidget *parent):QToolButton(parent),glyph_(glyph){
        setToolButtonStyle(Qt::ToolButtonIconOnly);setIconSize(QSize(18,18));refreshIcon();
    }
protected:
    bool event(QEvent *event) override{
        const bool result=QToolButton::event(event);
        switch(event->type()){
        case QEvent::PaletteChange:case QEvent::ApplicationPaletteChange:
        case QEvent::StyleChange:case QEvent::ScreenChangeInternal:
        case QEvent::Show:refreshIcon();break;
        default:break;
        }
        return result;
    }
private:
    void refreshIcon(){
        QIcon icon;
        QList<qreal> ratios{1.,2.};
        if(!ratios.contains(devicePixelRatioF()))ratios.append(devicePixelRatioF());
        const auto pal=palette();
        for(auto dpr:ratios)
            for(auto mode:{QIcon::Normal,QIcon::Active,QIcon::Selected,QIcon::Disabled}){
                const auto group=mode==QIcon::Disabled?QPalette::Disabled:QPalette::Active;
                const auto normal=paintGlyph(glyph_,pal.color(group,QPalette::ButtonText),dpr);
                icon.addPixmap(normal,mode,QIcon::Off);
                icon.addPixmap(paintGlyph(glyph_,pal.color(group,mode==QIcon::Disabled?QPalette::ButtonText:QPalette::HighlightedText),dpr),mode,QIcon::On);
            }
        setIcon(icon);
    }
    PaintGlyph glyph_;
};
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
SpatialTools::SpatialTools(QWidget *b,QWidget *p,CanvasProvider provider,bool surfaceSupported,Publish publish,Sample sample)
    :bar(b),preview(p),canvas(std::move(provider)),publisher(std::move(publish)),sampler(std::move(sample)),supported(surfaceSupported){
    if(!bar||!preview)return;
    auto *layout=qobject_cast<QBoxLayout*>(bar->layout());
    if(!layout)return;
    rail=new QWidget(bar);rail->setObjectName("aftermarket-spatial-toolbar");
    auto *row=new QHBoxLayout(rail);row->setContentsMargins(0,0,0,0);row->setSpacing(2);
    auto *group=new QButtonGroup(rail);group->setExclusive(true);
    auto button=[&](const QString &id,const QString &label,const QString &tip,bool checkable,std::optional<PaintGlyph> glyph={}){
        QToolButton *v=glyph?static_cast<QToolButton*>(new PaintToolButton(*glyph,rail)):new QToolButton(rail);v->setObjectName("aftermarket-spatial-"+id);v->setText(glyph?QString{}:label);
        v->setToolTip(tip);v->setAccessibleName(tip);v->setAutoRaise(true);v->setCheckable(checkable);
        // Only compact the spacing; colors, checked state and borders remain theme-owned.
        v->setStyleSheet("QToolButton { padding: 1px 3px; margin: 0; min-width: 0; min-height: 0; }");
        row->addWidget(v);if(checkable)group->addButton(v);return v;
    };
    edit=button("edit","Edit","Native select, move and transform",true,PaintGlyph::Cursor);
    region=button("region","Region","Draw a layout region on the selected layer",true,PaintGlyph::Rectangle);
    arrow=button("arrow","Arrow","Draw a movement arrow on the selected layer",true,PaintGlyph::Arrow);
    ink=button("ink","Ink","Draw freehand on the selected layer",true,PaintGlyph::Pencil);
    pick=button("eyedropper","Pick","Sample a color from the visible preview",true,PaintGlyph::Eyedropper);
    colorButton=button("color","","Choose ink color",false);
    colorButton->setIconSize(QSize(18,18));
    undo=button("undo","Undo","Undo last mark on selected layer",false,PaintGlyph::Undo);
    clear=button("clear","Clear","Clear selected layer",false,PaintGlyph::Clear);
    row->addSpacing(6);
    studio=button("studio","Private","Private operator-only notes (not included in OBS program output)",false);
    live=button("live","Live","Edit audience-visible broadcast ink",false);
    // Keep both buttons in the native tab order, but join their faces at
    // a single seam. Palette roles follow the active OBS theme.
    row->removeWidget(studio);row->removeWidget(live);
    auto *segments=new QHBoxLayout;
    segments->setContentsMargins(0,0,0,0);segments->setSpacing(0);
    row->addLayout(segments);
    segments->addWidget(studio);segments->addWidget(live);
    const QString segmentStyle=
        "QToolButton { padding: 1px 3px; margin: 0; min-width: 0; min-height: 0;"
        " background: palette(button); color: palette(button-text); border: 1px solid palette(mid); }"
        "QToolButton:checked { background: palette(highlight); color: palette(highlighted-text); }"
        "QToolButton:hover:!checked { background: palette(midlight); }"
        "QToolButton:disabled { color: palette(mid); }"
        "QToolButton:focus { border-color: palette(highlight); }";
    studio->setStyleSheet(segmentStyle+
        "QToolButton { border-top-left-radius: 5px; border-bottom-left-radius: 5px;"
        " border-top-right-radius: 0px; border-bottom-right-radius: 0px; }");
    live->setStyleSheet(segmentStyle+
        "QToolButton { border-top-left-radius: 0px; border-bottom-left-radius: 0px;"
        " border-top-right-radius: 5px; border-bottom-right-radius: 5px; border-left: 0px; }");
    auto *layers=new QButtonGroup(rail);layers->setExclusive(true);
    for(auto *v:{studio.data(),live.data()}){v->setCheckable(true);layers->addButton(v);}
    studio->setChecked(true);
    air=button("air","On air","Show or hide live ink on program output",false);air->setCheckable(true);
    status=new QLabel(rail);status->setObjectName("aftermarket-spatial-status");status->setToolTip("Private marks are operator-only. Live marks are separate and can appear on program output.");
    // Keep the layout stable as the on-air state changes. The status uses
    // the remaining space rather than introducing a second toolbar row.
    status->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    status->setMinimumWidth(status->fontMetrics().horizontalAdvance("PRIVATE · LIVE ON")+4);
    status->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    row->addWidget(status,1);
    layout->insertWidget(0,rail);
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
        if(!liveSelected){air->setChecked(liveVisible);return;}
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
    delete layer.data();delete rail.data();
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
    if(on&&!liveVisited){
        liveVisited=true;
        liveCanvas=canvas?canvas():QSize{};
        liveVisible=true;publishLive(true);
    }
    (liveSelected?live:studio)->setChecked(true);
    sync();
}
void SpatialTools::reset(){
    ++colorEpoch;ownedPress=false;nativePress=false;cancelStroke();objects.clear();liveObjects.clear();markCanvas={};
    liveVisible=false;liveSelected=false;liveVisited=false;publishLive(true);liveCanvas={};
    if(studio)studio->setChecked(true);
    select(SpatialMode::Edit);
}
void SpatialTools::select(SpatialMode m){
    if(!edit||!preview)return;
    if(m!=SpatialMode::Edit&&(!supported||!canvas||canvas().isEmpty()||nativePress||QApplication::mouseButtons()!=Qt::NoButton))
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
    // Do not allow a narrow native toolbar or stylesheet to clip the labels.
    // Re-evaluate on theme/font changes without changing width with layer state.
    for(auto *v:{edit.data(),region.data(),arrow.data(),ink.data(),pick.data(),colorButton.data(),undo.data(),clear.data(),studio.data(),live.data(),air.data()}){
        const int width=(v->text().isEmpty()?v->iconSize().width():v->fontMetrics().horizontalAdvance(v->text()))+10;
        if(v->minimumWidth()!=width)v->setMinimumWidth(width);
    }
    const int statusWidth=status->fontMetrics().horizontalAdvance("PRIVATE · LIVE ON")+4;
    if(status->minimumWidth()!=statusWidth)status->setMinimumWidth(statusWidth);
    for(auto *v:{region.data(),arrow.data(),ink.data()})v->setEnabled(usable&&!nativePress);
    pick->setEnabled(usable&&!nativePress&&bool(sampler));
    live->setEnabled(usable&&bool(publisher));air->setEnabled(liveSelected&&bool(publisher)&&(usable||liveVisible));
    air->setToolTip(liveSelected?"Show or hide live ink on program output":(liveVisible?"Live ink remains on air. Select Live to change it.":"Select Live to change on-air visibility."));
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
    if(type==QEvent::Hide||type==QEvent::FocusOut||type==QEvent::UngrabMouse){nativePress=false;ownedPress=false;cancelStroke();if(type==QEvent::Hide)reset();repaintLayer();return false;}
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
