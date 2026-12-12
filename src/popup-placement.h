#pragma once
#include "shared-qt/popup-geometry.hpp"
#include <QApplication>
#include <QDialog>
#include <QElapsedTimer>
#include <QEvent>
#include <QPointer>
#include <QScreen>
#include <QWindow>
#include <QWidget>
namespace augment {
inline QRect globalRect(const QWidget *w){return QRect(w->mapToGlobal(QPoint()),w->size());}
inline QScreen *anchorScreen(const QWidget *w){
    if(!w)return nullptr;
    if(auto *screen=QGuiApplication::screenAt(globalRect(w).center()))return screen;
    return w->screen();
}
using loam::qt::anchoredPopup;
inline QPoint clampPopup(QPoint point,QSize size,const QRect &work){
    return loam::qt::clampPopupOrigin(point,size,work);
}
// An application-level fallback for ordinary QWidget dialogs. Never reparent
// QObject trees, move docks/projectors, override native menus, or continually
// chase a window after the user moves it. Explicitly placed dialogs keep their
// location. Native platform file choosers are still owned by Qt/the OS.
class DialogPlacement {
    QPointer<QWidget> lastOrigin;
    QElapsedTimer originAge;
public:
    void handle(QObject *object,QEvent *event){
        auto *widget=qobject_cast<QWidget*>(object);if(!widget)return;
        if(event->type()==QEvent::MouseButtonPress||event->type()==QEvent::KeyPress){
            auto *window=widget->window();
            if(window&&window->isVisible()&&window->windowType()!=Qt::Popup&&window->windowType()!=Qt::ToolTip){lastOrigin=widget;originAge.restart();}
            return;
        }
        if(event->type()!=QEvent::Show)return;
        auto *dialog=qobject_cast<QDialog*>(widget);
        if(!dialog||!dialog->isWindow()||dialog->windowType()==Qt::Popup||dialog->windowType()==Qt::ToolTip||dialog->testAttribute(Qt::WA_Moved)||dialog->isMaximized()||dialog->isFullScreen())return;
        auto *handle=dialog->windowHandle();
        if(!handle)return;
        QWidget *anchor=dialog->parentWidget();
        const bool orphan=!anchor&&!handle->transientParent();
        if(!anchor&&orphan&&lastOrigin&&originAge.isValid()&&originAge.elapsed()<3000&&lastOrigin->isVisible())anchor=lastOrigin;
        if(!anchor||anchor->window()==dialog||!anchor->isVisible())return;
        auto *owner=anchor->window();auto *screen=anchorScreen(anchor);
        if(!owner||!screen||!owner->windowHandle())return;
        if(orphan)handle->setTransientParent(owner->windowHandle());
        const QRect work=screen->availableGeometry(),frame=dialog->frameGeometry();
        if(!orphan&&work.contains(frame))return;
        const QPoint desired=globalRect(anchor).center()-QPoint(frame.width()/2,frame.height()/2);
        dialog->move(clampPopup(desired,frame.size(),work));
    }
};
}
