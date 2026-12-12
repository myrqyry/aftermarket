#pragma once

#include <QByteArray>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QList>
#include <functional>
#include <optional>
#include <QMap>
#include <QSize>

class QMainWindow;
class QWidget;

namespace augment {
class Panels;
class DockDimensions;
struct DockLayoutPreview {
    bool docked=false;
    QString mode="auto";
    bool operator==(const DockLayoutPreview &other)const{return docked==other.docked&&mode==other.mode;}
};
struct DockLayoutExtras {
    QMap<QString,QSize> locks;
    QStringList collapsed;
    std::optional<DockLayoutPreview> preview;
    bool operator==(const DockLayoutExtras &other)const{return locks==other.locks&&collapsed==other.collapsed&&preview==other.preview;}
};
struct DockLayoutSnapshot {
    QString id;
    QString name;
    QStringList requiredDocks;
    QByteArray state;
    std::optional<DockLayoutExtras> extras;
};

class DockLayouts final {
public:
    explicit DockLayouts(QString configPath, QMainWindow *main);
    QList<DockLayoutSnapshot> snapshots() const { return presets_; }
    void setAdapters(Panels *panels,DockDimensions *dimensions);
    bool reload();
    QString capture(const QString &name);
    bool replace(const QString &id);
    bool rename(const QString &id, const QString &name);
    bool remove(const QString &id);
    bool restore(const QString &id);
    bool undo();
    bool canUndo() const { return undoState_.has_value(); }
    QWidget *createPage(QWidget *owner,std::function<void(QWidget*)> checkpoints={},
                     std::function<void()> openCollectionManager={},std::function<void()> changed={});
private:
    bool write(const QList<DockLayoutSnapshot> &snapshots) const;
    QStringList dockIds() const;
    static bool validName(const QString &name);
    QString path_;
    QPointer<QMainWindow> main_;
    QList<DockLayoutSnapshot> presets_;
    std::optional<DockLayoutSnapshot> liveSnapshot()const;
    bool canApply(const DockLayoutSnapshot &snapshot)const;
    bool apply(const DockLayoutSnapshot &snapshot);
    QPointer<Panels> panels_;
    QPointer<DockDimensions> dimensions_;
    std::optional<DockLayoutSnapshot> undoState_;
};
} // namespace augment
