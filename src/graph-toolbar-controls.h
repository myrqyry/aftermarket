#pragma once
#include <QPushButton>
#include <QStyle>
#include <QIcon>
#include <QString>

namespace augment {
// Use the same class selectors and resource fallback as OBS's own toolbar.
// Theme QSS (including Colorway) supplies the actual asset and button states.
// No copied icons or hard-coded theme colors.
inline void graphController(QPushButton *button,const QString &tip,const QString &asset={}){
    button->setAutoDefault(false);
    button->setDefault(false);
    button->setToolTip(tip);
    button->setAccessibleName(tip);
    button->setProperty("class",asset.isEmpty()?QString("btn-tool"):QString("btn-tool icon-")+asset);
    if(!asset.isEmpty()){
        const auto fallback=QIcon(":/res/images/"+asset+".svg");
        if(!fallback.isNull())button->setIcon(fallback);
    }
    button->style()->unpolish(button);
    button->style()->polish(button);
    button->updateGeometry();
}
inline void graphDirection(QPushButton *button,bool horizontal){
    button->setText(horizontal?"Horizontal":"Vertical");
    graphController(button,horizontal?"Horizontal flow · switch to vertical":"Vertical flow · switch to horizontal",
                    horizontal?"layout-horizontal":"layout-vertical");
}
inline void graphZoomReadout(QPushButton *button,double scale){
    // Keep very small fit-all scales distinguishable from zero.
    const int percent=qRound(scale*100.);
    const auto value=percent<1?QString("<1%"):QString::number(percent)+"%";
    if(button->text()!=value)button->setText(value);
}
}
