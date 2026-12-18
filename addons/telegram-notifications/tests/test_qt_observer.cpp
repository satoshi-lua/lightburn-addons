#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "../../../runtime/bridge/qt_event_observer.h"
#include <cassert>
#include <filesystem>
#include <iostream>
template<class T>T symbol(HMODULE core,const char* name){auto p=GetProcAddress(core,name);assert(p);return reinterpret_cast<T>(p);}
int wmain(int argc,wchar_t** argv) {
 if(argc!=2){std::cout<<"Optional ABI check: test_qt_observer.exe <absolute path to Qt6Core.dll>\n";return 0;}
 auto path=std::filesystem::absolute(argv[1]);
 assert(SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS));auto directory=AddDllDirectory(path.parent_path().c_str());assert(directory);
 auto core=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);assert(core);
 alignas(16) unsigned char app[1024]{},target[128]{},event[64]{};int appArgc=1;char program[]="observer-standalone-test";char* appArgv[]={program,nullptr};
 symbol<void*(*)(void*,int&,char**,int)>(core,"??0QCoreApplication@@QEAA@AEAHPEAPEADH@Z")(app,appArgc,appArgv,0x060b02);
 symbol<void*(*)(void*,void*)>(core,"??0QObject@@QEAA@PEAV0@@Z")(target,nullptr);
 unsigned count=0,appCount=0;
 auto create=symbol<void*(*)(void*,int)>(core,"??0QEvent@@QEAA@W4Type@0@@Z");
 auto destroy=symbol<void(*)(void*)>(core,"??1QEvent@@UEAA@XZ");
 auto send=symbol<bool(*)(void*,void*)>(core,"?sendEvent@QCoreApplication@@SA_NPEAVQObject@@PEAVQEvent@@@Z");
 create(event,1025);const bool baseline=send(target,event);destroy(event);
 {
  telegram::QtEventObserver observer(core,target,[&](unsigned type){if(type==1025)++count;});
  telegram::QtEventObserverFor<struct StandaloneAppObserver> applicationObserver(core,app,
   [&](void* watched,unsigned type,void* delivered){
    if(watched==target&&type==1001){assert(delivered==event);++appCount;}
    return watched==target&&type==1002;
   },true);
  create(event,1001);send(target,event);destroy(event);assert(count==0&&appCount==1);
  create(event,1002);assert(send(target,event));destroy(event);
  create(event,1025);assert(send(target,event)==baseline);destroy(event);assert(count==1);
  create(event,1025);assert(send(target,event)==baseline);destroy(event);assert(count==2);
  observer.detach();create(event,1025);send(target,event);destroy(event);assert(count==2);
  create(event,1001);send(target,event);destroy(event);assert(appCount==2);
  applicationObserver.detach();
  create(event,1001);send(target,event);destroy(event);assert(appCount==2);
 }
 symbol<void(*)(void*)>(core,"??1QObject@@UEAA@XZ")(target);
 symbol<void(*)(void*)>(core,"??1QCoreApplication@@UEAA@XZ")(app);
 FreeLibrary(core);RemoveDllDirectory(directory);
 std::cout<<"PASS: standalone Qt QObject ABI, object/application observers, passive delivery and detach (no LightBurn process)\n";
}
