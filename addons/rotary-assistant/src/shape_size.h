#pragma once

#include <cmath>
#include <stdexcept>

namespace rotary_shape_check {

enum class Axis { x, y };

struct Bounds {
 double x, y, width, height;
};

inline double extent(const Bounds& bounds, Axis axis) {
 if(!std::isfinite(bounds.x)||!std::isfinite(bounds.y)||
    !std::isfinite(bounds.width)||!std::isfinite(bounds.height)||
    bounds.width<0||bounds.height<0)
  throw std::invalid_argument("Invalid shape bounds");
 return axis==Axis::x?bounds.width:bounds.height;
}

inline double excess(double size, double maximum) {
 if(!std::isfinite(maximum)||maximum<=0)
  throw std::invalid_argument("Invalid maximum shape size");
 return size>maximum?size-maximum:0.;
}

} // namespace rotary_shape_check
