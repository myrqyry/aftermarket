#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QJsonArray>
#include <QIcon>
#include <QColor>
#include <memory>
#include <functional>
#include "audio-motion.h"
class QMenu;
namespace augment {
QString normalizeActionText(QString text);
QString submenuSelection(const QMenu *menu);
QString presetColorLabel(int index);
QStringList iconNames();
QIcon previewIcon(const QString &name, const QColor &color);
using Logger = std::function<void(const QString &)>;
class Controller final : public QObject {
public:
    explicit Controller(QString rulesFile, QObject *parent = nullptr, Logger logger = {},bool initialSafeMode=false);
    ~Controller() override;
    // Returns false without overwriting an invalid or unreadable file.
    void setRuntimeSafeMode(bool enabled);
    bool runtimeSafeMode() const;
    void setMeterProvider(MeterProvider);
    void setAudioProvider(AudioProvider provider,AudioReset reset={});
    QJsonObject textureSettings() const;
    QStringList textureRoles() const;
    QStringList texturePatterns() const;
    bool setTextureSettings(const QJsonObject &,QString *error=nullptr,const QJsonObject *expected=nullptr);
    void refreshTextures();
    QJsonObject gradientSettings() const;
    bool setGradientSettings(const QJsonObject &, QString *error = nullptr, const QJsonObject *expected = nullptr);
    bool hasHiddenRule(const QJsonObject &selector) const;
    bool setHiddenRule(const QJsonObject &selector,bool hidden,QString *error=nullptr);
    QJsonArray allHiddenRules() const;
    QJsonArray allCustomActions() const;
    QJsonArray hiddenRulesForMenu(const QString &menuName,const QStringList &labels) const;
    QJsonArray customActionsForMenu(const QString &menuName,const QStringList &labels) const;
    bool setCustomAction(const QJsonObject &entry,QString *error=nullptr);
    bool removeCustomAction(const QString &id,QString *error=nullptr);
    bool hasOverflowRule(const QJsonObject &selector) const;
    bool setOverflowRule(const QJsonObject &selector,bool enabled,QString *error=nullptr);
    bool showSubmenuSelections() const;
    bool setShowSubmenuSelections(bool enabled,QString *error=nullptr);
    bool modernTransformFrame() const;
    bool setModernTransformFrame(bool enabled,QString *error=nullptr);
    int tooltipWidth() const;
    bool setTooltipWidth(int width,QString *error=nullptr);
    int propertyColumns() const;
    int propertyColumnWidth() const;
    bool setPropertyColumnWidth(int width,QString *error=nullptr);
    bool setPropertyColumns(int mode,QString *error=nullptr);
    bool unifiedSourceEditor() const;
    bool setUnifiedSourceEditor(bool enabled,QString *error=nullptr);
    bool collapsiblePropertyGroups() const;
    bool setCollapsiblePropertyGroups(bool enabled,QString *error=nullptr);
    bool mixerBacksideEnabled() const;
    bool setMixerBacksideEnabled(bool enabled,QString *error=nullptr);
    QJsonObject listRowSettings() const;
    bool setListRowSettings(const QJsonObject &settings,QString *error=nullptr);
    bool compactMenusEnabled() const;
    bool setCompactMenus(bool enabled, QString *error = nullptr);
    bool hamburgerMenuBarEnabled() const;
    bool setHamburgerMenuBarEnabled(bool enabled,QString *error=nullptr);
    bool motionEnabled() const;
    // GUI animation ticks use last-good configuration, never disk reads.
    bool cachedMotionEnabled() const;
    // Diagnostic count of cache read attempts (excludes transactional edits).
    quint64 rulesFileReadCount() const;
    bool setMotionEnabled(bool enabled, QString *error = nullptr);
    bool saveRule(const QJsonObject &rule, QString *error = nullptr);
    bool removeRule(const QJsonObject &selector, QString *error = nullptr);
    QJsonObject effectiveRule(const QJsonObject &target, const QStringList &menuLabels) const;
protected:
    bool eventFilter(QObject *, QEvent *) override;
private:
    struct State;
    std::unique_ptr<State> state;
    void attach(QMenu *);
};
}
