#pragma once
#include <QObject>
#include <QPointer>
#include <QDialog>
#include <functional>
class QMenu;
namespace augment {
// Optional HyperDSP consumer. Exact public parent/private filter UUIDs;
// no plugin load dependency, hidden filters or duplicated DSP state.
class NativeSurroundControls final:public QObject {
public:
    explicit NativeSurroundControls(QObject* parent=nullptr):QObject(parent){}
    ~NativeSurroundControls() override;
    void populate(QMenu* menu,const QString& parentUuid,QWidget* window,std::function<void()> persist);
    QDialog* dialog()const{return dialog_.data();}
private:
    QPointer<QDialog> dialog_;
    QString owner_,filter_;
};
}
