#include "dock-attach-retry.h"
#include <QtGlobal>
#include <QPointer>
namespace augment {
DockAttachRetry::DockAttachRetry(std::function<bool()> attach,int max,int interval,QObject *parent)
    :QObject(parent),attach_(std::make_shared<std::function<bool()>>(std::move(attach))),maxAttempts_(qMax(1,max)){
    timer_.setSingleShot(true);
    timer_.setInterval(qMax(5,interval));
    connect(&timer_,&QTimer::timeout,this,[this]{attemptNow();});
}
bool DockAttachRetry::start(){
    if(pending_||attempting_||!*attach_)return false;
    attempts_=0;
    pending_=true;
    return attemptNow();
}
bool DockAttachRetry::attemptNow(){
    if(!pending_||attempting_||!*attach_)return false;
    timer_.stop();
    ++attempts_;
    // Attachment can dispatch nested GUI events, including disable or
    // teardown. Keep the callable alive independently and never rearm
    // a canceled/deleted retry. Reject recursive attempts on this lane.
    QPointer<DockAttachRetry> alive(this);
    const auto attach=attach_;
    attempting_=true;
    const bool attached=(*attach)();
    if(!alive)return false;
    attempting_=false;
    if(!pending_)return false;
    if(attached){pending_=false;return true;}
    if(attempts_>=maxAttempts_){pending_=false;return false;}
    timer_.start();
    return false;
}
void DockAttachRetry::cancel(){pending_=false;timer_.stop();}
bool DockAttachRetry::pending() const{return pending_;}
int DockAttachRetry::attempts() const{return attempts_;}
}
