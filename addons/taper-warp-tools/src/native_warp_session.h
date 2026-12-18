#pragma once

#include "request_io.h"
#include "compensation.h"
#include "preview_svg.h"
#include "presets.h"

struct Element { double x,y; int type; int pad; };
using Params=dtw::Parameters;

static bool supported(void* shape,int depth=0) {
 if(depth>30) return false;
 int t=type(shape);
 if(t==7||t==11||t==12) return false;
 if(t==10) {
  for(auto child=at<void*>(shape,0xe8);child;child=at<void*>(child,8)) if(!supported(child,depth+1)) return false;
 }
 return true;
}
#include "native_warp_groups.h"
#include "vessel_viewer.h"
struct Session {
 List originals,paths;
 bool applied=false,flip=false,single=false;
 double minx=0,miny=0,maxx=0,maxy=0;
 std::vector<WarpShape> shapes;
 std::vector<dtw::PreviewPath> previewPaths;
 std::optional<std::array<dtw::VesselDesign,2>> vesselDesigns;
 ~Session() {
  for(int64_t i=0;i<paths.size;i++) deleteShape(paths.data[i]);
  releaseList(paths);releaseList(originals);
 }
};
static Session* session=nullptr;

static void validate(const Params& p,const Session& s) {
 if(dtw::artworkFit(p,s.maxy-s.miny)!=dtw::ArtworkFit::Fits)
  throw std::runtime_error("Dimensions are out of range.");
}
static void* undoGroup=nullptr;
static void addNode(void* node) {fn<void(*)(void*,void*,void*)>(profile->addUndoNode)(static_cast<byte*>(undoGroup)+0x30,nullptr,node);}
static void beginPlacementUndo(const char* title) {
 undoGroup=fn<void*(*)(void*)>(profile->makeUndoGroup)(allocate(0x50));
 String name;stringInit(name,title);
 qt<void*(*)(void*,const void*)>(L"Qt6Core.dll","??4QString@@QEAAAEAV0@AEBV0@@Z")(static_cast<byte*>(undoGroup)+0x18,&name);
 stringFree(name);
}
static void submitPlacementUndo(Session& s) {
 fn<void(*)(void*,void*)>(profile->submitUndo)(reinterpret_cast<void*>(base+profile->undoManager),undoGroup);
 undoGroup=nullptr;s.applied=true;
}
static bool hasSelectedDescendant(void* shape,const std::unordered_set<void*>& selected) {
 if(type(shape)!=10)return false;
 for(auto child=at<void*>(shape,0xe8);child;child=at<void*>(child,8))
  if(selected.count(child)||hasSelectedDescendant(child,selected))return true;
 return false;
}
static void validateMovableSelection(const Session& s) {
 const std::unordered_set<void*> selected(s.originals.data,s.originals.data+s.originals.size);
 if(selected.size()!=static_cast<size_t>(s.originals.size))
  throw std::runtime_error("Select distinct objects before placing the design.");
 for(auto shape:selected) {
  if(!supported(shape)||!swap_positions::nativeMoveAllowed(type(shape),at<byte>(shape,0x31)))
   throw std::runtime_error("One of the selected objects is locked or cannot be moved.");
  if(hasSelectedDescendant(shape,selected))
   throw std::runtime_error("Select a group or its individual objects before placing the design.");
 }
}
static void translateSelection(Session& s,dtw::Point anchor,dtw::Point destination) {
 if(!profile->makeUndoMoveShape)throw std::runtime_error("Native placement is unavailable for this LightBurn build.");
 const std::array<float,2> move{float(destination.x-anchor.x),float(destination.y-anchor.y)};
 if(move[0]==0&&move[1]==0)return;
 beginPlacementUndo("Place at saved position");
 for(int64_t i=0;i<s.originals.size;i++) {
  auto delta=move;
  addNode(fn<void*(*)(void*,void*,const float*)>(profile->makeUndoMoveShape)
   (allocate(0x40),s.originals.data[i],delta.data()));
 }
 submitPlacementUndo(s);
 fn<bool(*)(int)>(profile->sendEvent)(1001);
}
static void commit(Session& s,const Params& p,std::optional<dtw::Placement> position,bool compensate) {
 if(!compensate&&!position)throw std::runtime_error("Select a saved position to place the design.");
 if(compensate||(position&&position->geometryReference))validate(p,s);
 auto gui=*reinterpret_cast<byte**>(base+profile->editorContext);
 if(!gui)throw std::runtime_error("The editor is unavailable.");
 auto& current=*reinterpret_cast<List*>(gui+0xe8);
 if(current.size!=s.originals.size) throw std::runtime_error("The selection changed. Reopen the tool.");
 for(int64_t i=0;i<current.size;i++) if(current.data[i]!=s.originals.data[i]) throw std::runtime_error("The selection changed.");
 if(!compensate)validateMovableSelection(s);
 const double cx=(s.minx+s.maxx)/2;
 double minX=s.minx,maxX=s.maxx;
 if(compensate) {
  minX=std::numeric_limits<double>::infinity();maxX=-minX;
  for(int64_t i=0;i<s.paths.size;i++) {
   const auto& vertices=at<List>(s.paths.data[i],0xf8);
   if(vertices.size<0||vertices.size>2000000)throw std::runtime_error("Invalid vertex list.");
   const auto* data=reinterpret_cast<const byte*>(vertices.data);
   for(int64_t j=0;j<vertices.size;j++) {
    const auto* xy=reinterpret_cast<const float*>(data+28*j);
    const double y=s.flip?s.maxy-xy[1]:xy[1]-s.miny;
    const double x=dtw::warpedX(xy[0],cx,y,p,s.single);
    if(!std::isfinite(x)||std::abs(x)>1e7)throw std::runtime_error("Geometry is out of range.");
    minX=std::min(minX,x);maxX=std::max(maxX,x);
   }
  }
 }
 const dtw::Point anchor=position&&position->geometryReference
  ?dtw::referenceAnchor(cx,s.flip?s.maxy:s.miny,p,s.flip)
  :dtw::Point{(minX+maxX)/2,(s.miny+s.maxy)/2};
 if(position) {
  // Opposite corners still bound both axes after a quarter turn.
  if(!dtw::validPosition(dtw::placePoint({minX,s.miny},anchor,*position,s.flip))||
     !dtw::validPosition(dtw::placePoint({maxX,s.maxy},anchor,*position,s.flip)))
   throw std::runtime_error("The placed design is out of range.");
  if(!compensate&&position->rotation==dtw::Rotation::None) {
   translateSelection(s,anchor,position->center);
   return;
  }
 }
 for(int64_t i=0;i<s.paths.size;i++) {
  auto path=s.paths.data[i];
  auto& vertices=at<List>(path,0xf8);
  byte* verts=reinterpret_cast<byte*>(vertices.data);
  for(int64_t j=0;j<vertices.size;j++) {
   float* xy=reinterpret_cast<float*>(verts+28*j);
   const double y=s.flip?s.maxy-xy[1]:xy[1]-s.miny;
   dtw::Point result{compensate?dtw::warpedX(xy[0],cx,y,p,s.single):xy[0],xy[1]};
   if(position)result=dtw::placePoint(result,anchor,*position,s.flip);
   xy[0]=static_cast<float>(result.x);
   xy[1]=static_cast<float>(result.y);
  }
  fn<void(*)(void*)>(profile->computeBounds)(path);
 }
 WarpResults results;
 for(const auto& shape:s.shapes)results.add(buildWarpShape(shape,s.paths));
 beginPlacementUndo(compensate?(s.single?"Taper Warp v2":"Dual Taper Warp"):"Place at saved position");
 auto added=fn<void*(*)(void*,const List*,void*,bool)>(profile->makeUndoAddShapes)(allocate(0x40),&results.selection,nullptr,false);
 results.transferToUndo();
 addNode(added);
 addNode(fn<void*(*)(void*,const List*)>(profile->makeUndoSelection)(allocate(0x48),&results.selection));
 addNode(fn<void*(*)(void*,const List*,bool,bool)>(profile->makeUndoDeleteShapes)(allocate(0x68),&s.originals,false,false));
 submitPlacementUndo(s);
 fn<bool(*)(int)>(profile->sendEvent)(1001);
}
static void finishSession() {
 delete session;session=nullptr;opening=false;
}
static void prepareSession(Session& s) {
 s.minx=s.miny=std::numeric_limits<double>::infinity();
 s.maxx=s.maxy=-std::numeric_limits<double>::infinity();
 int64_t count=0;
 for(int64_t i=0;i<s.paths.size;i++) {
  auto path=s.paths.data[i];
  fn<void(*)(void*,float)>(profile->limitPrimLength)(path,.25f);
  auto& vertices=at<List>(path,0xf8);
  count+=vertices.size;
  if(count>500000||vertices.size<0) throw std::runtime_error("The selection exceeds 500,000 subdivided vertices.");
  auto v=reinterpret_cast<byte*>(vertices.data);
  for(int64_t j=0;j<vertices.size;j++) {
   auto xy=reinterpret_cast<float*>(v+j*28);
   if(!std::isfinite(xy[0])||!std::isfinite(xy[1])) throw std::runtime_error("Invalid coordinates.");
   s.minx=std::min(s.minx,double(xy[0]));s.maxx=std::max(s.maxx,double(xy[0]));
   s.miny=std::min(s.miny,double(xy[1]));s.maxy=std::max(s.maxy,double(xy[1]));
  }
 }
 if(!count||s.maxx-s.minx<.0001||s.maxy-s.miny<.0001) throw std::runtime_error("Select artwork with a positive width and height.");
 auto coord=*reinterpret_cast<byte**>(base+profile->coordinateMode);
 if(!coord) throw std::runtime_error("Could not read the editor orientation.");
 // This flag describes the host coordinate origin, not a request to invert Y.
 // Use its complement to map the artwork into the preview's top-down axis.
 // The same Session::flip is used by commit() to place compensation zones.
 s.flip=!coord[3];
 for(int64_t i=0;i<s.paths.size;i++) {
  alignas(16) byte painterPath[64]{};
  fn<void*(*)(void*,void*)>(profile->buildPainterPath)(s.paths.data[i],painterPath);
  int n=qt<int(*)(void*)>(L"Qt6Gui.dll","?elementCount@QPainterPath@@QEBAHXZ")(painterPath);
  dtw::PreviewPath points;
  points.reserve(n);
  for(int j=0;j<n;j++) {
   Element e{};
   qt<void*(*)(void*,Element*,int)>(L"Qt6Gui.dll","?elementAt@QPainterPath@@QEBA?AVElement@1@H@Z")(painterPath,&e,j);
   if(e.type>1) {
    qt<void(*)(void*)>(L"Qt6Gui.dll","??1QPainterPath@@QEAA@XZ")(painterPath);
    throw std::runtime_error("Subdivision did not produce line segments.");
   }
   points.push_back({e.type,e.x-(s.minx+s.maxx)/2,s.flip?s.maxy-e.y:e.y-s.miny});
  }
  s.previewPaths.push_back(std::move(points));
  qt<void(*)(void*)>(L"Qt6Gui.dll","??1QPainterPath@@QEAA@XZ")(painterPath);
 }
 if(s.shapes.size()==2&&s.originals.data[0]!=s.originals.data[1]&&
    !hasSelectedDescendant(s.originals.data[0],{s.originals.data[1]})&&
    !hasSelectedDescendant(s.originals.data[1],{s.originals.data[0]}))
  s.vesselDesigns=dtw::splitVesselDesigns(s.previewPaths,static_cast<size_t>(s.shapes[0].endPath));
}
