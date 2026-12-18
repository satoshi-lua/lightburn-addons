#pragma once
#include <windows.h>
#include <array>
#include <algorithm>
#include <cstring>
#include <functional>
#include <stdexcept>

namespace telegram {
// A private QObject instance, never a patched host object. Reuse the host's
// own virtual functions except eventFilter, preserving its MSVC RTTI entry.
// The receiver and this wrapper must outlive the installation.
template<class Tag> class QtEventObserverFor {
 HMODULE core;void* receiver;std::function<bool(void*,unsigned,void*)> callback;bool applicationWide=false;
 alignas(16) std::array<unsigned char,128> object{};
 std::array<void*,12> table{};void** original=nullptr;bool constructed=false,installed=false;
 static inline QtEventObserverFor* active=nullptr;
 template<class T>T resolve(const char* name) {
  auto p=GetProcAddress(core,name);if(!p)throw std::runtime_error("Qt completion observer export is unavailable.");return reinterpret_cast<T>(p);
 }
 static bool filter(void* self,void* watched,void* event) noexcept {
  auto p=active;
  if(p&&self==p->object.data()&&(p->applicationWide||watched==p->receiver)&&event) {
   unsigned short type=0;std::memcpy(&type,static_cast<unsigned char*>(event)+8,sizeof(type));
   try{return p->callback(watched,type,event);}catch(...){}
  }
  return false;
 }
public:
 QtEventObserverFor(HMODULE qtCore,void* target,std::function<void(unsigned)> handler):
  QtEventObserverFor(qtCore,target,[handler=std::move(handler)](void*,unsigned type,void*){handler(type);return false;},false) {}
 QtEventObserverFor(HMODULE qtCore,void* target,std::function<bool(void*,unsigned,void*)> handler,bool global):
  core(qtCore),receiver(target),callback(std::move(handler)),applicationWide(global) {
  if(!core||!receiver||active)throw std::runtime_error("Completion observer is unavailable or already installed.");
  auto create=resolve<void*(*)(void*,void*)>("??0QObject@@QEAA@PEAV0@@Z");
  auto destroy=resolve<void(*)(void*)>("??1QObject@@UEAA@XZ");
  auto install=resolve<void(*)(void*,void*)>("?installEventFilter@QObject@@QEAAXPEAV1@@Z");
  resolve<void(*)(void*,void*)>("?removeEventFilter@QObject@@QEAAXPEAV1@@Z");
  auto expected=resolve<void*>("?eventFilter@QObject@@UEAA_NPEAV1@PEAVQEvent@@@Z");
  create(object.data(),nullptr);constructed=true;original=*reinterpret_cast<void***>(object.data());
  if(original[5]!=expected){destroy(object.data());constructed=false;throw std::runtime_error("Qt completion observer ABI check failed.");}
  std::copy(original-1,original+11,table.begin());table[6]=reinterpret_cast<void*>(&filter);
  *reinterpret_cast<void***>(object.data())=table.data()+1;active=this;
  install(receiver,object.data());installed=true;
 }
 ~QtEventObserverFor(){detach();}
 QtEventObserverFor(const QtEventObserverFor&)=delete;QtEventObserverFor& operator=(const QtEventObserverFor&)=delete;
 void detach() noexcept {
  if(installed){auto p=GetProcAddress(core,"?removeEventFilter@QObject@@QEAAXPEAV1@@Z");if(p)reinterpret_cast<void(*)(void*,void*)>(p)(receiver,object.data());installed=false;}
  if(active==this)active=nullptr;
  if(constructed){*reinterpret_cast<void***>(object.data())=original;auto p=GetProcAddress(core,"??1QObject@@UEAA@XZ");if(p)reinterpret_cast<void(*)(void*)>(p)(object.data());constructed=false;}
 }
 // QObject automatically removes a destroyed receiver's filter. Called from
 // its destroyed signal: do not invoke methods on that receiver again.
 void receiverDestroyed() noexcept {installed=false;receiver=nullptr;detach();}
};
using QtEventObserver=QtEventObserverFor<struct CompletionObserverTag>;
}
