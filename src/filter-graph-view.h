#pragma once
#include "filter-graph-properties.h"
#include "property-presets.h"
#include <QGraphicsView>
#include <QSet>
#include <QHash>
#include <QStringList>
#include <QRectF>
#include <QElapsedTimer>
#include <QColor>
#include <functional>
#include <memory>
namespace augment {
struct FilterGraphRow {
 QString id,name,type;
 bool enabled;
 bool asynchronous=false;
 uint32_t media=0;
 bool operator==(const FilterGraphRow&o)const{return id==o.id&&name==o.name&&type==o.type&&enabled==o.enabled&&asynchronous==o.asynchronous&&media==o.media;}
};
class FilterGraphView final:public QGraphicsView {
public:
 explicit FilterGraphView(QWidget *parent,QString layoutFile);
 ~FilterGraphView() override;
 std::function<void(const QString&,const QString&)> select;
 std::function<void(const QString&,const QString&,bool)> bypass;
 std::function<void(const QString&,const QString&,const QString&,const QByteArray&)> actionButton;
 std::function<void(const QString&,const QString&,const QString&,const QVariant&,const QByteArray&)> edit;
 std::function<void(const QString&)> openNative;
 std::function<void(const QString&,const QString&,const QStringList&,int)> reorder;
 std::function<void(const QString&,const QString&,int,const QString&,const QByteArray&)> bindAux;
 void setNativeOutputPreview(QWidget *display);
 void setChain(const QString&owner,const QString&name,const QList<FilterGraphRow>&rows,const QString&selection,uint32_t sourceMedia);
 void refreshSettings();
 void openFilterPicker();
 void toggleMinimap();
 std::function<void(bool)> minimapChanged;
 std::function<void(const QString&,const QString&)> addFilter;
 std::function<void(const QString&,const QString&)> removeFilter;
 void reload(){queueRebuild();}
 void setSelected(const QString&id);
 void zoomBy(double ratio);
 void actualSize();
 std::function<void(double)> zoomChanged;
 void fitWidth();
 void fitAll();
 void setOverview(bool enabled);
 void focusSelected();
 void setHorizontal(bool);
 void setFreeLayout(bool);
 void resetLayout();
 void tidyLayout();
 std::function<void(const QString&)> layoutFeedback;
protected:
 void drawBackground(QPainter*,const QRectF&)override;
 void wheelEvent(QWheelEvent*)override;
 void resizeEvent(QResizeEvent*)override;
 void changeEvent(QEvent*)override;
 void mousePressEvent(QMouseEvent*)override;
 void contextMenuEvent(QContextMenuEvent*)override;
 void mouseDoubleClickEvent(QMouseEvent*)override;
 void mouseMoveEvent(QMouseEvent*)override;
 void mouseReleaseEvent(QMouseEvent*)override;
 void keyPressEvent(QKeyEvent*)override;
 void drawForeground(QPainter*,const QRectF&)override;
 void hideEvent(QHideEvent*)override;
 void showEvent(QShowEvent*)override;
private:
 class OutputPreview;
 std::unique_ptr<OutputPreview> outputPreview_;
 void setOutputPreview(bool enabled);
 class MiniMap;
 MiniMap*minimap_=nullptr;
 bool minimapEnabled_=false;
 void updateMinimap();
 QString owner_,name_,selected_;
 qreal cardWidth_=278;
 bool widthDirty_=false;
 void updateResponsiveWidth();
 QList<FilterGraphRow> rows_;
 QSet<QString> collapsed_,expanded_,overviewExpanded_;
 bool overview_=false;
 bool showsSettings(const QString&id,int count)const;
 bool allSettings(const QString&id)const;
 QHash<QString,QByteArray> revisions_;
 QHash<QString,FilterGraphSettings> models_;
 QHash<QString,QWidget*> cards_;
 bool autoFit_=true,queued_=false,horizontal_=false,rebuilding_=false;
 PropertyPresets layouts_;
 QHash<QString,QPointF> positions_;
 QHash<QString,QColor> nodeColors_;
 QHash<QString,QColor> readNodeColors()const;
 void setNodeColor(const QString&owner,const QString&id,const QColor&color);
 bool freeLayout_=false,placing_=false;
 QPointF placementOrigin_,placementPreview_,placementStart_;
 QString layoutType()const;
 void loadLayout();
 bool saveLayout();
 QHash<QString,QRectF> bounds_;
 QList<QRectF> anchors_;
 bool placementClear(const QString&id,const QPointF&pos)const;
 bool navigationExpanded_=false;
 void centerCanvas(QPointF center);
 void zoomAt(double ratio,QPoint position);
 void resetCanvasExtent();
 bool middlePanning_=false;
 Qt::MouseButton panButton_=Qt::NoButton;
 QPoint panLast_,middleStart_;
 QString middleHeader_;
 bool middleMoved_=false;
 QString headerAt(QPoint pos)const;
 void setNodeExpanded(const QString&id,bool checked);
 uint32_t sourceMedia_=0;
 QHash<QString,QPointF> ports_;
 QHash<QString,QGraphicsEllipseItem*> portItems_;
 void updatePortHighlights();
 QHash<QString,QList<FilterGraphAuxSlot>> auxiliary_;
 QElapsedTimer auxRefresh_;
 bool auxDestination(const QString&from,const QString&to,QString&filter,int&slot,QString&source)const;
 bool compatibleWire(const QString&from,const QString&to)const;


 QString wireTag_,wireHover_;
 QPointF wireCursor_;
 QString portAt(QPoint)const;
 bool wireDestination(const QString&from,const QString&to,QString&id,int&destination)const;
 QString dragId_,dragOwner_;
 QStringList dragOrder_;
 int dropIndex_=-1;
 QPoint dragStart_;
 QString titleAt(QPoint)const;
 QString nodeAt(QPoint)const;
 void beginNodeDrag(const QString&,QMouseEvent*);
 void beginPan(QMouseEvent*);
 void focusNode(const QString&);
 void cancelDrag();
 void rebuild(bool retainCards=false,const QSet<QString>&discard={});
 QWidget *makePropertyForm(QWidget *parent,const QString &id,const FilterGraphSettings &model);
 void queueRebuild(const QSet<QString>&discard={});
 QSet<QString> queuedDiscard_;
 bool queuedFull_=false;
 QWidget *makeAuxRows(QWidget *parent,const QString &id,const QList<FilterGraphAuxSlot>&slots);
 void syncSettings(const QString &force={},const QSet<QString>&auxChanged={});
 void queueSettingsSync(const QString &id);
};
}
