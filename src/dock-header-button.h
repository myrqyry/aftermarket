#pragma once
#include "visual-polish.h"
#include "rotary-paint.h"
#include <QToolButton>
#include <QPainter>
#include <QPainterPath>
#include <cmath>
#include <QStyle>
#include <QStyleOptionFocusRect>
#include <QPaintEvent>
#include <QFocusEvent>
#include <QMenu>
#include <QPointer>

namespace augment {
enum class DockHeaderGlyph { Previous, Next, Flip, Knobs, More, Settings };

// Only used for Aftermarket-owned dock header controls. Original OBS buttons,
// docking behavior, stylesheet and palette remain untouched.
class DockHeaderButton final : public MotionToolButton {
public:
    explicit DockHeaderButton(DockHeaderGlyph glyph,QWidget *parent=nullptr)
        :MotionToolButton(parent),glyph_(glyph) {
        setProperty("aftermarket-header-button",true);
        setFixedSize(20,18);
        setAutoRaise(true);
        setFocusPolicy(Qt::StrongFocus);
        setToolButtonStyle(Qt::ToolButtonIconOnly);
        setCheckable(glyph==DockHeaderGlyph::Flip||glyph==DockHeaderGlyph::Knobs);
    }
    void fitTitleHeight(int available){setFixedHeight(qBound(1,available,18));}
    // The button stays in the native layout and tab chain. Only its
    // presentation is concealed; other More buttons are unaffected.
    void setDockHoverReveal(bool enabled,bool managed=true){
        auto *current=managed?menu():nullptr;
        if(hoverReveal_==enabled&&managedOverflow_==managed&&observedMenu_==current)return;
        managedOverflow_=managed;
        hoverReveal_=enabled;setAmbientHover(managedOverflow_&&headerHovered_);
        disconnect(menuShown_);disconnect(menuHidden_);disconnect(menuDestroyed_);
        observedMenu_=current;
        menuOpen_=current&&current->isVisible();
        if(current){
            menuShown_=connect(current,&QMenu::aboutToShow,this,[this]{menuOpen_=true;update();});
            menuHidden_=connect(current,&QMenu::aboutToHide,this,[this]{menuOpen_=false;update();});
            menuDestroyed_=connect(current,&QObject::destroyed,this,[this]{menuOpen_=false;update();});
        }
        update();
    }
    // Inactive native dock tabs reserve their slot but have no visible or
    // interactive overflow. A click there must reach the native tab.
    void setTabActive(bool active){
        if(tabActive_==active)return;
        tabActive_=active;
        setAttribute(Qt::WA_TransparentForMouseEvents,!active);
        setFocusPolicy(active?Qt::StrongFocus:Qt::NoFocus);
        if(!active&&hasFocus())clearFocus();
        update();
    }
    void setHeaderHovered(bool hovered){
        if(headerHovered_==hovered)return;
        headerHovered_=hovered;setAmbientHover(managedOverflow_&&hovered);update();
    }
protected:
    bool event(QEvent *e) override {
        if(e->type()==QEvent::FocusIn){
            const auto reason=static_cast<QFocusEvent*>(e)->reason();
            if(reason!=Qt::PopupFocusReason)keyboardFocus_=reason!=Qt::MouseFocusReason;
        }else if(e->type()==QEvent::FocusOut){
            if(static_cast<QFocusEvent*>(e)->reason()!=Qt::PopupFocusReason)keyboardFocus_=false;
        }else if(e->type()==QEvent::MouseButtonPress)keyboardFocus_=false;
        const bool result=MotionToolButton::event(e);
        if(e->type()==QEvent::FocusIn||e->type()==QEvent::FocusOut||
           e->type()==QEvent::Enter||e->type()==QEvent::Leave||
           e->type()==QEvent::MouseButtonPress||e->type()==QEvent::MouseButtonRelease)update();
        return result;
    }
    void paintEvent(QPaintEvent *event) override {
        if(!tabActive_)return;
        // Only the permanent menu-bar settings shortcut uses the actual
        // theme's native icon and button face; keep the compact header
        // fallback for themes without a settings glyph.
        if(glyph_==DockHeaderGlyph::Settings&&!icon().isNull()){
            QToolButton::paintEvent(event);return;
        }
        if(hoverReveal_&&!headerHovered_&&!underMouse()&&!menuOpen_&&
           !(hasFocus()&&keyboardFocus_)&&!isDown())return;
        QPainter painter(this);
        if(hoverReveal_&&headerHovered_&&!underMouse()&&!menuOpen_&&!hasFocus()&&!isDown())painter.setOpacity(qBound(.35,feedbackAmount()/6.,1.));
        if(managedOverflow_&&!hoverReveal_&&!headerHovered_&&!underMouse()&&!menuOpen_&&!hasFocus()&&!isDown())
            painter.setOpacity(.55);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto pal=palette();
        const auto group=isEnabled()?QPalette::Active:QPalette::Disabled;
        const auto titleInk=parentWidget()?parentWidget()->property("aftermarket-title-ink").value<QColor>():QColor{};
        QColor foreground=titleInk.isValid()?titleInk:pal.color(group,QPalette::ButtonText);
        const QColor accent=pal.color(group,QPalette::Highlight);
        const QColor base=pal.color(group,QPalette::Button);
        const bool active=isCheckable()&&isChecked();
        const int feedback=qRound(feedbackAmount());
        const auto face=QRectF(rect()).adjusted(1.2,1.2,-1.2,-1.2);
        const auto radius=shapeRadius(face);
        if(softTouchMaterialEnabled()){
            const auto material=materialSurface(this,group);
            if(titleInk.isValid())foreground=materialInk(pal.color(group,QPalette::ButtonText),material,4.5);
            paintSoftSurface(painter,face,material,isDown()||active,radius);
            if(isEnabled())paintBuriedLight(painter,face,accent,active?1.:feedback/36.,radius);
        }else if(active||feedback>0){
            painter.setPen(QPen(active?accent:pal.color(group,QPalette::Mid),
                                active?1.0:0.7));
            const auto surface=paletteBlend(base,accent,feedback);
            if(titleInk.isValid())foreground=materialInk(pal.color(group,QPalette::ButtonText),surface,4.5);
            painter.setBrush(surface);
            painter.drawRoundedRect(face,radius,radius);
        }
        const qreal cx=width()/2.0,cy=height()/2.0;
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(active?accent:foreground,1.45,Qt::SolidLine,
                            Qt::RoundCap,Qt::RoundJoin));
        switch(glyph_){
        case DockHeaderGlyph::Previous:
        case DockHeaderGlyph::Next: {
            const int direction=glyph_==DockHeaderGlyph::Previous?-1:1;
            const QPointF tip(cx+direction*3,cy);
            painter.drawLine(QPointF(cx-direction*3,cy-4),tip);
            painter.drawLine(tip,QPointF(cx-direction*3,cy+4));
            break;
        }
        case DockHeaderGlyph::Flip:
            // Two stacked faces; checked accent identifies the routing face.
            painter.drawRoundedRect(QRectF(cx-6.5,cy-5.5,9.5,9.5),1.5,1.5);
            painter.drawRoundedRect(QRectF(cx-2.5,cy-2.5,9.5,9.5),1.5,1.5);
            painter.drawLine(QPointF(cx+1,cy+4.6),QPointF(cx+4.7,cy+4.6));
            break;
        case DockHeaderGlyph::More:
            painter.setPen(Qt::NoPen);
            painter.setBrush(active?accent:foreground);
            for(int dy=-4;dy<=4;dy+=4)
                painter.drawEllipse(QPointF(cx,cy+dy),1.3,1.3);
            break;
        case DockHeaderGlyph::Settings: {
            // Eight compact gear teeth, matching the rounded line glyphs.
            constexpr double pi=3.141592653589793;
            QPainterPath outline;
            for(int i=0;i<32;++i){
                const qreal angle=(i-1.5)*pi/16;
                const qreal radius=(i%4==1||i%4==2)?7.0:5.4;
                const QPointF point(cx+radius*std::cos(angle),cy+radius*std::sin(angle));
                if(i==0)outline.moveTo(point);else outline.lineTo(point);
            }
            outline.closeSubpath();
            painter.setPen(QPen(foreground,1.15,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            painter.drawPath(outline);
            painter.drawEllipse(QPointF(cx,cy),2.2,2.2);
            break;
        }
        case DockHeaderGlyph::Knobs: {
            painter.drawEllipse(QPointF(cx,cy),5.5,5.5);
            painter.drawLine(QPointF(cx,cy),QPointF(cx+3.2,cy-3.2));
            painter.drawPoint(QPointF(cx-7.5,cy+4));
            painter.drawPoint(QPointF(cx+7.5,cy-4));
            break;
        }
        }
        if(hasFocus()){
            QStyleOptionFocusRect option;
            option.initFrom(this);
            option.rect=rect().adjusted(3,3,-3,-3);
            option.backgroundColor=base;
            style()->drawPrimitive(QStyle::PE_FrameFocusRect,&option,&painter,this);
        }
    }
private:
    DockHeaderGlyph glyph_;
    QPointer<QMenu> observedMenu_;
    QMetaObject::Connection menuShown_,menuHidden_,menuDestroyed_;
    bool tabActive_=true;
    bool managedOverflow_=false,hoverReveal_=false,headerHovered_=false,menuOpen_=false,keyboardFocus_=false;
};
}
