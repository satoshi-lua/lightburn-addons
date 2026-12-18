#include <cassert>
#include <limits>
#include "../src/shape_size.h"
#include "../src/test_pattern.h"

int main() {
 using namespace rotary_shape_check;
 constexpr double limit=40;
 const Bounds tall{-12,80,38,100};
 assert(excess(extent(tall,Axis::x),limit)==0);
 assert(excess(extent(tall,Axis::y),limit)==60);
 assert(excess(extent({0,0,40,40},Axis::x),limit)==0);
 assert(excess(extent({0,0,40.125,3},Axis::x),limit)==.125);
 assert(excess(extent({0,0,0,80},Axis::x),limit)==0);
 try {
  extent({0,0,-1,10},Axis::y);
  assert(false);
 }catch(const std::invalid_argument&) {}
 try {
  excess(20,std::numeric_limits<double>::quiet_NaN());
  assert(false);
 }catch(const std::invalid_argument&) {}

 const auto rows=testPattern(Axis::x,95.,100.);
 const auto columns=testPattern(Axis::y,95.,100.);
 for(size_t i=0;i<testLengths.size();++i) {
  assert(extent(rows[i],Axis::x)==testLengths[i]);
  assert(extent(columns[i],Axis::y)==testLengths[i]);
  assert(rows[i].x+rows[i].width/2.==95.);
  assert(columns[i].y+columns[i].height/2.==100.);
  assert(rows[i].height==2.&&columns[i].width==2.);
  if(i>0) {
   assert(std::abs(rows[i].y-(rows[i-1].y+rows[i-1].height)-1.2)<1e-9);
   assert(std::abs(columns[i].x-(columns[i-1].x+columns[i-1].width)-1.2)<1e-9);
  }
 }
}
