#pragma once
// Mounted after the current bridge's Qt and selection helpers.
#include "swap_positions.h"

namespace swap_ui {
static bool active=false;
static bool english() {
 if(!taperMenu)return true;
 String title;qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","?title@QMenu@@QEBA?AVQString@@XZ")(taperMenu,&title);
 auto name=utf8(title);stringFree(title);name.erase(std::remove(name.begin(),name.end(),'&'),name.end());return name.find("Laser Tools")!=std::string::npos;
}
static std::string tr(const char* es,const char* en){return english()?en:es;}
static List* selection() {
 auto gui=*reinterpret_cast<byte**>(base+profile->editorContext);return gui?reinterpret_cast<List*>(gui+0xe8):nullptr;
}
static bool descendant(void* group,void* target,int depth=0) {
 if(depth>30)return true;
 if(type(group)!=10)return false;
 for(auto child=at<void*>(group,0xe8);child;child=at<void*>(child,8))
  if(child==target||descendant(child,target,depth+1))return true;
 return false;
}
static swap_positions::Bounds bounds(void* object) {
 // Shape::ComputeBounds is virtual slot 5 in both verified builds. Recompute
 // before GetBounds, including groups, rather than capturing stale extents.
 reinterpret_cast<void(*)(void*)>((*reinterpret_cast<void***>(object))[5])(object);
 auto b=fn<const float*(*)(void*)>(profile->getBounds)(object);
 return {b[0],b[1],b[2],b[3]};
}
struct Snapshot {
 List originals{};void* project=nullptr;std::array<swap_positions::Bounds,2> boxes{};swap_positions::Plan move;
 Snapshot() {
  auto selected=selection();
  if(!selected||selected->size!=2)throw std::runtime_error(tr("Selecciona exactamente dos objetos o grupos. Cada grupo cuenta como un objeto.","Select exactly two objects or groups. Each group counts as one object."));
  if(!profile->makeUndoMoveShape)throw std::runtime_error("Swap Positions is unavailable for this LightBurn build.");
  if(!selected->data[0]||selected->data[0]==selected->data[1])throw std::runtime_error("Select two different objects.");
  project=*reinterpret_cast<void**>(base+profile->projectPointer);if(!project)throw std::runtime_error("The editor is unavailable.");
  for(int i=0;i<2;i++) {
   auto shape=selected->data[i];
   if(!supported(shape))throw std::runtime_error(tr("Selecciona vectores o grupos de vectores. No se admiten imágenes ni modelos 3D.","Select vectors or vector groups. Images and 3D models are not supported."));
   if(!swap_positions::nativeMoveAllowed(type(shape),at<byte>(shape,0x31)))throw std::runtime_error(tr("Uno de los objetos está bloqueado o no permite movimiento.","One of the objects is locked or cannot be moved."));
  }
  if(descendant(selected->data[0],selected->data[1])||descendant(selected->data[1],selected->data[0]))throw std::runtime_error(tr("Selecciona dos objetos independientes, no un grupo y uno de sus elementos.","Select two independent objects, not a group and one of its members."));
  for(int i=0;i<2;i++)boxes[i]=bounds(selected->data[i]);
  move=swap_positions::plan(boxes[0],boxes[1]);originals=retain(*selected);
 }
 ~Snapshot(){releaseList(originals);}
 Snapshot(const Snapshot&)=delete;Snapshot& operator=(const Snapshot&)=delete;
 void validate()const {
  auto selected=selection();
  if(*reinterpret_cast<void**>(base+profile->projectPointer)!=project||!selected||selected->size!=2||
     !((selected->data[0]==originals.data[0]&&selected->data[1]==originals.data[1])||(selected->data[0]==originals.data[1]&&selected->data[1]==originals.data[0])))throw std::runtime_error("The project or selection changed. Reopen Swap Positions.");
  for(int i=0;i<2;i++) {
   auto shape=originals.data[i];
   if(!fn<bool(*)(void*,void*)>(profile->containsShape)(project,shape)||!swap_positions::nativeMoveAllowed(type(shape),at<byte>(shape,0x31)))throw std::runtime_error("An object changed or can no longer be moved. Reopen Swap Positions.");
   auto current=bounds(shape);const auto& old=boxes[i];
   if(current.x!=old.x||current.y!=old.y||current.width!=old.width||current.height!=old.height)throw std::runtime_error("The artwork moved while the dialog was open. Reopen Swap Positions.");
  }
 }
 void apply() {
  validate();if(move.unchanged())return;
  void* group=fn<void*(*)(void*)>(profile->makeUndoGroup)(allocate(0x50));
  try {
   NativeString name("Swap Positions");qt<void*(*)(void*,const void*)>(L"Qt6Core.dll","??4QString@@QEAAAEAV0@AEBV0@@Z")(static_cast<byte*>(group)+0x18,&name);
   for(int i=0;i<2;i++) {
    // The native constructor applies the translation immediately. Point2's
    // observed MSVC by-value ABI uses a temporary addressed through R8.
    auto delta=move.moves[i];
    auto node=fn<void*(*)(void*,void*,const float*)>(profile->makeUndoMoveShape)(allocate(0x40),originals.data[i],delta.data());
    fn<void(*)(void*,void*,void*)>(profile->addUndoNode)(static_cast<byte*>(group)+0x30,nullptr,node);
   }
   fn<void(*)(void*,void*)>(profile->submitUndo)(reinterpret_cast<void*>(base+profile->undoManager),group);group=nullptr;
  }catch(...) {
   if(group){fn<void(*)(void*)>(profile->rollbackUndo)(group);deleteShape(group);}
   fn<bool(*)(int)>(profile->sendEvent)(1001);throw;
  }
  fn<bool(*)(int)>(profile->sendEvent)(1001);log("Swapped two native objects by their bounds centers.");
 }
};
struct Dialog {
 Snapshot& source;void* window=nullptr;
 explicit Dialog(Snapshot& snapshot):source(snapshot) {
  try{build();}catch(...){if(window)deleteQtObject(window);window=nullptr;throw;}
 }
 ~Dialog(){if(window)deleteQtObject(window);}
 void build() {
  window=allocate(0x100);qt<void*(*)(void*,void*,int)>(L"Qt6Widgets.dll","??0QDialog@@QEAA@PEAVQWidget@@V?$QFlags@W4WindowType@Qt@@@@@Z")(window,mainWidget,0);
  NativeString title("Swap Positions");qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setWindowTitle@QWidget@@QEAAXAEBVQString@@@Z")(window,&title);
  auto layout=boxLayout(true,window);
  addWidget(layout,label(window,tr("Intercambiar los centros de los dos objetos seleccionados:","Exchange the centers of the two selected objects:")));
  const double scale=*reinterpret_cast<float*>(base+profile->unitScale);if(!std::isfinite(scale)||scale<=0||scale>1000)throw std::runtime_error("Invalid display units.");
  auto unit=utf8(*reinterpret_cast<String*>(base+profile->unitSuffix));
  auto point=[&](swap_positions::Point p){std::ostringstream s;s.imbue(std::locale::classic());s<<std::fixed<<std::setprecision(3)<<"X "<<p.x*scale<<unit<<" / Y "<<p.y*scale<<unit;return s.str();};
  addWidget(layout,label(window,"A: "+point(source.move.centers[0])+"  →  "+point(source.move.centers[1])));
  addWidget(layout,label(window,"B: "+point(source.move.centers[1])+"  →  "+point(source.move.centers[0])));
  addWidget(layout,label(window,tr("Se conservan tamaño, rotación, grupos y capas.\nUn solo Deshacer restaura ambas posiciones.","Size, rotation, groups and layers are preserved.\nOne Undo restores both positions.")));
  if(source.move.unchanged())addWidget(layout,label(window,tr("Los centros ya coinciden; no se necesita movimiento.","The centers already coincide; no movement is needed.")));
  auto buttons=boxLayout(false);
  auto swap=button(window,tr("Intercambiar","Swap"),[this]{
   try{source.apply();qt<void(*)(void*)>(L"Qt6Widgets.dll","?accept@QDialog@@UEAAXXZ")(window);}
   catch(const std::exception& e){MessageBoxA(mainHwnd,e.what(),"Swap Positions",MB_OK|MB_ICONINFORMATION);}
  });addWidget(buttons,swap);
  addWidget(buttons,button(window,tr("Cancelar","Cancel"),[this]{qt<void(*)(void*)>(L"Qt6Widgets.dll","?reject@QDialog@@UEAAXXZ")(window);}));addLayout(layout,buttons);
 }
 void run(){qt<int(*)(void*)>(L"Qt6Widgets.dll","?exec@QDialog@@UEAAHXZ")(window);}
};
static void open() {
 if(active||opening)return;active=true;
 try{Snapshot snapshot;{Dialog dialog(snapshot);dialog.run();}GeometryReference::refreshSelection();}
 catch(const std::exception& e){NativeString message(e.what());MessageBoxW(mainHwnd,at<const wchar_t*>(&message,8),L"Swap Positions",MB_OK|MB_ICONINFORMATION);}
 active=false;
}
}
