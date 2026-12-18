#pragma once
#include "settle_wait.h"
#include "../../telegram-notifications/src/qt_event_observer.h"

namespace rotary_settle_ui {
using rotary_settle::Decision;
using Observer=telegram::QtEventObserverFor<struct RotarySettleTag>;

// LightBurn 2.2.01 x64, exact image and JCZ virtual table only.
constexpr auto core=L"Qt6Core.dll";
constexpr auto widgets=L"Qt6Widgets.dll";
constexpr std::string_view supportedHash="1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b";
constexpr uintptr_t rotaryDialogVtable=0x13aefd8, jczVtable=0x13481f8, activeDevice=0x1f74490;
constexpr uintptr_t isConnected=0x632d30, isDoorOpen=0x8d5770, axisMoving=0x8c1990, isBusy=0x8f6170;
constexpr uintptr_t translateRotary=0xc12ba0;
constexpr size_t deviceField=0x28, uiField=0x70, wholeShapes=0xf1, workTimer=0x10c;
constexpr size_t stage=0x114, pauseRequest=0x149, paused=0x14a, stopRequest=0x14b;
constexpr size_t elapsedBeforePause=0x17c, elapsed=0x178, pauseButton=0xf0;
constexpr int moving=3, readyToMark=6;
constexpr unsigned timerEvent=1, destroyEvent=16, hideEvent=18, closeEvent=19;

struct PendingMove {
 void* dialog=nullptr;
 int timer=0;
 rotary_settle::Wait wait;
};
static PendingMove pending;
static Observer* observer=nullptr;
static int (*timerId)(void*)=nullptr;
static bool enabled=false;
static int delayMs=rotary_settle::defaultDelayMs;

static bool supported() {return profile&&profile->sha256==supportedHash;}
static bool jcz(void* device) {return device&&at<uintptr_t>(device,0)==base+jczVtable;}

static void acknowledgePause(void* dialog) {
 auto ui=at<void*>(dialog,uiField);
 auto control=ui?at<void*>(ui,pauseButton):nullptr;
 if(!control||objectName(control)!=L"pbPause")throw std::runtime_error("Rotary Pause control is unavailable.");
 const auto buttonText=qt<void(*)(void*,const void*)>(widgets,"?setText@QAbstractButton@@QEAAXAEBVQString@@@Z");
 String resume;
 fn<void(*)(String*,const char*,const char*,int)>(translateRotary)(&resume,"Resume",nullptr,-1);
 at<int>(dialog,elapsedBeforePause)=at<int>(dialog,elapsed);
 at<byte>(dialog,pauseRequest)=0;
 at<byte>(dialog,paused)=1;
 buttonText(control,&resume);
 stringFree(resume);
}

static bool observe(void* dialog,unsigned eventType,void* event) {
 if(dialog==pending.dialog&&(eventType==destroyEvent||eventType==hideEvent||eventType==closeEvent)) {
  if(eventType!=destroyEvent&&pending.wait.tracking()&&at<uintptr_t>(dialog,0)==base+rotaryDialogVtable)
   at<byte>(dialog,stopRequest)=1;
  pending={};
  return false;
 }
 if(!enabled||eventType!=timerEvent||!dialog||at<uintptr_t>(dialog,0)!=base+rotaryDialogVtable)return false;
 const int timer=at<int>(dialog,workTimer);
 // The other native timer polls the external Stop/Start inputs. Let it run.
 if(!timer||timerId(event)!=timer)return false;
 const auto state=at<int>(dialog,stage);
 auto device=at<void*>(dialog,deviceField);
 const bool sameDevice=device==at<void*>(reinterpret_cast<void*>(base),activeDevice)&&jcz(device);
 if(state==moving) {
  pending={dialog,timer,{}};
  pending.wait.moved(sameDevice&&at<byte>(dialog,wholeShapes)?delayMs:0);
  return false;
 }
 if(pending.dialog!=dialog||pending.timer!=timer||!pending.wait.tracking())return false;
 if(state!=readyToMark) {
  pending={};
  return false;
 }
 // Native state 6 honors its Stop request before it sends the next slice.
 const bool connected=sameDevice&&fn<bool(*)(void*)>(isConnected)(device);
 const bool doorOpen=connected&&fn<bool(*)(void*)>(isDoorOpen)(device);
 const bool idle=connected&&!doorOpen&&!fn<bool(*)(void*)>(axisMoving)(device)&&!fn<bool(*)(void*)>(isBusy)(device);
 switch(pending.wait.beforeMark(GetTickCount64(),connected&&!doorOpen,at<byte>(dialog,stopRequest)!=0,idle,
                               at<byte>(dialog,pauseRequest)!=0,at<byte>(dialog,paused)!=0)) {
  case Decision::Advance:return false;
  case Decision::Hold:return true;
  case Decision::AcknowledgePause:
   try{acknowledgePause(dialog);return true;}
   catch(const std::exception& e){at<byte>(dialog,stopRequest)=1;log(e.what());return false;}
  case Decision::Abort:
   at<byte>(dialog,stopRequest)=1;
   return !sameDevice;
 }
 return true;
}

static bool englishUI() {
 if(!taperMenu)return true;
 String title;
 qt<void*(*)(void*,void*)>(widgets,"?title@QMenu@@QEBA?AVQString@@XZ")(taperMenu,&title);
 auto name=utf8(title);stringFree(title);
 name.erase(std::remove(name.begin(),name.end(),'&'),name.end());
 return name.find("Laser Tools")!=std::string::npos;
}

static void initialize() noexcept {
 if(!supported())return;
 try {
  NativeSettings settings;
  enabled=settings.get("RotarySettle/enabled",0)==1;
  const double saved=settings.get("RotarySettle/delayMs",rotary_settle::defaultDelayMs);
  delayMs=(saved>=0&&saved<=rotary_settle::maxDelayMs)?static_cast<int>(saved):rotary_settle::defaultDelayMs;
  timerId=qt<int(*)(void*)>(core,"?timerId@QTimerEvent@@QEBAHXZ");
  auto application=qt<void*(*)()>(core,"?instance@QCoreApplication@@SAPEAV1@XZ")();
  auto filter=std::make_unique<Observer>(GetModuleHandleW(core),application,observe,true);
  connectCallback(mainWidget,"?destroyed@QObject@@QEAAXPEAV1@@Z","?staticMetaObject@QObject@@2UQMetaObject@@B",core,application,[]{
   delete observer;observer=nullptr;pending={};
  });
  observer=filter.release();
 }catch(const std::exception& e){enabled=false;log(std::string("Rotary settle unavailable: ")+e.what());}
}

static bool saveDelay(bool newEnabled,int newDelay) {
 NativeSettings settings;
 settings.set("RotarySettle/enabled",newEnabled);
 settings.set("RotarySettle/delayMs",newDelay);
 if(!settings.sync())return false;
 delayMs=newDelay;
 enabled=newEnabled;
 return true;
}
}
