#pragma once
#include "midi-control.h"
#include "native-action-bridge.h"
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QElapsedTimer>
#include <functional>
class QDialog;
class QComboBox;
class QLabel;
class QCheckBox;
class QListWidget;
class QPushButton;
namespace augment {
class MidiManager final:public QObject {
public:
    MidiManager(QString directory,NativeActionBridge &bridge);
    ~MidiManager() override;
    void setContext(const QString &collection,bool active);
    void suspend();
    void show(QWidget *parent);
    // Public control methods are also the path used by the native dialog.
    bool apply(const MidiBindingSet &);
    const MidiBindingSet &settings()const{return settings_;}
    QList<MidiDevice> devices()const{return input_.devices();}
    bool connected()const{return input_.connected();}
    void learn(MidiTarget target,QString identity,QString label);
    void poll();
private:
    void refreshUi(bool full=false);
    void panic();
    void stopInput();
    bool route(const MidiEvent &);
    void execute(const MidiMapping &,const MidiEvent &);
    QString path()const;
    QString directory_,collection_;
    NativeActionBridge &bridge_;
    MidiInput input_;
    MidiDispatch dispatch_;
    MidiBindingSet settings_;
    QTimer timer_;
    QElapsedTimer clock_;
    qint64 nextScan_=0,learnUntil_=0;
    unsigned generation_=0;
    bool active_=false,routeUsed_=false,wasConnected_=false,learning_=false;
    MidiMapping pending_{};
    QPointer<QDialog> dialog_;
    QComboBox *device_=nullptr,*target_=nullptr,*instrument_=nullptr;
    QCheckBox *enabled_=nullptr;
    QLabel *status_=nullptr;
    QListWidget *list_=nullptr;
};
}
