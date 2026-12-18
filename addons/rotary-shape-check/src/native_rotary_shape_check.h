#pragma once

#include "shape_size.h"

namespace rotary_shape_check {
constexpr uintptr_t getGalvoRotarySettings=0x8daa50, firstShape=0x53f990;
constexpr uintptr_t makeUndoUngroupSingleShapes=0x1c6b60;
constexpr size_t rotaryAxis=0x08, wholeShapes=0x49, maxShapeSize=0x54;
constexpr size_t parentGroup=0xb8, shapeFlags=0x31;

struct Settings {
 Axis axis;
 double maximum;
 bool whole;
};

struct Scope {
 void* device;
 void* project;
 void* first;
 Settings settings;
 std::vector<void*> selected;
};

struct Report {
 size_t total=0, oversized=0;
 double largest=0.;
 std::vector<void*> selection;
 std::vector<void*> grouped;
};

static Settings readSettings(void* device, bool english) {
 if(!rotary_settle_ui::jcz(device))
  throw std::runtime_error(english?"Select a JCZ Galvo device.":"Selecciona un dispositivo galvo JCZ.");
 // Read the device profile through the native getter. The getter reads preferences;
 // the rotary dialog separately queries the physical axis after calling it.
 alignas(16) byte nativeSettings[0x60]{};
 if(!fn<bool(*)(void*,void*)>(getGalvoRotarySettings)(device,nativeSettings))
  throw std::runtime_error(english?"Could not read the rotary settings.":"No se pudo leer la configuración del rotativo.");
 const int axis=at<int>(nativeSettings,rotaryAxis);
 const float maximum=at<float>(nativeSettings,maxShapeSize);
 if((axis!=0&&axis!=1)||!std::isfinite(maximum)||maximum<=0)
  throw std::runtime_error(english?"Set a valid rotary axis and Max Shape Size in LightBurn.":
                                   "Configura un eje y un tamaño máximo de forma válidos en LightBurn.");
 return {axis==0?Axis::x:Axis::y,maximum,at<byte>(nativeSettings,wholeShapes)!=0};
}

static Scope activeSelection(bool english) {
 auto device=at<void*>(reinterpret_cast<void*>(base),rotary_settle_ui::activeDevice);
 const auto settings=readSettings(device,english);
 auto project=at<void*>(reinterpret_cast<void*>(base),profile->projectPointer);
 if(!project)throw std::runtime_error(english?"Open a project first.":"Abre un proyecto primero.");
 Scope scope{device,project,fn<void*(*)(void*)>(firstShape)(project),settings,{}};
 const auto selection=swap_ui::selection();
 if(selection&&selection->size>0)
  scope.selected.assign(selection->data,selection->data+selection->size);
 return scope;
}

static void inspect(void* shape, const Settings& settings, std::unordered_set<void*>& seen, Report& report) {
 if(!shape||!seen.insert(shape).second)return;
 const int shapeType=type(shape);
 if(shapeType==10) {
  for(auto child=at<void*>(shape,0xe8);child;child=at<void*>(child,8))
   inspect(child,settings,seen,report);
  return;
 }
 // ContainsEnabledCuts checks the layer's Output switch. Show is independent.
 auto cutSetting=at<void*>(shape,0x18);
 if(!cutSetting||!reinterpret_cast<bool(*)(void*)>((*reinterpret_cast<void***>(shape))[11])(shape)||
    fn<bool(*)(void*)>(profile->isToolLayer)(cutSetting))return;

 const auto b=fn<const float*(*)(void*)>(profile->getBounds)(shape);
 const Bounds bounds{b[0],b[1],b[2],b[3]};
 const double size=rotary_shape_check::extent(bounds,settings.axis);
 const double excess=rotary_shape_check::excess(size,settings.maximum);
 ++report.total;
 report.largest=std::max(report.largest,size);
 if(excess<=0.)return;
 ++report.oversized;
 if(at<void*>(shape,parentGroup)) {
  // LightBurn's single-shape ungroup skips locked objects and linked text.
  if(!swap_positions::nativeMoveAllowed(shapeType,at<byte>(shape,shapeFlags)))return;
  report.grouped.push_back(shape);
 }
 report.selection.push_back(shape);
}

static Report inspectSelection(const Scope& scope) {
 Report report;
 std::unordered_set<void*> seen;
 for(auto shape:scope.selected)inspect(shape,scope.settings,seen,report);
 return report;
}

static void selectShapes(const Report& report,const char* title) {
 if(report.selection.empty())return;
 struct ShapeList {
  List data{};
  ~ShapeList(){releaseList(data);}
 } shapes, grouped;
 const auto append=fn<void(*)(List*,void*)>(profile->appendShapeList);
 for(auto shape:report.selection)append(&shapes.data,shape);
 for(auto shape:report.grouped)append(&grouped.data,shape);

 const auto makeSelection=fn<void*(*)(void*,const List*)>(profile->makeUndoSelection);
 const auto submit=fn<void(*)(void*,void*)>(profile->submitUndo);
 auto undo=reinterpret_cast<void*>(base+profile->undoManager);
 if(!grouped.data.size) {
  submit(undo,makeSelection(allocate(0x48),&shapes.data));
 }else{
  // The native Select Open Shapes command detaches matching members before
  // replacing selection. Clear first so Undo restores selected groups after
  // the grouping node has put back any groups that became empty.
  auto group=fn<void*(*)(void*)>(profile->makeUndoGroup)(allocate(0x50));
  const auto add=[group](void* node){
   fn<void(*)(void*,void*,void*)>(profile->addUndoNode)(static_cast<byte*>(group)+0x30,nullptr,node);
  };
  try{
   NativeString name(title);
   qt<void*(*)(void*,const void*)>(L"Qt6Core.dll","??4QString@@QEAAAEAV0@AEBV0@@Z")(static_cast<byte*>(group)+0x18,&name);
   const List empty{};
   add(makeSelection(allocate(0x48),&empty));
   add(fn<void*(*)(void*,const List*)>(makeUndoUngroupSingleShapes)(allocate(0x50),&grouped.data));
   add(makeSelection(allocate(0x48),&shapes.data));
   submit(undo,group);
  }catch(...) {
   fn<void(*)(void*)>(profile->rollbackUndo)(group);
   deleteShape(group);
   throw;
  }
 }
 GeometryReference::refreshSelection();
}

} // namespace rotary_shape_check
