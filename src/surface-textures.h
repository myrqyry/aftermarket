#pragma once
#include <QObject>
#include <QJsonObject>
#include <QImage>
#include <QStringList>
#include <QTemporaryDir>
#include <memory>
namespace augment {
// Opt-in QSS slots, not arbitrary selectors. No theme files are ever written.
class SurfaceTextures final : public QObject {
public:
    SurfaceTextures();
    ~SurfaceTextures() override;
    static QImage preview(const QJsonObject &role);
    static bool valid(const QJsonValue &value);
    QStringList roles() const;
    QStringList patterns() const;
    bool preflight(const QJsonObject &,QString *error) const;
    void configure(const QJsonObject &,bool enabled);
    void refresh();
protected:
    bool eventFilter(QObject *,QEvent *) override;
private:
    QJsonObject settings_;
    QString base_,applied_;
    std::unique_ptr<QTemporaryDir> tiles_;
    bool enabled_=false,applying_=false,queued_=false;
    QString nativeSheet() const;
    void restore();
};
}
