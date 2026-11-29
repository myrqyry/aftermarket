#pragma once
#include <QRectF>
#include <QtGlobal>

namespace augment {
// Logical-pixel counterparts to Colorway's shape roles. Never exceed the
// short side of a compact control, and do not change its hit rectangle.
inline constexpr qreal shapeSmall=8.;
inline constexpr qreal shapeMedium=9.;
inline constexpr qreal shapePanel=12.;
inline qreal shapeRadius(const QRectF &rect,qreal desired=shapeSmall){
    return qMax(0.,qMin(desired,qMin(rect.width(),rect.height())/2.));
}
}
