#pragma once
#include <QWidget>
#include <QJsonObject>
#include <functional>
class QComboBox;
class QSpinBox;
class QLineEdit;
class QPushButton;
class QLabel;
namespace augment {
class Controller;
class SurfaceTextureEditor final : public QWidget {
public:
    explicit SurfaceTextureEditor(Controller &,QWidget *parent=nullptr);
    QJsonObject settings() const{return draft_;}
    QJsonObject baseline() const{return baseline_;}
    bool dirty() const{return draft_!=baseline_;}
    void acceptSaved(const QJsonObject &settings);
    void refreshChoices();
    std::function<void()> changed;
private:
    Controller &controller_;
    QJsonObject draft_,baseline_;
    QStringList patterns_;
    QString role_;
    QComboBox *surface_,*mode_,*layer_,*pattern_,*rotation_;
    QSpinBox *strength_,*scale_;
    QLineEdit *ink_;
    QPushButton *add_,*remove_,*up_,*down_;
    QLabel *preview_,*hint_;
    QWidget *layerControls_;
    bool loading_=false;
    QJsonObject currentRole() const;
    QJsonObject defaultLayer() const;
    void setRole(const QJsonObject &);
    void loadRole(int selectedLayer=0);
    void loadLayer();
    void editLayer();
    void updatePreview();
    void changeLayerOrder(int delta);
};
}
