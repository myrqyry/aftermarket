#pragma once
#include "gradient.h"
#include "rotary-paint.h"
#include <QWidget>
#include <QJsonArray>
#include <QPainter>

namespace augment {
// Paint the same palette as the mixer, without a stylesheet, fixed-size
// pixmap, animation clock, or mutation of the live OBS preview.
class PalettePreview final : public QWidget {
public:
    explicit PalettePreview(QWidget *parent):QWidget(parent){
        setObjectName("aftermarket-settings-palette-preview");
        setAccessibleName("Gradient palette preview");
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        setMinimumHeight(22);setMaximumHeight(28);
    }
    void setPattern(const QString &pattern){pattern_=pattern;update();}
    void setScale(int scale){scale_=scale;update();}
    void setDither(bool enabled,int strength,const QString &pattern,int pixelSize=1,int colorStep=GradientSpec::defaultDitherColorStep){dither_=enabled;ditherStrength_=strength;ditherPattern_=pattern;ditherPixelSize_=pixelSize;ditherColorStep_=colorStep;update();}
    void setColors(const QString &text){
        QJsonArray array;
        if(!text.trimmed().isEmpty())
            for(const auto &part:text.split(','))array.append(part.trimmed());
        GradientSpec spec;
        valid_=GradientSpec::parse(QJsonObject{{"colors",array}},spec);
        colors_=spec.colors;
        setProperty("validPalette",valid_);update();
    }
protected:
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.setRenderHint(QPainter::SmoothPixmapTransform);
        const auto rect=QRectF(this->rect()).adjusted(.5,.5,-.5,-.5);
        p.setPen(palette().color(QPalette::Mid));
        if(!valid_){
            p.setBrush(palette().color(QPalette::Base));p.drawRoundedRect(rect,5,5);
            p.setPen(palette().color(QPalette::Text));
            p.drawText(rect,Qt::AlignCenter,"Invalid palette");return;
        }
        auto colors=colors_.isEmpty()?rotaryThemeColors(palette()):colors_;
        QLinearGradient brush(rect.topLeft(),rect.topLeft()+QPointF(rect.width()*scale_/100.,0));
        brush.setSpread(QGradient::RepeatSpread);
        brush.setStops(gradientPatternStops(colors,pattern_,.2));
        const bool enabled=dither_&&ditherStrength_>0;
        auto paint=isSpatialGradient(pattern_)?spatialGradientBrush(colors,pattern_,.2,rect,scale_,enabled):QBrush(brush);
        if(enabled)paint=ditheredGradientBrush(paint,rect,devicePixelRatioF(),ditherStrength_,ditherPattern_,ditherPixelSize_,ditherColorStep_);
        p.setBrush(paint);p.drawRoundedRect(rect,5,5);
    }
private:
    QString pattern_="flow";
    int scale_=100;
    bool valid_=true,dither_=false;
    int ditherStrength_=100,ditherPixelSize_=1,ditherColorStep_=GradientSpec::defaultDitherColorStep;
    QString ditherPattern_="bayer8";
    QVector<QColor> colors_;
};
}
