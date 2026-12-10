#pragma once
#include <QDialog>
#include <QJsonObject>
#include <QPoint>
#include <QStringList>
#include <QVector>
#include <memory>
#include <functional>
class QWidget;
class QAction;
namespace augment {
class Controller;
class Panels;
class PropertySections;
class RowStripes;
class MenuBarCompact;
class ActionStrip;
class DockLayouts;
class CueDeck;
struct ActionSnapshot {
    QString text, objectName;
    bool checkable=false, custom=false, visible=false, enabled=false, nativeIcon=false;
    QString scopeMenuName;
    QStringList scopeLabels;
    int depth=0;
    bool checked=false, separator=false, hasSubmenu=false;
    QString selectedChoice;
    bool eligible() const;
};
struct WidgetSnapshot {
    QString type, objectName, ancestry, geometry, accessibility;
    QString menuObjectName, mixerSource;
    QStringList menuLabels;
    QVector<ActionSnapshot> actions,allActions;
    int selected=-1;
    bool isMenu=false;
    bool valid() const {return !type.isEmpty();}
};
WidgetSnapshot inspectWidget(QWidget *widget, const QPoint &globalPosition);
WidgetSnapshot inspectAt(const QPoint &globalPosition);
QJsonObject selectorFor(const WidgetSnapshot &, int row, bool scopeMenu);
class Inspector final : public QDialog {
public:
    explicit Inspector(Controller &controller, QWidget *parent=nullptr, Panels *panels=nullptr,
                       PropertySections *sections=nullptr,
                       std::function<bool(bool)> mixerToggle={}, RowStripes *rowStripes=nullptr,
                       MenuBarCompact *compactBar=nullptr,ActionStrip *actionStrip=nullptr,
                       DockLayouts *layouts=nullptr,CueDeck *cues=nullptr,
                       std::function<void(QWidget*)> checkpoints={},
                       std::function<void()> openCollectionManager={},
                       std::function<void(const QString&)> openSettings={});
    ~Inspector() override;
    void capture(const WidgetSnapshot &snapshot);
    bool selectCueDeck();
protected:
    void reject() override;
    bool eventFilter(QObject *, QEvent *) override;
private:
    struct Ui;
    std::unique_ptr<Ui> ui;
    void startPick();
    void stopPick();
    void updatePickCountdown();
    void restoreAfterPick();
    void selectRow(int row);
    void updatePreview();
    void save();
};
}
