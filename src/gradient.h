#pragma once
#include <QObject>
#include <QColor>
#include <QGradient>
#include <QBrush>
#include <QImage>
#include <QRect>
#include <QVector>
#include <QJsonObject>
#include <QStringList>
#include <memory>
#include "audio-motion.h"
class QWidget;
namespace augment {
struct GradientSpec {
    bool enabled=false, sliders=true, progress=true, audioReactive=false, meters=false, knobs=false, knobMeters=true, titlebars=false, titlebarFill=false, dither=false;
    QString pattern="flow",ditherPattern="bayer8";
    static constexpr int maxDitherPixelSize=16,maxDitherColorStep=32,defaultDitherColorStep=8;
    int ditherStrength=100,ditherPixelSize=1,ditherColorStep=defaultDitherColorStep;
    bool dithering()const{return dither&&ditherStrength>0;}
    static QStringList ditherPatterns();
    static QString ditherPatternLabel(const QString &);
    static QStringList patterns();
    static QString patternLabel(const QString &);
    static QString patternDescription(const QString &);
    static constexpr int maxPeriod=60000;
    static constexpr int maxTitlebarStrength=300;
    QStringList knobSources;
    static constexpr int minScale=50,maxScale=400;
    int period=1800,scale=100,titlebarStrength=100,accentStrength=100;
    QVector<QColor> colors;
    static bool parse(const QJsonValue &,GradientSpec &);
};
bool isSpatialGradient(const QString &pattern);
QImage gradientFieldImage(const QVector<QColor>& colors,const QString &pattern,double phase,int scale=100,bool highPrecision=false);
QBrush spatialGradientBrush(const QVector<QColor>& colors,const QString &pattern,double phase,const QRectF &rect,int scale=100,bool highPrecision=false);
QBrush ditheredGradientBrush(const QBrush&,const QRectF&,qreal dpr=1.,int strength=100,const QString &pattern=QStringLiteral("bayer8"),int pixelSize=1,int colorStep=1);
QGradientStops gradientPatternStops(QVector<QColor> colors,const QString &pattern,double phase);
QRect gradientFill(const QWidget *);
class GradientController final: public QObject {
public:
    explicit GradientController(QObject *parent=nullptr);
    ~GradientController() override;
    void setMeterProvider(MeterProvider);
    void setAudioProvider(AudioProvider,AudioReset);
    void configure(const GradientSpec &,bool motion);
protected:
    bool eventFilter(QObject *,QEvent *) override;
private:
    struct State;
    std::unique_ptr<State> state;
    void reconcile(QWidget *);
    void sync(QWidget *,bool frame=false);
    void refreshClock();
    void reconcileMeter(QWidget *);
    void syncMeter(QWidget *,double dt);
    void removeMeter(QWidget *);
};
}
