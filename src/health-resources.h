#pragma once
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QString>
#include <optional>
#include <cstdint>
#include <chrono>
namespace augment {
// Device-wide dedicated memory, not OBS-owned allocations or GPU load.
struct GpuMemorySample {
    uint64_t usedBytes=0,totalBytes=0;
    QString label;
    bool valid()const{return totalBytes>0&&usedBytes<=totalBytes;}
    double percent()const{return valid()?100.*double(usedBytes)/double(totalBytes):0.;}
};
struct ResourceSample {std::optional<GpuMemorySample> gpuMemory;std::optional<double> cpu,gpu;QString gpuLabel;std::optional<uint64_t> recordingFreeBytes;};
class HealthResources final:public QThread {
public:
    ~HealthResources()override{stop();}
    void stop();
    ResourceSample latest(const QString &recordingDirectory = {});
protected:
    void run()override;
private:
    QMutex mutex_;
    QWaitCondition wake_;
    bool stopping_=false;
    ResourceSample latest_;
    QString recordingDirectory_,sampledDirectory_;
    std::chrono::steady_clock::time_point sampled_{};
};
}
