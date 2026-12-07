#pragma once
#include "name_logo.h"
#include <cstdint>
#include <optional>

namespace name_logo {
struct VectorState {
 Matrix transform{};
 Bounds box{};
};
struct ArtworkState {
 std::string name,fontFamily,storedFont,storedStyle;
 // Authored text properties. Font metrics and outline caches are excluded.
 std::array<std::uint32_t,8> textProperties{};
 std::array<unsigned char,9> textOptions{};
 Matrix textTransform{};
 VectorState logo;
 std::optional<VectorState> guide;
};
enum class ArtworkChange {None,Name,Typography,TextPosition,Logo,Guide};

inline bool matchesTransform(const Matrix& lhs,const Matrix& rhs) {
 for(std::size_t i=0;i<lhs.size();++i) {
  const double tolerance=i<4?0.00001:0.001;
  if(!std::isfinite(lhs[i])||!std::isfinite(rhs[i])||std::abs(double(lhs[i])-rhs[i])>tolerance)return false;
 }
 return true;
}
inline bool matchesVector(const VectorState& lhs,const VectorState& rhs) {
 constexpr double mm=.001;
 const auto& a=lhs.box;const auto& b=rhs.box;
 return valid(a)&&valid(b)&&matchesTransform(lhs.transform,rhs.transform)&&
  std::abs(a.x-b.x)<=mm&&std::abs(a.y-b.y)<=mm&&
  std::abs(a.width-b.width)<=mm&&std::abs(a.height-b.height)<=mm;
}
inline ArtworkChange artworkChange(const ArtworkState& expected,const ArtworkState& current) {
 if(expected.name!=current.name)return ArtworkChange::Name;
 if(expected.fontFamily!=current.fontFamily||expected.storedFont!=current.storedFont||
    expected.storedStyle!=current.storedStyle||expected.textProperties!=current.textProperties||
    expected.textOptions!=current.textOptions)return ArtworkChange::Typography;
 if(!matchesTransform(expected.textTransform,current.textTransform))return ArtworkChange::TextPosition;
 if(!matchesVector(expected.logo,current.logo))return ArtworkChange::Logo;
 if(bool(expected.guide)!=bool(current.guide)||(expected.guide&&!matchesVector(*expected.guide,*current.guide)))return ArtworkChange::Guide;
 return ArtworkChange::None;
}
}
