#pragma once
#include "audio-patchbay.h"
struct obs_source;
namespace augment {
struct ObsRouting {
    static void setHistoryEnabled(bool enabled);
    static void setWatchEnabled(bool enabled);
    static quint64 generation();
    static void syncWatch(const QList<obs_source*> &sources);
    static QVector<RouteSource> list();
    static bool deviceMonitoringAvailable();
    static QVector<DeviceDestination> deviceDestinations();
    static bool setDeviceParameter(const QString &uuid,const QString &device,DeviceParameter parameter,double value);
    static bool setDeviceSend(const QString &uuid,const QString &device,bool connected);
    static bool toggleTrack(const QString &uuid,int track);
    static bool setTrack(const QString &uuid,int track,bool connected);
    static bool monitorOnlyAvailable();
    static bool setMonitoring(const QString &uuid,int mode);
};
}
