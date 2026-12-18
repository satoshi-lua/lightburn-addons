#pragma once
// Mounted by the current bridge after its Qt UI helpers are defined.
#include "telegram_service.h"
#include "../../../runtime/bridge/qt_event_observer.h"
#include "completion_identity.h"

namespace telegram_ui {
static telegram::Service* service=nullptr;
static telegram::QtEventObserver* observer=nullptr;
static bool observerReady=false;
static std::string startupError;
static telegram::CompletionHistory completedOperations;

static std::string completionText() {
 SYSTEMTIME t{};GetLocalTime(&t);char stamp[80]{};
 sprintf_s(stamp,"%04u-%02u-%02u %02u:%02u:%02u",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
 return std::string("LightBurn: engraving operation finished.\nCompleted: ")+stamp+" (PC local time)\nLightBurn Addons";
}
static void initialize() noexcept {
 if(service)return;
 try {
  // The worker and Qt callbacks must not point into an unloaded DLL.
  HMODULE pinned=nullptr;
  if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCWSTR>(&initialize),&pinned))throw std::runtime_error("Could not retain the notification module.");
  service=new telegram::Service;
  try{service->configure(telegram::loadConfig());}catch(const std::exception& e){startupError=e.what();}
  if(!telegram::supportsCompletion(profile->sha256)){startupError="Automatic completion notifications currently require LightBurn 2.2.01. Connection tests remain available.";return;}
  observer=new telegram::QtEventObserver(GetModuleHandleW(L"Qt6Core.dll"),mainWidget,[](unsigned event){
   if(!telegram::completionEvent(event))return;
   auto identity=telegram::completionIdentity(base,profile->sha256,[](uintptr_t address,void* output,size_t size){
    SIZE_T count=0;return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),output,size,&count)&&count==size;
   });
   if(!completedOperations.accept(identity)){log("Telegram completion: repeated operation ignored.");return;}
   log(identity?"Telegram completion: new operation observed.":"Telegram completion: operation identity unavailable; native event preserved.");
   service->onEvent(event,completionText());
  });
  connectCallback(mainWidget,"?destroyed@QObject@@QEAAXPEAV1@@Z","?staticMetaObject@QObject@@2UQMetaObject@@B",L"Qt6Core.dll",mainWidget,[]{
   observerReady=false;if(observer)observer->receiverDestroyed();if(service)service->stop();
  });
  observerReady=true;
 }catch(const std::exception& e){if(observer){delete observer;observer=nullptr;}startupError=e.what();log("Telegram completion observer could not be initialized.");}
}
struct Dialog;
static Dialog* active=nullptr;
struct Dialog {
 void *window=nullptr,*token=nullptr,*chat=nullptr,*enabled=nullptr,*status=nullptr,*delivery=nullptr,*find=nullptr,*test=nullptr,*save=nullptr,*forget=nullptr;
 UINT_PTR timer=0;uint64_t pending=0;bool english=true;
 std::string tr(const char* es,const char* en)const{return english?en:es;}
 static std::string editText(void* edit){String s;qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","?text@QLineEdit@@QEBA?AVQString@@XZ")(edit,&s);auto value=utf8(s);stringFree(s);return value;}
 static void editSet(void* edit,const std::string& value){NativeString s(value);qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setText@QLineEdit@@QEAAXAEBVQString@@@Z")(edit,&s);}
 void* edit(void* parent,const std::string& value,int maxLength) {
  auto p=allocate(0x100);qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QLineEdit@@QEAA@PEAVQWidget@@@Z")(p,parent);
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setMaxLength@QLineEdit@@QEAAXH@Z")(p,maxLength);editSet(p,value);return p;
 }
 telegram::Config settings(){return {editText(token),editText(chat),checked(enabled)};}
 void busy(bool value){for(auto p:{find,test,save,forget,token,chat,enabled})setEnabled(p,!value);}
 void request(telegram::Action action) {
  try{auto c=settings();pending=service->request(action,c);busy(true);setText(status,tr("Conectando con Telegram…","Connecting to Telegram…"));}
  catch(const std::exception& e){setText(status,e.what());}
 }
 void saveSettings() {
  try {
   auto c=settings();if(c.enabled&&!observerReady)throw std::runtime_error("Automatic completion detection is unavailable for this build. Save with notifications disabled.");
   telegram::saveConfig(c);service->configure(c);if(observerReady)startupError.clear();setText(status,c.enabled?tr("Guardado. Avisos activados.","Saved. Completion notifications enabled."):tr("Guardado. Avisos desactivados.","Saved. Completion notifications disabled."));
  }catch(const std::exception& e){setText(status,e.what());}
 }
 void forgetSettings() {
  try{telegram::forgetConfig();service->configure({});editSet(token,"");editSet(chat,"");setChecked(enabled,false);setText(status,tr("Configuración eliminada de Windows.","Settings removed from Windows Credential Manager."));}
  catch(const std::exception& e){setText(status,e.what());}
 }
 static void CALLBACK tick(HWND,UINT,UINT_PTR id,DWORD) noexcept {
  if(!active||active->timer!=id)return;
  try {
   if(active->pending){auto result=service->latest();if(result.ticket==active->pending){active->pending=0;active->busy(false);if(result.success&&!result.chat.empty())editSet(active->chat,result.chat);setText(active->status,result.message);}}
   setText(active->delivery,service->lastDelivery());
  }catch(...){KillTimer(nullptr,id);active->timer=0;}
 }
 Dialog() {
  if(taperMenu){String title;qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","?title@QMenu@@QEBA?AVQString@@XZ")(taperMenu,&title);auto s=utf8(title);stringFree(title);s.erase(std::remove(s.begin(),s.end(),'&'),s.end());english=s.find("Laser Tools")!=std::string::npos;}
  try{build();}catch(...){if(window)deleteQtObject(window);window=nullptr;throw;}
 }
 ~Dialog(){if(timer)KillTimer(nullptr,timer);active=nullptr;if(window)deleteQtObject(window);}
 void build() {
  auto c=service->settings();window=allocate(0x100);
  qt<void*(*)(void*,void*,int)>(L"Qt6Widgets.dll","??0QDialog@@QEAA@PEAVQWidget@@V?$QFlags@W4WindowType@Qt@@@@@Z")(window,mainWidget,0);
  NativeString title("Telegram Notifications");qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setWindowTitle@QWidget@@QEAAXAEBVQString@@@Z")(window,&title);
  qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?resize@QWidget@@QEAAXHH@Z")(window,620,450);
  auto root=boxLayout(true,window);
  auto intro=label(window,tr("1. Pega el token de BotFather.\n2. Envía /start a tu bot y pulsa Buscar chat.\n3. Verifica el mensaje de prueba, activa los avisos y guarda.","1. Paste your BotFather token.\n2. Send /start to your bot, then click Find chat.\n3. Check the test message, enable notifications, and Save."));addWidget(root,intro);
  auto form=allocate(0x100);qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QFormLayout@@QEAA@PEAVQWidget@@@Z")(form,nullptr);
  auto row=[&](const std::string& name,void* p){NativeString text(name);qt<void(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","?addRow@QFormLayout@@QEAAXAEBVQString@@PEAVQWidget@@@Z")(form,&text,p);};
  token=edit(window,c.token,256);qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setEchoMode@QLineEdit@@QEAAXW4EchoMode@1@@Z")(token,2);row("Bot token",token);
  chat=edit(window,c.chat,20);row("Chat ID",chat);addLayout(root,form);
  auto actions=boxLayout(false);find=button(window,tr("Buscar chat","Find chat"),[this]{request(telegram::Action::Discover);});test=button(window,tr("Enviar mensaje de prueba","Send test message"),[this]{request(telegram::Action::Test);});addWidget(actions,find);addWidget(actions,test);addLayout(root,actions);
  enabled=allocate(0x100);NativeString enableText(tr("Avisar al terminar una operación","Notify when an operation finishes"));
  qt<void*(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","??0QCheckBox@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(enabled,&enableText,window);setChecked(enabled,c.enabled&&observerReady);addWidget(root,enabled);
  status=label(window,startupError.empty()?tr("El token se guarda en las credenciales de Windows.","The token is stored in Windows Credential Manager."):startupError);
  qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setWordWrap@QLabel@@QEAAX_N@Z")(status,true);addWidget(root,status);
  delivery=label(window,service->lastDelivery());qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setWordWrap@QLabel@@QEAAX_N@Z")(delivery,true);addWidget(root,delivery);
  auto footer=boxLayout(false);forget=button(window,tr("Olvidar configuración","Forget settings"),[this]{forgetSettings();});save=button(window,tr("Guardar","Save"),[this]{saveSettings();});addWidget(footer,forget);addWidget(footer,save);
  addWidget(footer,button(window,tr("Cerrar","Close"),[this]{qt<void(*)(void*)>(L"Qt6Widgets.dll","?reject@QDialog@@UEAAXXZ")(window);}));addLayout(root,footer);
 }
 void run(){active=this;timer=SetTimer(nullptr,0,150,tick);if(!timer)throw std::runtime_error("Could not start Telegram status updates.");qt<int(*)(void*)>(L"Qt6Widgets.dll","?exec@QDialog@@UEAAHXZ")(window);}
};
static void open() {
 if(active)return;
 try{initialize();if(!service)throw std::runtime_error("Telegram sender could not be initialized.");Dialog dialog;dialog.run();}
 catch(const std::exception& e){MessageBoxA(mainHwnd,e.what(),"Telegram Notifications",MB_OK|MB_ICONERROR);}
}
}
