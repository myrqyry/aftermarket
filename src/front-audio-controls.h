#pragma once
#include <QObject>
#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <memory>
#include <functional>
class QWidget;
class QMenu;
class QToolButton;
class QTimer;
namespace augment {
struct AudioPropertyState {
    QString id,name;
    double balance=0.5; // native libobs balance [0,1], 0.5=center
    int offsetMs=0;
    bool stereo=true;
};
// Reversible per-source controls embedded into the EXISTING OBS Audio Mixer.
// No native fader is replaced; exact UUID identities and native setters apply.
class FrontAudioControls final:public QObject {
public:
    using Query=std::function<QList<AudioPropertyState>()>;
    using SetPan=std::function<bool(const QString &,double)>;
    using SetOffset=std::function<bool(const QString &,int)>;
    FrontAudioControls(QString settingsFile,Query query,SetPan pan,SetOffset offset,
                       std::function<void()> persist={},QObject *parent=nullptr);
    ~FrontAudioControls() override;
    bool attach(QWidget *nativeMixer);
    void detach();
    void setChangeProvider(std::function<quint64()> provider);
    void refresh();
    bool setKnobs(bool value);
    bool knobs()const;
    int rowCount()const;
    QStringList channelOrder()const;
    // Program scene UUID; empty while the collection is changing.
    void setOrderScene(const QString &uuid);
    void populateSettingsMenu(QMenu *menu);
    using ChannelMenuExtension=std::function<void(QMenu*,const QString&)>;
    void setChannelMenuExtension(ChannelMenuExtension extension);
    bool setMenuButton(QToolButton *button);
    bool setFooterHost(QWidget *host);
    enum class AdjustmentPhase { Before, Applied, Finished };
    using AdjustmentHistory=std::function<void(const QString &,bool,AdjustmentPhase)>;
    void setAdjustmentHistory(AdjustmentHistory observer);
private:
    bool eventFilter(QObject *watched,QEvent *event) override;
    struct State;
    std::unique_ptr<State> state;
};
}
