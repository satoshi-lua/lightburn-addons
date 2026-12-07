#include "../src/swap_positions.h"
#include <cassert>
#include <iostream>
#include <limits>

using namespace swap_positions;
static bool close(double a,double b){return std::abs(a-b)<1e-5;}
static Bounds shifted(Bounds b,std::array<float,2> d){b.x+=d[0];b.y+=d[1];return b;}
static void check(Bounds a,Bounds b) {
 auto p=plan(a,b);auto movedA=shifted(a,p.moves[0]),movedB=shifted(b,p.moves[1]);
 auto ca=center(movedA),cb=center(movedB);
 assert(close(ca.x,p.centers[1].x)&&close(ca.y,p.centers[1].y));
 assert(close(cb.x,p.centers[0].x)&&close(cb.y,p.centers[0].y));
 assert(movedA.width==a.width&&movedA.height==a.height&&movedB.width==b.width&&movedB.height==b.height);
 auto back=plan(movedA,movedB);auto restoredA=shifted(movedA,back.moves[0]),restoredB=shifted(movedB,back.moves[1]);
 assert(close(restoredA.x,a.x)&&close(restoredA.y,a.y)&&close(restoredB.x,b.x)&&close(restoredB.y,b.y));
 assert(p.moves[0][0]==-p.moves[1][0]&&p.moves[0][1]==-p.moves[1][1]);
}
int main() {
 check({0,0,10,20},{100,80,40,5}); // Different sizes: centers, not top-lefts.
 check({-150,-40,70,10},{20,-110,30,143}); // Upright design and horizontal fixture.
 check({127.125,100.25,31.5,99.75},{-12.5,45.25,80.25,15.5});
 check({0,0,0,80},{100,100,30,0}); // Open vector paths may have zero width/height.
 assert(plan({0,0,20,20},{5,5,10,10}).unchanged());
 // A translated rotated vector/group retains all internal offsets.
 std::array<Point,3> points{{{10,0},{0,10},{-10,0}}};auto p=plan({-10,0,20,10},{80,50,40,20});
 auto before=points;for(auto& v:points){v.x+=p.moves[0][0];v.y+=p.moves[0][1];}
 for(size_t i=1;i<points.size();i++){assert(close(points[i].x-points[0].x,before[i].x-before[0].x));assert(close(points[i].y-points[0].y,before[i].y-before[0].y));}
 for(auto invalid:{Bounds{0,0,-1,2},Bounds{0,0,1,std::numeric_limits<double>::infinity()},Bounds{std::numeric_limits<double>::quiet_NaN(),0,1,2}}){bool caught=false;try{plan(invalid,{0,0,1,1});}catch(const std::exception&){caught=true;}assert(caught);}
 assert(nativeMoveAllowed(2,0)&&!nativeMoveAllowed(2,2));
 assert(!nativeMoveAllowed(3,8)&&nativeMoveAllowed(10,8));
 std::cout<<"PASS: swapping unequal centers, negative/fractional coordinates, guide dimensions, unchanged centers, rigid translation, invalid bounds and native movement flags\n";
}
