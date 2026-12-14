#include "../src/compensation.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main() {
 dtw::Parameters p{100,0,80,0,200,0,75};
 assert(dtw::compensation(0,p,true)==1);
 assert(dtw::compensation(100,p,true)==1.125);
 assert(dtw::compensation(200,p,true)==1.25);
 assert(dtw::compensation(p.offset,p,true)==1.09375);
 p.strength=0;
 for(double y:{0.,100.,200.})assert(dtw::compensation(y,p,true)==1.);
 p.strength=.5;
 assert(dtw::compensation(100,p,true)==1.0625);
 assert(dtw::compensation(200,p,true)==1.125);
 p.top=80;p.bottom=100;
 assert(std::abs(dtw::compensation(200,p,true)-.9)<1e-12);
 dtw::Parameters d{80,60,70,20,108,.49,0};
 assert(dtw::compensation(0,d,false)==1);
 assert(std::abs(dtw::compensation(74,d,false)-80./75)<1e-12);
 assert(std::abs(dtw::compensation(108,d,false)-80./70)<1e-12);
 for(double y:{0.,60.,68.,74.,88.,108.}) {
  d.strength=1;
  const double full=dtw::compensation(y,d,false);
  d.strength=0;
  assert(dtw::compensation(y,d,false)==1.);
  d.strength=.5;
  assert(std::abs(dtw::compensation(y,d,false)-(1.+full)/2)<1e-12);
 }
 d.top=70;d.bottom=80;
 assert(std::abs(dtw::compensation(108,d,false)-.9375)<1e-12);
 std::cout<<"PASS: native single/dual compensation, reference offset\n";
}
