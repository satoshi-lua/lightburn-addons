#pragma once

#include <array>
#include "shape_size.h"

namespace rotary_shape_check {

inline constexpr std::array<double,6> testLengths{20,25,30,35,40,45};

inline std::array<Bounds,testLengths.size()> testPattern(Axis axis,double centerX,double centerY) {
 constexpr double thickness=2., pitch=3.2;
 constexpr double firstOffset=-pitch*(testLengths.size()-1)/2.;
 std::array<Bounds,testLengths.size()> pattern{};
 for(size_t i=0;i<pattern.size();++i) {
  const double length=testLengths[i], offset=firstOffset+i*pitch;
  if(axis==Axis::x)
   pattern[i]={centerX-length/2.,centerY+offset-thickness/2.,length,thickness};
  else
   pattern[i]={centerX+offset-thickness/2.,centerY-length/2.,thickness,length};
 }
 return pattern;
}

} // namespace rotary_shape_check
