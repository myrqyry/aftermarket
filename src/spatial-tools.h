#pragma once
#include <QObject>
#include <QPointer>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include <QWidget>
#include <QColor>
#include <QTimer>
#include <functional>
class QToolButton;
class QLabel;
namespace augment {
enum class SpatialMode { Edit, Region, Arrow, Ink, Eyedropper };
struct SpatialMark { SpatialMode mode; QVector<QPointF> points; QColor color{Qt::white}; bool operator==(const SpatialMark &o)const{return mode==o.mode&&points==o.points&&color==o.color;} };
QRectF spatialCanvas(QSize canvas,QSize viewport,qreal dpr);
class SpatialTools final : public QObject {
public:
    using CanvasProvider=std::function<QSize()>;
    using Publish=std::function<bool(const QVector<SpatialMark>&,QSize,bool)>;
    using Sample=std::function<void(QPointF,std::function<void(QColor)>)>;
    SpatialTools(QWidget *bar,QWidget *preview,CanvasProvider canvas,bool surfaceSupported,Publish publish={},Sample sample={},QString settingsPath={});
    ~SpatialTools() override;
    const QVector<SpatialMark>& marks() const {return objects;}
    const QVector<SpatialMark>& liveMarks() const {return liveObjects;}
    QColor color()const{return inkColor;}
    bool expanded()const{return expanded_;}
    bool setExpanded(bool expanded);
    void reset();
    void setColor(QColor);
protected:
    bool eventFilter(QObject *,QEvent *) override;
private:
    void select(SpatialMode);
    void sync();
    void cancelStroke();
    void repaintLayer();
    void publishLive(bool force=false);
    void selectLayer(bool live);
    QVector<SpatialMark>& selectedMarks(){return liveSelected?liveObjects:objects;}
    QPointF normalized(QPointF,const QRectF&)const;
    QPointer<QWidget> bar,preview,shell,rail,layer;
    QPointer<QToolButton> draw,edit,region,arrow,ink,undo,clear,studio,live,air,pick,colorButton;
    QPointer<QLabel> status;
    CanvasProvider canvas;
    Publish publisher;
    Sample sampler;
    QString settingsPath_;
    bool expanded_=false;
    QColor inkColor{Qt::white};
    quint64 colorEpoch=0;
    bool liveSelected=false,liveVisible=false,liveDirty=false;
    QSize liveCanvas;
    QPointer<QWidget> chooser;
    bool supported=false,ownedPress=false,nativePress=false,strokeValid=false;
    SpatialMode mode=SpatialMode::Edit;
    QVector<SpatialMark> objects,liveObjects;
    SpatialMark stroke{SpatialMode::Region,{}};
    QRectF strokeRect;
    QSize strokeCanvas,markCanvas;
    QTimer timer;
};
}
