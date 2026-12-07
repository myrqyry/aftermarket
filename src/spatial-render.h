#pragma once
#include "spatial-tools.h"
#include <QPainter>
#include <QPainterPath>
#include <QLineF>
namespace augment {
// Shared retained geometry renderer. The live adapter receives only live marks.
inline void paintSpatialMarks(QPainter &p,const QRectF &canvas,const QVector<SpatialMark> &marks){
    p.save();p.setRenderHint(QPainter::Antialiasing);p.setClipRect(canvas);
    const auto map=[&](QPointF v){return canvas.topLeft()+QPointF(v.x()*canvas.width(),v.y()*canvas.height());};
    const qreal width=qMax(1.,canvas.width()/320.);
    for(const auto &mark:marks){
        if(mark.points.size()<2)continue;
        const auto start=map(mark.points.first()),end=map(mark.points.last());
        p.setPen(QPen(mark.color,width,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);
        if(mark.mode==SpatialMode::Region){
            QColor fill=mark.color;fill.setAlpha(36);p.setBrush(fill);
            p.drawRoundedRect(QRectF(start,end).normalized(),width,width);
        }else if(mark.mode==SpatialMode::Arrow){
            p.drawLine(start,end);QLineF line(start,end);
            if(line.length()>1){
                const QPointF unit=(end-start)/line.length(),normal(-unit.y(),unit.x());
                p.drawLine(end,end-unit*width*6+normal*width*3);p.drawLine(end,end-unit*width*6-normal*width*3);
            }
        }else if(mark.mode==SpatialMode::Ink){
            QPainterPath path(start);for(const auto &v:mark.points)path.lineTo(map(v));p.drawPath(path);
        }
    }
    p.restore();
}
}
