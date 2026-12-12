// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QtGlobal>

namespace loam::qt {
// Use elapsed time, not a queue of frames. Skip intermediate work after a
// delayed GUI tick and always admit the endpoint exactly once. The owner
// chooses the interval to match the cost and cadence of its animation.
constexpr int motionFrameIntervalMs=33;
struct MotionFrameBudget {
    explicit MotionFrameBudget(int interval=motionFrameIntervalMs):interval_(qMax(1,interval)){}
    void reset(){last=0;}
    static int steps(int duration,int interval=motionFrameIntervalMs){return qMax(1,duration/qMax(1,interval));}
    bool advance(int elapsed,int duration){
        const int count=steps(duration,interval_);
        const int step=duration<=0||elapsed>=duration?count:
            qBound(0,int(qint64(qMax(0,elapsed))*count/duration),count);
        if(step<=last)return false;
        last=step;return true;
    }
    double progress(int duration)const{return double(last)/steps(duration,interval_);}
private:
    int interval_,last=0;
};
} // namespace loam::qt
