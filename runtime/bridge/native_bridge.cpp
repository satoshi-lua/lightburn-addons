// Native adapter for exact LightBurn Windows x64 builds.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <unordered_set>
#include <utility>
#include "../compatibility/verified_image.h"
#include "../../addons/swap-positions/src/swap_positions.h"

using byte=unsigned char;
namespace fs=std::filesystem;
struct List { void* header{}; void** data{}; int64_t size{}; };
static_assert(sizeof(List)==24);
struct alignas(void*) String { byte storage[24]{}; };
static HMODULE module;
static uintptr_t base;
static const lightburn::Profile* profile;
static HWND mainHwnd;
static void* mainWidget;
static HHOOK hook;
static bool initialized=false, opening=false;
static fs::path home;
static std::vector<void*> menus;
static void* taperMenu=nullptr;

template<class T> T fn(uintptr_t rva) {return reinterpret_cast<T>(base+rva);}
template<class T> T qt(const wchar_t* dll,const char* name) {
 auto p=GetProcAddress(GetModuleHandleW(dll),name);
 if(!p) throw std::runtime_error(std::string("Qt export unavailable: ")+name);
 return reinterpret_cast<T>(p);
}
template<class T> T& at(void* p,size_t o) {return *reinterpret_cast<T*>(static_cast<byte*>(p)+o);}
static void log(const std::string& message) {
 std::ofstream f(home/L"bridge.log",std::ios::app); f<<message<<"\n";
}
static void* allocate(size_t n) {return fn<void*(*)(size_t)>(profile->allocate)(n);}
static void releaseList(List& l) {fn<void(*)(void*)>(profile->releaseList)(&l); l={};}
static List retain(const List& l) {
 List r=l; if(r.header) InterlockedIncrement(static_cast<volatile LONG*>(r.header)); return r;
}
static int type(void* shape) {return reinterpret_cast<int(*)(void*)>((*reinterpret_cast<void***>(shape))[1])(shape);}
static void deleteShape(void* shape) {if(shape) reinterpret_cast<void(*)(void*,unsigned)>((*reinterpret_cast<void***>(shape))[0])(shape,1);}
// QObject declares its three meta-object virtuals before its virtual destructor.
// Its vtable layout is different from LightBurn's Shape/UndoNode hierarchy.
static void deleteQtObject(void* object) {if(object) reinterpret_cast<void(*)(void*,unsigned)>((*reinterpret_cast<void***>(object))[3])(object,1);}
static void stringInit(String& s,const char* text) {
 qt<void(*)(void*,const char*)>(L"Qt6Core.dll","??0QString@@QEAA@PEBD@Z")(&s,text);
}
static void stringFree(String& s) {qt<void(*)(void*)>(L"Qt6Core.dll","??1QString@@QEAA@XZ")(&s);}
static std::wstring objectName(void* object) {
 String s;
 qt<void*(*)(void*,void*)>(L"Qt6Core.dll","?objectName@QObject@@QEBA?AVQString@@XZ")(object,&s);
 auto p=at<wchar_t*>(&s,8); auto n=at<int64_t>(&s,16);
 std::wstring result=(p&&n>0&&n<4096)?std::wstring(p,static_cast<size_t>(n)):L"";
 stringFree(s); return result;
}
static void* findAction(void* object,int depth=0) {
 if(depth>40) return nullptr;
 if(objectName(object)==L"actionTaper_Warp") return object;
 if(qt<bool(*)(void*,const char*)>(L"Qt6Core.dll","?inherits@QObject@@QEBA_NPEBD@Z")(object,"QMenu")) menus.push_back(object);
 auto children=qt<const List*(*)(void*)>(L"Qt6Core.dll","?children@QObject@@QEBAAEBV?$QList@PEAVQObject@@@@XZ")(object);
 if(children->size<0||children->size>100000) throw std::runtime_error("Invalid QObject child list");
 void* found=nullptr;
 for(int64_t i=0;i<children->size;i++) {auto p=findAction(children->data[i],depth+1);if(p) found=p;}
 return found;
}
#include "native_widgets.h"
#include "../../addons/taper-warp-tools/src/native_warp_session.h"
#include "../../addons/taper-warp-tools/src/native_dialog.h"
#include "../../addons/telegram-notifications/src/native_telegram.h"
#include "../../addons/swap-positions/src/native_swap.h"
#include "../../addons/name-logo/src/native_name_logo.h"
#include "../../addons/rotary-assistant/src/native_rotary_assistant.h"
static void openDialog(bool single) {
 if(opening)return;opening=true;
 try {
  auto gui=*reinterpret_cast<byte**>(base+profile->editorContext);
  if(!gui) throw std::runtime_error("The editor is unavailable.");
  auto& selection=*reinterpret_cast<List*>(gui+0xe8);
  if(selection.size<=0||selection.size>10000) throw std::runtime_error("Select the vector artwork you want to warp.");
  for(int64_t i=0;i<selection.size;i++) if(!supported(selection.data[i])) throw std::runtime_error("Select vectors only. Remove images and 3D models from the selection.");
  session=new Session;session->single=single;session->originals=retain(selection);
  session->shapes.reserve(static_cast<size_t>(selection.size));
  for(int64_t i=0;i<selection.size;i++)session->shapes.push_back(flattenForWarp(selection.data[i],session->paths));
  if(!session->paths.size) throw std::runtime_error("Could not convert the vector artwork.");
  prepareSession(*session);
  {NativeDialog dialog(*session);dialog.exec();}
  log(session->applied?"Applied native taper dialog":"Cancelled native taper dialog");
  finishSession();
 } catch(const std::exception& e) {
  if(session)finishSession();else opening=false;
  MessageBoxA(mainHwnd,e.what(),"Dual Taper Warp",MB_OK|MB_ICONINFORMATION);log(e.what());
 }
}
static void* addMenuAction(void* target,const char* name,std::function<void()> callback) {
 String title;stringInit(title,name);
 void* action=allocate(0x100);
 qt<void*(*)(void*,const void*,void*)>(L"Qt6Gui.dll","??0QAction@@QEAA@AEBVQString@@PEAVQObject@@@Z")(action,&title,mainWidget);
 stringFree(title);
 connectCallback(action,"?triggered@QAction@@QEAAX_N@Z","?staticMetaObject@QAction@@2UQMetaObject@@B",L"Qt6Gui.dll",mainWidget,std::move(callback));
 qt<void(*)(void*,void*,void*)>(L"Qt6Widgets.dll","?insertAction@QWidget@@QEAAXPEAVQAction@@0@Z")(target,nullptr,action);
 return action;
}
static void *singleAction=nullptr,*dualAction=nullptr;
static void updateMenuState() {
 bool enabled=false;
 if(!opening) {
  auto gui=*reinterpret_cast<byte**>(base+profile->editorContext);
  if(gui) {
   const auto& selected=*reinterpret_cast<const List*>(gui+0xe8);
   enabled=selected.size>0&&selected.size<=10000;
   if(enabled)for(int64_t i=0;i<selected.size;i++)if(!supported(selected.data[i])){enabled=false;break;}
  }
 }
 auto set=qt<void(*)(void*,bool)>(L"Qt6Gui.dll","?setEnabled@QAction@@QEAAX_N@Z");set(singleAction,enabled);set(dualAction,enabled);
}
static void installMenu() {
 auto taper=findAction(mainWidget);
 if(!taper)throw std::runtime_error("Could not find actionTaper_Warp.");
 void* target=nullptr;
 for(auto menu:menus) {
  List actions;
  qt<void*(*)(void*,List*)>(L"Qt6Widgets.dll","?actions@QWidget@@QEBA?AV?$QList@PEAVQAction@@@@XZ")(menu,&actions);
  for(int64_t i=0;i<actions.size;i++)if(actions.data[i]==taper)target=menu;
  releaseList(actions);
 }
 if(!target)throw std::runtime_error("Could not find the Taper Warp menu.");
 taperMenu=target;
 auto bar=qt<void*(*)(void*)>(L"Qt6Widgets.dll","?menuBar@QMainWindow@@QEBAPEAVQMenuBar@@XZ")(mainWidget);
 if(!bar)throw std::runtime_error("Could not find the LightBurn menu bar.");
 String title;stringInit(title,"Addons");
 auto addons=qt<void*(*)(void*,const void*)>(L"Qt6Widgets.dll","?addMenu@QMenuBar@@QEAAPEAVQMenu@@AEBVQString@@@Z")(bar,&title);
 stringFree(title);
 if(!addons)throw std::runtime_error("Could not create the Addons menu.");
 singleAction=addMenuAction(addons,"Taper Warp v2...",[]{openDialog(true);});
 dualAction=addMenuAction(addons,"Dual Taper Warp...",[]{openDialog(false);});
 addMenuAction(addons,"Swap Positions...",[]{swap_ui::open();});
 addMenuAction(addons,"Name + Logo...",[]{name_logo_ui::open();});
 if(rotary_settle_ui::supported()) {
  rotary_settle_ui::initialize();
  addMenuAction(addons,rotary_settle_ui::englishUI()?"Rotary Assistant...":"Asistente de rotativo...",[]{rotary_assistant_ui::open();});
  log("Installed Rotary Assistant");
 }
 qt<void*(*)(void*)>(L"Qt6Widgets.dll","?addSeparator@QMenu@@QEAAPEAVQAction@@XZ")(addons);
 addMenuAction(addons,"Telegram Notifications...",[]{telegram_ui::open();});
 telegram_ui::initialize();
 qt<void*(*)(void*)>(L"Qt6Widgets.dll","?addSeparator@QMenu@@QEAAPEAVQAction@@XZ")(addons);
 addMenuAction(addons,"About LightBurn Addons...",[]{
  const NativeString title("About LightBurn Addons");
  const NativeString text(std::string("<p><b>LightBurn Addons ")+lightburn::packageVersion+
   "</b></p><p>Unofficial tools and extensions for LightBurn.</p>"
   "<p>Taper Warp v2, Dual Taper Warp, Swap Positions,<br>"
   "Name + Logo, Rotary Assistant and Telegram Notifications</p>"
   "<p><a href=\"https://github.com/satoshi-lua/lightburn-addons\">github.com/satoshi-lua/lightburn-addons</a></p>");
  qt<void(*)(void*,const void*,const void*)>(L"Qt6Widgets.dll",
   "?about@QMessageBox@@SAXPEAVQWidget@@AEBVQString@@1@Z")(mainWidget,&title,&text);
 });
 target=addons;
 connectCallback(target,"?aboutToShow@QMenu@@QEAAXXZ","?staticMetaObject@QMenu@@2UQMetaObject@@B",L"Qt6Widgets.dll",mainWidget,[]{updateMenuState();});
 updateMenuState();
 log("Installed Addons menu: Taper Warp v2, Dual Taper Warp, Swap Positions, Name + Logo and Telegram Notifications");
 std::ofstream(home/L"ready.txt")<<GetCurrentProcessId()<<" "<<lightburn::packageVersion;
}
static LRESULT CALLBACK getMessage(int code,WPARAM w,LPARAM l) {
 if(code>=0&&!initialized) {
  initialized=true;
  try {
   // QWidget lookup and traversal belong to the editor's GUI thread.
   mainWidget=qt<void*(*)(uintptr_t)>(L"Qt6Widgets.dll","?find@QWidget@@SAPEAV1@_K@Z")(reinterpret_cast<uintptr_t>(mainHwnd));
   if(!mainWidget)throw std::runtime_error("No Qt main widget");
   installMenu();
  }catch(const std::exception& e) {
   log(e.what());
   std::ofstream(home/(L"startup-"+std::to_wstring(GetCurrentProcessId())+lightburn::startupErrorSuffix))<<e.what();
   MessageBoxA(mainHwnd,e.what(),"Dual Taper Warp",MB_OK|MB_ICONERROR);
  }
  if(hook) {UnhookWindowsHookEx(hook);hook=nullptr;}
 }
 return CallNextHookEx(nullptr,code,w,l);
}
static BOOL CALLBACK findWindow(HWND w,LPARAM param) {
 DWORD pid=0;GetWindowThreadProcessId(w,&pid);
 wchar_t title[1024]{};GetWindowTextW(w,title,1024);
 if(pid==GetCurrentProcessId()&&IsWindowVisible(w)&&!GetWindow(w,GW_OWNER)
    &&std::wstring(title).find(L" - LightBurn")!=std::wstring::npos) {mainHwnd=w;return FALSE;}
 return TRUE;
}
static DWORD WINAPI initialize(void*) {
 wchar_t path[32768]{};
 const auto length=GetModuleFileNameW(module,path,32768);
 if(!length||length==32768)return 1;
 home=fs::path(path).parent_path();
 try {
  const auto hostLength=GetModuleFileNameW(nullptr,path,32768);
  if(!hostLength||hostLength==32768)throw std::runtime_error("Could not locate the host executable.");
  profile=lightburn::findProfile(lightburn::ImageFile(path).sha256());
  if(!profile)throw std::runtime_error("Unsupported LightBurn executable SHA-256.");
  base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  if(!lightburn::matchesMappedImage(GetCurrentProcess(),base,*profile))
   throw std::runtime_error("The mapped LightBurn image does not match its build profile.");
 }catch(const std::exception& e) {
  log(e.what());
  std::ofstream(home/(L"startup-"+std::to_wstring(GetCurrentProcessId())+lightburn::startupErrorSuffix))<<e.what();
  return 1;
 }
 log(std::string("Bridge ")+lightburn::packageVersion+" on LightBurn "+profile->version+": waiting for editor window");
 for(int attempt=0;attempt<240&&!mainHwnd;attempt++) {
  EnumWindows(findWindow,0);
  if(!mainHwnd) Sleep(250);
 }
 if(!mainHwnd){
  log("No main editor window after 60 seconds");
  std::ofstream(home/(L"startup-"+std::to_wstring(GetCurrentProcessId())+lightburn::startupErrorSuffix))<<"The editor window did not appear within 60 seconds. Close any startup dialogs and restart LightBurn.";
  return 1;
 }
 try {
  DWORD tid=GetWindowThreadProcessId(mainHwnd,nullptr);
  hook=SetWindowsHookExW(WH_GETMESSAGE,getMessage,module,tid);
  if(!hook)throw std::runtime_error("GUI hook unavailable");
  PostThreadMessageW(tid,WM_NULL,0,0);
 }catch(const std::exception& e) {
  log(e.what());
  std::ofstream(home/(L"startup-"+std::to_wstring(GetCurrentProcessId())+lightburn::startupErrorSuffix))<<e.what();
  return 1;
 }
 return 0;
}
BOOL APIENTRY DllMain(HMODULE h,DWORD reason,LPVOID) {
 if(reason==DLL_PROCESS_ATTACH) {module=h;DisableThreadLibraryCalls(h);HANDLE t=CreateThread(nullptr,0,initialize,nullptr,0,nullptr);if(t)CloseHandle(t);}
 return TRUE;
}
