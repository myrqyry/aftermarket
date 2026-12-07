#pragma once
#include "spatial-tools.h"
#include <memory>
namespace augment {
void registerSpatialOutput();
class SpatialOutput final {
public:
    SpatialOutput();
    ~SpatialOutput();
    void sample(QPointF,std::function<void(QColor)>);
    bool publish(const QVector<SpatialMark>& marks,QSize canvas,bool enabled);
private:
    struct State;
    std::unique_ptr<State> state;
};
}
