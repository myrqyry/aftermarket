#pragma once
#include <QObject>
#include <QPointer>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include <QWidget>
#include <QTimer>
#include <functional>
class QToolButton;
class QLabel;
namespace augment {
enum class SpatialMode { Edit, Region, Arrow, Ink };
struct SpatialMark { SpatialMode mode; QVector<QPointF> points; bool operator==(const SpatialMark &o)const{return mode==o.mode&&points==o.points;} };
QRectF spatialCanvas(QSize canvas,QSize viewport,qreal dpr);
class SpatialTools final : public QObject {
public:
    using CanvasProvider=std::function<QSize()>;
    SpatialTools(QWidget *bar,QWidget *preview,CanvasProvider canvas,bool surfaceSupported);
    ~SpatialTools() override;
    const QVector<SpatialMark>& marks() const {return objects;}
    void reset();
protected:
    bool eventFilter(QObject *,QEvent *) override;
private:
    void select(SpatialMode);
    void sync();
    void cancelStroke();
    void repaintLayer();
    QPointF normalized(QPointF,const QRectF&)const;
    QPointer<QWidget> bar,preview,rail,layer;
    QPointer<QToolButton> edit,region,arrow,ink,undo,clear;
    QPointer<QLabel> status;
    CanvasProvider canvas;
    bool supported=false,ownedPress=false,nativePress=false,strokeValid=false;
    SpatialMode mode=SpatialMode::Edit;
    QVector<SpatialMark> objects;
    SpatialMark stroke{SpatialMode::Region,{}};
    QRectF strokeRect;
    QSize strokeCanvas,markCanvas;
    QTimer timer;
};
}
