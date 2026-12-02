#pragma once
#include "perceptual-color.hpp"
#include <QColor>

namespace augment::color {
namespace Math = starter::runtime::color;
inline Math::Rgb rgb(const QColor &c){
    return {Math::clamp(c.redF()),Math::clamp(c.greenF()),Math::clamp(c.blueF())};
}
inline QColor quantized(Math::Rgb c){
    return QColor(Math::byte(c.r),Math::byte(c.g),Math::byte(c.b));
}
inline double luminance(const QColor &c){return Math::luminance(rgb(c));}
inline double contrast(const QColor &a,const QColor &b){return Math::contrast(rgb(a),rgb(b));}
}
