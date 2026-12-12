#pragma once
#include <QObject>
#include "health-resources.h"
#include <QPointer>
#include <QTimer>
#include <QStringList>
#include <QHash>
#include <QMargins>
#include <functional>
#include <optional>
#include <cstdint>
class QMainWindow;
class QToolButton;
class QLineEdit;
namespace augment {
struct HealthMicrophone {
    uint32_t slot=0;
    QString uuid,name,collection;
    bool operator==(const HealthMicrophone &other)const{
        return slot==other.slot&&uuid==other.uuid&&name==other.name&&collection==other.collection;
    }
};
struct TriageCallbacks {
    std::function<void()> openDiagnostics,openOutputMonitor,openHistoricalStorage;
    std::function<bool(const HealthMicrophone&)> unmuteMicrophone;
};
struct HealthSample {
    uint64_t rendered=0,renderMissed=0,encoded=0,encodeSkipped=0;
    bool valid=true,stream=false,reconnecting=false;
    uintptr_t streamId=0;
    uint64_t networkDropped=0;
    std::optional<double> obsCpu,systemCpu,gpu,renderBudget,congestion;
    QString gpuLabel;
    std::optional<GpuMemorySample> gpuMemory;
    std::optional<uint64_t> recordingFreeBytes;
    bool recording=false;
    QStringList mutedMicrophones,mediaIssues;
    QList<HealthMicrophone> microphoneTargets;
};
class HealthPolicy {
public:
    QStringList update(const HealthSample&);
    void setDiskWarningGiB(int value){diskWarningGiB_=qBound(1,value,1000);states_.remove("Recording disk space");}
    int diskWarningGiB()const{return diskWarningGiB_;}
    bool micWarnings()const{return micWarnings_;}
    void setMicWarnings(bool value){micWarnings_=value;states_.remove("Microphone muted");}
    void reset(){previous_.reset();states_.clear();}
private:
    struct State {int high=0,hold=0;};
    QHash<QString,State> states_;
    int diskWarningGiB_=5;
    bool micWarnings_=false;
    std::optional<HealthSample> previous_;
};
enum class HealthPlacement {StatusBar=0,MenuBar=1,Both=2,CommandField=3};
class HealthStats final:public QObject {
public:
    using Provider=std::function<HealthSample()>;
    HealthStats(QMainWindow*,QString settingsPath,Provider,bool automatic=true);
    ~HealthStats() override;
    bool enabled()const{return enabled_;}
    bool setEnabled(bool);
    HealthPlacement placement()const{return placement_;}
    bool setPlacement(HealthPlacement);
    int diskWarningGiB()const{return policy_.diskWarningGiB();}
    bool setDiskWarningGiB(int value);
    bool micWarnings()const{return policy_.micWarnings();}
    bool setMicWarnings(bool value);
    void setTriageCallbacks(TriageCallbacks callbacks){callbacks_=std::move(callbacks);}
    void poll();
    void setCommandField(QLineEdit *);
protected:
    bool eventFilter(QObject *,QEvent *)override;
private:
    QPointer<QMainWindow> main_;
    QPointer<QToolButton> button_,menuButton_;
    QPointer<QLineEdit> commandField_;
    QMargins commandMargins_;
    void layoutCommandAlert();
    QToolButton *makeButton(const QString&);
    void placeButtons();
    void syncVisibility();
    void refreshMenuGeometry();
    bool alert_=false;
    HealthPlacement placement_=HealthPlacement::CommandField;
    QTimer timer_;
    QString settingsPath_;
    Provider provider_;
    HealthPolicy policy_;
    TriageCallbacks callbacks_;
    HealthSample latestSample_;
    QStringList activeReasons_;
    bool enabled_=true,automatic_=true;
};
}
