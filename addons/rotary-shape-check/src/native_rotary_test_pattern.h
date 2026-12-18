#pragma once

#include "native_rotary_shape_check.h"
#include "test_pattern.h"

namespace rotary_shape_check {

static void insertTestPattern(const Scope& scope,bool english) {
 const auto tr=[english](const char* es,const char* en){return english?en:es;};
 // The no-argument palette getter is the one used by LightBurn's rectangle tool.
 constexpr uintptr_t activeLayer=0x62db70;
 auto layer=fn<void*(*)()>(activeLayer)();
 if(!layer)
  throw std::runtime_error(tr("No hay una capa activa.","There is no active layer."));
 const int layerIndex=at<int>(layer,0);
 auto cutSetting=fn<void*(*)(int,bool)>(profile->getCutSetting)(layerIndex,false);
 if(!cutSetting||fn<bool(*)(void*)>(profile->isToolLayer)(cutSetting))
  throw std::runtime_error(tr("Elige una capa de grabado para insertar el patrón.",
                              "Choose a marking layer before inserting the pattern."));

 // The JCZ rotary dialog reads these workspace dimensions in document millimeters.
 auto deviceSettings=at<void*>(scope.device,0x30);
 if(!deviceSettings)
  throw std::runtime_error(tr("No se pudo leer el área de trabajo.","Could not read the workspace size."));
 const double width=at<float>(deviceSettings,0xb8),height=at<float>(deviceSettings,0xbc);
 const auto pattern=testPattern(scope.settings.axis,width/2.,height/2.);
 for(const auto& band:pattern)
  if(!std::isfinite(width)||!std::isfinite(height)||band.x<0||band.y<0||
     band.x+band.width>width||band.y+band.height>height)
   throw std::runtime_error(tr("El patrón no cabe en el área de trabajo.","The pattern does not fit the workspace."));

 struct ShapeList {
  List data{};
  ~ShapeList(){releaseList(data);}
 } selection;
 auto group=fn<void*(*)(void*)>(profile->makeUndoGroup)(allocate(0x50));
 const auto add=[group](void* node){
  fn<void(*)(void*,void*,void*)>(profile->addUndoNode)(static_cast<byte*>(group)+0x30,nullptr,node);
 };
 try {
  NativeString name(tr("Insertar patrón de prueba","Insert Test Pattern"));
  qt<void*(*)(void*,const void*)>(L"Qt6Core.dll","??4QString@@QEAAAEAV0@AEBV0@@Z")(static_cast<byte*>(group)+0x18,&name);
  const auto create=fn<void*(*)(void*,float*,float*,void*,float)>(profile->createRect);
  const auto append=fn<void(*)(List*,void*)>(profile->appendShapeList);
  for(const auto& band:pattern) {
   float center[]{float(band.x+band.width/2.),float(band.y+band.height/2.)};
   float size[]{float(band.width),float(band.height)};
   auto node=create(allocate(0x28),center,size,layer,0.);
   add(node);
   append(&selection.data,at<void*>(node,0x20));
  }
  add(fn<void*(*)(void*,const List*)>(profile->makeUndoSelection)(allocate(0x48),&selection.data));
  fn<void(*)(void*,void*)>(profile->submitUndo)(reinterpret_cast<void*>(base+profile->undoManager),group);
 }catch(...) {
  fn<void(*)(void*)>(profile->rollbackUndo)(group);
  deleteShape(group);
  throw;
 }
 GeometryReference::refreshSelection();
}

} // namespace rotary_shape_check
