#pragma once
#include <QObject>
#include <QString>
#include <memory>
namespace augment {
class NativeFilterGraph final:public QObject {
public:
 explicit NativeFilterGraph(QString layoutFile);
 ~NativeFilterGraph() override;
protected:
 bool eventFilter(QObject*,QEvent*)override;
private:
 struct State;
 std::unique_ptr<State> state_;
 void scan();
 void schedule();
};
}
