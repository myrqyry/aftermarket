// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QRect>
#include <QSize>
#include <QtGlobal>

namespace loam::qt {
// All rectangles/points use global logical Qt coordinates, not physical
// pixels. The caller chooses the screen and usable client/work rectangle.
inline QSize fitPopupSize(QSize requested,const QRect &work,int margin=0)
{
    if(!work.isValid())return {};
    const int inset=qMax(0,margin);
    const auto fit=[inset](int requested,int extent){
        const int usable=int(qMax<qint64>(1,qint64(extent)-2*qint64(inset)));
        return qBound(1,requested,usable);
    };
    return {fit(requested.width(),work.width()),fit(requested.height(),work.height())};
}
inline QPoint clampPopupOrigin(QPoint point,QSize size,const QRect &work)
{
    if(!work.isValid())return point;
    const auto clamp=[](int value,int start,int end,int extent){
        const auto last=qMax<qint64>(start,qint64(end)-qMax(1,extent)+1);
        return int(qBound(qint64(start),qint64(value),last));
    };
    return {clamp(point.x(),work.left(),work.right(),size.width()),
            clamp(point.y(),work.top(),work.bottom(),size.height())};
}
// Prefer the positive side if it fits; otherwise select the greater space
// only when neither side fits. Equal insufficient space favors positive.
inline bool preferPositiveSide(int positive,int negative,int required)
{
    return positive>=required||(negative<required&&positive>=negative);
}
inline QRect anchoredPopup(const QRect &anchor,QSize size,const QRect &work,int gap=4)
{
    if(!work.isValid())return QRect(anchor.bottomLeft(),size);
    size=fitPopupSize(size,work);
    const int below=work.bottom()-anchor.bottom()-gap,above=anchor.top()-work.top()-gap;
    const bool down=preferPositiveSide(below,above,size.height());
    return QRect(clampPopupOrigin(QPoint(anchor.center().x()-size.width()/2,
        down?anchor.bottom()+1+gap:anchor.top()-gap-size.height()),size,work),size);
}
} // namespace loam::qt
