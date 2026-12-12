#pragma once
#include <exception>
#include <thread>
#include <utility>

namespace augment::detail {
// Tap calls this before registering an audio callback. A failed launch
// leaves the tap unattached; diagnostics happen on the constructing thread.
template<class Launch,class Report>
bool startLoudnessWorker(std::thread &worker,Launch &&launch,Report &&report){
    if(worker.joinable()){report("worker already running");return false;}
    try {
        worker=std::forward<Launch>(launch)();
        if(worker.joinable())return true;
        report("worker did not start");
    }catch(const std::exception &error){
        report(error.what());
    }catch(...){
        report("unknown exception");
    }
    return false;
}
}
