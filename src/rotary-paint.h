#pragma once
#include "material-shape.h"
#include <QPainter>
#include <QApplication>
#include <QPainterPath>
#include <QPalette>
#include <QWidget>
#include <QVector>
#include <cmath>

namespace augment {
inline QVector<QColor> rotaryThemeColors(const QPalette &palette,QPalette::ColorGroup group=QPalette::Active){
    const auto accent=palette.color(group,QPalette::Highlight);
    return {accent,accent.lighter(155),palette.color(group,QPalette::Link),accent};
}
inline QColor rotaryMutedAccent(const QColor &surface,const QColor &accent){
    return QColor::fromRgbF(surface.redF()*.58+accent.redF()*.42,
        surface.greenF()*.58+accent.greenF()*.42,surface.blueF()*.58+accent.blueF()*.42);
}
inline QConicalGradient rotaryThemeGradient(const QPointF &center,const QPalette &palette,QPalette::ColorGroup group){
    QConicalGradient gradient(center,225);
    const auto colors=rotaryThemeColors(palette,group);
    for(int i=0;i<colors.size();++i)gradient.setColorAt(double(i)/(colors.size()-1),colors.at(i));
    return gradient;
}
// Use a centered square in logical pixels, regardless of host aspect ratio.
inline QRectF rotarySquare(const QRectF &available,qreal maximum,qreal inset){
    const qreal side=qMin(maximum,qMin(available.width(),available.height()))-2*inset;
    if(side<8)return {};
    return QRectF(available.center()-QPointF(side/2.,side/2.),QSizeF(side,side));
}
inline double rotaryDragDistance(const QPointF &delta){return delta.x()-delta.y();}

// Colorway advertises this optional material in its resolved QSS. Keep
// ordinary OBS themes unchanged. QString shares the stylesheet storage,
// so the unchanged paint path doesn't rescan the full stylesheet.
inline bool softTouchMaterialEnabled(){
    static QString previous;
    static bool enabled=false;
    if(!qApp)return false;
    const auto current=qApp->styleSheet();
    if(current!=previous){
        previous=current;
        enabled=current.contains(QStringLiteral("/* colorway-soft-touch-v1:"));
    }
    return enabled;
}
inline QColor materialMix(const QColor &a,const QColor &b,qreal amount){
    return QColor::fromRgbF(a.redF()*(1-amount)+b.redF()*amount,
        a.greenF()*(1-amount)+b.greenF()*amount,a.blueF()*(1-amount)+b.blueF()*amount);
}
// QSS gives transparent native sliders and docks transparent palette
// background roles. Resolve an actual opaque backing surface instead of
// treating transparent black as a pigment. Keep the original ink/accent.
inline QColor materialBackingColor(const QWidget *widget,QPalette::ColorGroup group,QPalette::ColorRole role){
    for(auto *w=widget;w;w=w->parentWidget()){
        const auto color=w->palette().color(group,role);
        if(color.isValid()&&color.alpha()==255)return color;
    }
    return QApplication::palette().color(group,role);
}
inline QColor materialSurface(const QWidget *widget,QPalette::ColorGroup group){
    return materialMix(materialBackingColor(widget,group,QPalette::Window),
                       materialBackingColor(widget,group,QPalette::Button),.25);
}
// Compact, antialiased directional relief. No effects, extra widgets,
// offscreen buffers, or timers: paint entirely within the existing dial.
inline void paintSoftSurface(QPainter &p,const QRectF &face,const QColor &surface,bool pressed,qreal radius=-1){
    if(!face.isValid())return;
    if(radius>=0)radius=shapeRadius(face,radius);
    const bool dark=surface.lightnessF()<.5;
    const auto high=materialMix(surface,Qt::white,dark?.18:.48);
    const auto low=materialMix(surface,Qt::black,dark?.38:.19);
    const qreal diameter=qMin(face.width(),face.height());
    const qreal edge=qBound(.6,diameter*.065,1.7);
    QLinearGradient rim(face.topLeft(),face.bottomRight());
    rim.setColorAt(0,pressed?low:high);
    rim.setColorAt(.48,surface);
    rim.setColorAt(1,pressed?high:low);
    p.save();p.setPen(Qt::NoPen);
    // A bounded contact shoulder gives raised rubber a soft edge against
    // its panel. Three nested vector fills approximate a short falloff;
    // no blur buffer, effect object, cache or extra animation is needed.
    // A depressed control loses its outer relief completely.
    if(!pressed){
        const qreal spread=qBound(.65,diameter*.065,1.7);
        for(int i=3;i>=1;--i){
            const qreal extension=spread*i/3.;
            const auto shoulder=face.adjusted(-extension,-extension,extension,extension);
            auto upper=high,lower=low;
            upper.setAlphaF((4-i)*.065);
            lower.setAlphaF((4-i)*.10);
            QLinearGradient contact(shoulder.topLeft(),shoulder.bottomRight());
            contact.setColorAt(0,upper);contact.setColorAt(1,lower);
            p.setBrush(contact);
            if(radius<0)p.drawEllipse(shoulder);
            else p.drawRoundedRect(shoulder,radius+extension,radius+extension);
        }
    }
    p.setBrush(rim);
    if(radius<0)p.drawEllipse(face);else p.drawRoundedRect(face,radius,radius);
    const auto inner=face.adjusted(edge,edge,-edge,-edge);
    if(inner.isValid()){
        QPainterPath clip;
        if(radius<0)clip.addEllipse(inner);
        else clip.addRoundedRect(inner,qMax(0.,radius-edge),qMax(0.,radius-edge));
        p.setClipPath(clip,Qt::IntersectClip);
        p.fillRect(inner,surface);
        const auto diffuse=[&](QPointF center,QColor tone,qreal intensity){
            QRadialGradient light(center,diameter*.94);
            for(const auto &stop:{QPair<qreal,qreal>{0,1}, {.333,.607}, {.667,.135}, {1,.011}}){
                auto color=tone;color.setAlphaF(intensity*stop.second);light.setColorAt(stop.first,color);
            }
            p.fillRect(inner,light);
        };
        diffuse(inner.topLeft(),pressed?low:high,pressed?.62:.50);
        diffuse(inner.bottomRight(),pressed?high:low,pressed?.42:.48);
    }
    p.restore();
}

// Light diffused within a molded face, not a glow outside the widget.
inline void paintBuriedLight(QPainter &p,const QRectF &face,const QColor &accent,qreal strength,qreal radius){
    if(strength<=0||!face.isValid())return;
    radius=shapeRadius(face,radius);
    p.save();QPainterPath shape;shape.addRoundedRect(face,radius,radius);p.setClipPath(shape,Qt::IntersectClip);
    QRadialGradient light(face.center(),qMin(face.width(),face.height())*.69);
    auto tint=accent;tint.setAlphaF(qBound(0.,strength,1.)*.34);light.setColorAt(0,tint);
    tint.setAlphaF(qBound(0.,strength,1.)*.15);light.setColorAt(.48,tint);
    tint.setAlpha(0);light.setColorAt(1,tint);
    p.fillRect(face,light);p.restore();
}

// Shared gain, balance and encoder visual vocabulary. Geometry is relative
// to the available diameter; the caller supplies the value semantics and
// accent brush (which may be the existing animated gain gradient).
inline void paintRotaryFace(QPainter &p,const QRectF &ring,const QRectF &face,
                            const QPalette &palette,QPalette::ColorGroup group,
                            const QBrush &accent,double start,double sweep,
                            double activeStart,double activeSweep,double pointer,
                            double scale=1.0,bool compact=false,bool showPointer=true,bool pressed=false,const QWidget *owner=nullptr){
    const bool material=softTouchMaterialEnabled();
    if(material&&face.isValid())
        paintSoftSurface(p,face,owner?materialSurface(owner,group):materialMix(palette.color(group,QPalette::Window),
            palette.color(group,QPalette::Button),.25),pressed);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(palette.color(group,QPalette::Mid),qMax(1.,3.*scale),Qt::SolidLine,Qt::RoundCap));
    p.drawArc(ring,qRound(start*16),qRound(sweep*16));
    p.setPen(QPen(accent,qMax(1.5,3.5*scale),Qt::SolidLine,Qt::RoundCap));
    if(std::abs(activeSweep)>.01)p.drawArc(ring,qRound(activeStart*16),qRound(activeSweep*16));
    if(!face.isValid())return;
    if(!material) {
        p.setPen(QPen(palette.color(group,QPalette::Mid),qMax(.65,scale)));
        p.setBrush(palette.color(group,QPalette::Button));p.drawEllipse(face);
    }
    if(!showPointer)return;
    constexpr double pi=3.141592653589793;
    const auto rad=pointer*pi/180.;
    const QPointF direction(std::cos(rad),-std::sin(rad));
    p.setPen(QPen(palette.color(group,QPalette::ButtonText),qMax(1.15,2.*scale),Qt::SolidLine,Qt::RoundCap));
    p.drawLine(face.center()+direction*(face.width()*(compact?.05:.13)),face.center()+direction*(face.width()*(compact?.41:.37)));
}
}
