#include "../src/presets.h"
#include <cassert>
#include <iostream>

int main() {
 using namespace dtw;
 const Parameters geometry{80,60,70,20,108,.49,4};
 const std::vector<GeometryPreset> geometryPresets{{"Termo \"cónico\"",geometry}};
 auto storedGeometry=decodePresets<GeometryPreset>(encodePresets(geometryPresets)+"corrupt row\n",
  [](const auto& entry){return validGeometry(entry.geometry);});
 assert(storedGeometry.size()==1 && storedGeometry.front().name==geometryPresets.front().name);
 const auto& saved=storedGeometry.front().geometry;
 assert(saved.top==80 && saved.upper==60 && saved.bottom==70 && saved.lower==20);
 assert(saved.height==108 && saved.curve==.49 && saved.offset==0);
 assert(saved.strength==1.);
 auto partialDual=geometry;
 partialDual.strength=.35;
 const auto dualProfiles=decodePresets<GeometryPreset>(
  encodePresets<GeometryPreset>({{"Partial dual",partialDual}})+"\"Legacy dual\" 80 60 70 20 108 .49\n",
  [](const auto& entry){return validGeometry(entry.geometry);});
 assert(dualProfiles.size()==2);
 assert(dualProfiles[0].geometry.strength==.35&&dualProfiles[0].geometry.curve==.49);
 assert(dualProfiles[1].geometry.strength==1.&&dualProfiles[1].geometry.curve==.49);
 Parameters partial{87,0,73,0,143,0,20,.45};
 auto amounts=decodePresets<GeometryPreset>(encodePresets<GeometryPreset>({{"Partial",partial}})+
  "\"Legacy\" 87 0 73 0 143 0   \n\"Zero\" 87 0 73 0 143 0 0\n\"Invalid\" 87 0 73 0 143 0 1.1\n\"Corrupt\" 87 0 73 0 143 0 text\n",
  [](const auto& entry){return validGeometry(entry.geometry);});
 assert(amounts.size()==3&&amounts[0].geometry.strength==.45&&amounts[1].geometry.strength==1.&&amounts[2].geometry.strength==0.);
 const double fullX=warpedX(20,0,100,partial,true);
 partial.strength=0;assert(warpedX(20,0,100,partial,true)==20);
 partial.strength=1;assert(std::abs(fullX-(20+.45*(warpedX(20,0,100,partial,true)-20)))<1e-12);

 const double wrapHeight=143.08046;
 Parameters wrap{87,0,73,0,143,0,0};
 assert(artworkFit(wrap,wrapHeight)==ArtworkFit::TooTall);
 wrap.height=147;
 wrap.offset=3.92;
 assert(artworkFit(wrap,wrapHeight)==ArtworkFit::OffsetOutside);
 wrap.offset=3.91;
 assert(artworkFit(wrap,wrapHeight)==ArtworkFit::Fits);
 Parameters missingTransition=geometry;
 missingTransition.height=80;
 assert(artworkFit(missingTransition,74)==ArtworkFit::InvalidGeometry);
 const Placement centerProfile{{127,100},Rotation::Clockwise};
 const Placement areaProfile{{127,100},Rotation::Clockwise,true};
 assert(canApply(true,std::nullopt,ArtworkFit::Fits));
 assert(!canApply(true,centerProfile,ArtworkFit::TooTall));
 assert(!canApply(false,std::nullopt,ArtworkFit::Fits));
 assert(canApply(false,centerProfile,ArtworkFit::TooTall));
 assert(!canApply(false,areaProfile,ArtworkFit::OffsetOutside));
 assert(canApply(false,areaProfile,ArtworkFit::Fits));
 const Point unwarpedA=placePoint({-30,0},{0,50},centerProfile,false);
 const Point unwarpedB=placePoint({30,100},{0,50},centerProfile,false);
 assert(unwarpedA.x-unwarpedB.x==100 && unwarpedB.y-unwarpedA.y==60);

 const std::vector<PositionPreset> positions{
  {"Rotary setup",{{135.123456789,-100},Rotation::Clockwise}},
  {"Second fixture",{{0,0},Rotation::Counterclockwise,true}}
 };
 const auto storedPositions=decodePresets<PositionPreset>(
  encodePresets(positions)+"\"Legacy fixture\" 20 30\n\"Legacy turn\" 20 30 90\n\"out of range\" 10000001 0\n\"bad angle\" 20 30 45\n",
  [](const auto& entry){return validPosition(entry.placement.center);});
 assert(storedPositions.size()==4 && storedPositions.front().name=="Rotary setup");
 assert(storedPositions[0].placement.center.x==positions[0].placement.center.x && storedPositions[0].placement.center.y==-100);
 assert(storedPositions[0].placement.rotation==Rotation::Clockwise);
 assert(storedPositions[1].placement.rotation==Rotation::Counterclockwise);
 assert(storedPositions[2].placement.rotation==Rotation::None);
 assert(storedPositions[1].placement.geometryReference);
 assert(!storedPositions[0].placement.geometryReference && !storedPositions[2].placement.geometryReference);
 assert(storedPositions[3].placement.rotation==Rotation::Clockwise && !storedPositions[3].placement.geometryReference);
 const auto upright=referenceSize(108,Rotation::None),sideways=referenceSize(108,Rotation::Clockwise);
 assert(upright.x==30 && upright.y==108 && sideways.x==108 && sideways.y==30);
 const double left=warpedX(-10,0,0,geometry,false),right=warpedX(10,0,100,geometry,false);
 assert(right>-left);
 const Point warpedCenter{(left+right)/2,50},target{135,100};
 const auto a=placePoint({left,0},warpedCenter,{target,Rotation::None},false);
 const auto b=placePoint({right,100},warpedCenter,{target,Rotation::None},false);
 assert(std::abs((a.x+b.x)/2-135)<1e-12 && a.y==50 && b.y==150);
 for(bool yUp:{false,true}) {
  const double clockwiseX=yUp?1.:-1.;
  assert(referenceRotation({clockwiseX,0},Rotation::None,yUp)==Rotation::Clockwise);
  assert(referenceRotation({-clockwiseX,0},Rotation::None,yUp)==Rotation::Counterclockwise);
  assert(referenceRotation({clockwiseX,0},Rotation::Clockwise,yUp)==Rotation::HalfTurn);
  assert(referenceRotation({-clockwiseX,0},Rotation::Clockwise,yUp)==Rotation::None);
  assert(referenceRotation({0,-1},Rotation::None,yUp)==Rotation::HalfTurn);
  assert(!referenceRotation({1,1},Rotation::None,yUp));
  const Point top{warpedCenter.x,yUp?100.:0.};
  const auto cw=placePoint(top,warpedCenter,{target,Rotation::Clockwise},yUp);
  const auto ccw=placePoint(top,warpedCenter,{target,Rotation::Counterclockwise},yUp);
  assert(cw.x==185 && cw.y==100 && ccw.x==85 && ccw.y==100);
  const auto placedCenter=placePoint(warpedCenter,warpedCenter,{target,Rotation::Clockwise},yUp);
  assert(placedCenter.x==target.x && placedCenter.y==target.y);
  const auto anchor=referenceAnchor(warpedCenter.x,top.y,geometry,yUp);
  const auto placedTop=placePoint(top,anchor,{target,Rotation::Clockwise,true},yUp);
  assert(placedTop.x==target.x+geometry.height/2-geometry.offset && placedTop.y==target.y);
 }
 std::cout<<"Preset and engraving placement tests passed\n";
}
