#pragma once
#include <array>
#include <cmath>
#include <stdexcept>

namespace swap_positions {
struct Point {double x=0,y=0;};
struct Bounds {double x=0,y=0,width=0,height=0;};
inline bool valid(Point p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::abs(p.x)<=1e7&&std::abs(p.y)<=1e7;}
inline Point center(Bounds b) {
 if(!valid({b.x,b.y})||!std::isfinite(b.width)||!std::isfinite(b.height)||b.width<0||b.height<0)
  throw std::runtime_error("The selection has invalid bounds.");
 Point p{b.x+b.width/2,b.y+b.height/2};if(!valid(p))throw std::runtime_error("The selection center is out of range.");return p;
}
struct Plan {
 std::array<Point,2> centers;
 std::array<std::array<float,2>,2> moves;
 bool unchanged()const{return moves[0][0]==0&&moves[0][1]==0;}
};
inline Plan plan(Bounds a,Bounds b) {
 Plan result;result.centers={center(a),center(b)};
 auto dx=float(result.centers[1].x-result.centers[0].x),dy=float(result.centers[1].y-result.centers[0].y);
 result.moves={std::array<float,2>{dx,dy},std::array<float,2>{-dx,-dy}};return result;
}
inline bool nativeMoveAllowed(int type,unsigned char flags) {return !(flags&2)&&!(type==3&&(flags&8));}
}
