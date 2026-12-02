#pragma once
#include "material-shape.h"
#include "shared-color/qt-color.hpp"
#include <QPainter>
#include <QApplication>
#include <QPainterPath>
#include <QPalette>
#include <QWidget>
#include <QVector>
#include <cmath>

namespace augment {
// Fit palette-derived pigments to their actual surface. A common pole
// keeps interpolated gradient stops on the same side of the background.
inline double materialLuminance(const QColor &c){return color::luminance(c);}
inline double materialContrast(const QColor &a,const QColor &b){return color::contrast(a,b);}
inline QColor materialInk(const QColor &seed,const QColor &surface,double minimum,bool commonPolarity=false){
    const auto bg=materialLuminance(surface);
    const QColor pole=(1.05/(bg+.05)>(bg+.05)/.05)?Qt::white:Qt::black;
    auto passes=[&](const QColor &c){
        const auto l=materialLuminance(c);
        return (qMax(l,bg)+.05)/(qMin(l,bg)+.05)>=minimum &&
            (!commonPolarity||(l>bg)==(pole==QColor(Qt::white)));
    };
    auto opaque=seed.toRgb();opaque.setAlpha(255);
    if(passes(opaque))return opaque;
    // Search a hue-preserving path toward the contrast pole, fitting
    // each candidate into SDR sRGB before testing the actual 8-bit ink.
    // Keep the passing endpoint even if quantization makes the path
    // locally non-monotonic. Only repair colors that need it.
    const auto seedLch=color::Math::to_lch(color::Math::to_lab(color::rgb(opaque)));
    const double target=pole==QColor(Qt::white)?1.:0.;
    QColor best=pole;
    double lo=0,hi=1;
    for(int i=0;i<9;++i){
        const double t=(lo+hi)/2;
        const auto mapped=color::Math::fit({seedLch.l+(target-seedLch.l)*t,
            seedLch.c*(1-t),seedLch.h});
        if(!mapped)break;
        const auto candidate=color::quantized(*mapped);
        if(passes(candidate)){hi=t;best=candidate;}else lo=t;
    }
    return best;
}
// Keep the idle track visible but quieter than the active value arc.
inline QColor materialTrackInk(const QColor &seed,const QColor &surface){
    const auto ink=materialInk(seed,surface,1.65,true);
    if(materialContrast(ink,surface)<=1.8)return ink;
    auto mix=[&](double t){return QColor(
        qRound(surface.red()*(1-t)+ink.red()*t),
        qRound(surface.green()*(1-t)+ink.green()*t),
        qRound(surface.blue()*(1-t)+ink.blue()*t));};
    double lo=0,hi=1;
    for(int i=0;i<9;++i){
        const double t=(lo+hi)/2;
        if(materialContrast(mix(t),surface)>=1.65)hi=t;else lo=t;
    }
    return mix(hi);
}
inline QVector<QColor> rotaryThemeColors(const QPalette &palette,QPalette::ColorGroup group=QPalette::Active){
    const auto accent=palette.color(group,QPalette::Highlight);
    return {accent,accent.lighter(155),palette.color(group,QPalette::Link),accent};
}
inline QColor rotaryMutedAccent(const QColor &surface,const QColor &accent){
    return QColor::fromRgbF(surface.redF()*.58+accent.redF()*.42,
        surface.greenF()*.58+accent.greenF()*.42,surface.blueF()*.58+accent.blueF()*.42);
}
inline QConicalGradient rotaryThemeGradient(const QPointF &center,const QPalette &palette,QPalette::ColorGroup group,const QColor &surface={}){
    QConicalGradient gradient(center,225);
    auto colors=rotaryThemeColors(palette,group);
    if(surface.isValid())for(auto &color:colors)color=materialInk(color,surface,3.2,true);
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
// Directional material relief. Opposing offset contact lobes belong outside
// a raised face; a recessed face receives only a narrow clipped inner rim.
// Fixed-size vector layers approximate the falloff without allocating blur
// buffers, effects, or scheduling extra frames.
inline void paintSoftSurface(QPainter &p,const QRectF &face,const QColor &surface,bool pressed,qreal radius=-1){
    if(!face.isValid())return;
    if(radius>=0)radius=shapeRadius(face,radius);
    const bool dark=surface.lightnessF()<.5;
    const auto high=materialMix(surface,Qt::white,dark?.22:.52);
    const auto low=materialMix(surface,Qt::black,dark?.42:.24);
    const qreal diameter=qMin(face.width(),face.height());
    const auto shape=[&](const QRectF &r,qreal delta){
        QPainterPath path;
        if(!r.isValid())return path;
        if(radius<0)path.addEllipse(r);
        else {const auto corner=shapeRadius(r,qMax(0.,radius+delta));path.addRoundedRect(r,corner,corner);}
        return path;
    };
    const auto outline=shape(face,0);
    p.save();p.setPen(Qt::NoPen);
    if(!pressed){
        // Pair two displaced shoulders along the shared upper-left light
        // axis. Outer layers are faint, inner layers have stronger contact.
        const qreal spread=qMin(diameter*.08,1.8);
        for(int i=4;i>=1;--i){
            const qreal extent=spread*i/4.;
            const qreal offset=spread*.36;
            for(int direction:{-1,1}){
                const auto delta=QPointF(direction*offset,direction*offset);
                const auto rect=face.translated(delta).adjusted(-extent,-extent,extent,extent);
                auto tint=direction<0?high:low;
                tint.setAlphaF((5-i)*(direction<0?(dark?.032:.06):.055));
                p.fillPath(shape(rect,extent),tint);
            }
        }
    }
    p.fillPath(outline,surface);
    // Localize the shade at the edge. A wide, short control gets a shallow
    // well just like a circular one. The centre is always its original
    // palette material, not the sum of two full-face gradients.
    const qreal depth=qMin(diameter*(pressed?.18:.105),pressed?3.5:2.2);
    if(depth>0){
        p.setClipPath(outline,Qt::IntersectClip);
        for(int i=4;i>=1;--i){
            const qreal inset=depth*i/4.;
            const auto inside=shape(face.adjusted(inset,inset,-inset,-inset),-inset);
            QPainterPath band=outline;
            band.setFillRule(Qt::OddEvenFill);
            band.addPath(inside);
            QLinearGradient rim(0,0,1,1);
            rim.setCoordinateMode(QGradient::ObjectBoundingMode);
            auto upper=pressed?low:high,lower=pressed?high:low;
            upper.setAlphaF((5-i)*.09);
            lower.setAlphaF((5-i)*.09);
            auto clear=surface;clear.setAlpha(0);
            rim.setColorAt(0,upper);
            rim.setColorAt(.48,clear);
            rim.setColorAt(.52,clear);
            rim.setColorAt(1,lower);
            p.fillPath(band,rim);
        }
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
    const auto backing=material&&owner?materialBackingColor(owner,group,QPalette::Window):palette.color(group,QPalette::Window);
    const auto surface=material?(owner?materialSurface(owner,group):materialMix(backing,palette.color(group,QPalette::Button),.25)):QColor{};
    if(material&&face.isValid())paintSoftSurface(p,face,surface,pressed);
    const auto track=material?materialTrackInk(palette.color(group,QPalette::Mid),backing):palette.color(group,QPalette::Mid);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(track,qMax(1.,3.*scale),Qt::SolidLine,Qt::RoundCap));
    p.drawArc(ring,qRound(start*16),qRound(sweep*16));
    const auto valueBrush=material&&accent.style()==Qt::SolidPattern?QBrush(materialInk(accent.color(),backing,3.2,true)):accent;
    p.setPen(QPen(valueBrush,qMax(1.5,3.5*scale),Qt::SolidLine,Qt::RoundCap));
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
    const auto pointerInk=material?materialInk(palette.color(group,QPalette::ButtonText),surface,3.2):palette.color(group,QPalette::ButtonText);
    p.setPen(QPen(pointerInk,qMax(1.15,2.*scale),Qt::SolidLine,Qt::RoundCap));
    p.drawLine(face.center()+direction*(face.width()*(compact?.05:.13)),face.center()+direction*(face.width()*(compact?.41:.37)));
}
}
