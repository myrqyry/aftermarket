#pragma once
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QString>
#include <optional>
#include <cstdint>
#include <chrono>
namespace augment {
struct ResourceSample {std::optional<double> cpu,gpu;QString gpuLabel;std::optional<uint64_t> recordingFreeBytes;};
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
