#pragma once
#include <functional>

// Qt objects are constructed/destructed by the host's Qt exports.
// Never share Qt C++ objects with a different Qt runtime or C++ ABI.
struct NativeString: String {
 explicit NativeString(const std::string& s){stringInit(*this,s.c_str());}
 ~NativeString(){stringFree(*this);}
};
static std::string utf8(const String& s) {
 const auto p=at<const wchar_t*>(const_cast<String*>(&s),8);
 auto n=at<int64_t>(const_cast<String*>(&s),16);
 if(!p||n<=0||n>32768)return {};
 int size=WideCharToMultiByte(CP_UTF8,0,p,int(n),nullptr,0,nullptr,nullptr);
 std::string text(size,'\0');WideCharToMultiByte(CP_UTF8,0,p,int(n),text.data(),size,nullptr,nullptr);return text;
}
#include "native_signal.h"
static void setText(void* label,const std::string& text) {
 NativeString s(text);qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setText@QLabel@@QEAAXAEBVQString@@@Z")(label,&s);
}
static void addWidget(void* layout,void* widget,int stretch=0) {
 qt<void(*)(void*,void*,int,int)>(L"Qt6Widgets.dll","?addWidget@QBoxLayout@@QEAAXPEAVQWidget@@HV?$QFlags@W4AlignmentFlag@Qt@@@@@Z")(layout,widget,stretch,0);
}
static void addLayout(void* layout,void* child,int stretch=0) {
 qt<void(*)(void*,void*,int)>(L"Qt6Widgets.dll","?addLayout@QBoxLayout@@QEAAXPEAVQLayout@@H@Z")(layout,child,stretch);
}
static void* boxLayout(bool vertical,void* parent=nullptr) {
 auto object=allocate(0x100);
 const char* name=vertical?(parent?"??0QVBoxLayout@@QEAA@PEAVQWidget@@@Z":"??0QVBoxLayout@@QEAA@XZ"):
                           (parent?"??0QHBoxLayout@@QEAA@PEAVQWidget@@@Z":"??0QHBoxLayout@@QEAA@XZ");
 if(parent)qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll",name)(object,parent);
 else qt<void*(*)(void*)>(L"Qt6Widgets.dll",name)(object);
 return object;
}
static void* label(void* parent,const std::string& value) {
 NativeString s(value);auto object=allocate(0x100);
 qt<void*(*)(void*,const void*,void*,int)>(L"Qt6Widgets.dll","??0QLabel@@QEAA@AEBVQString@@PEAVQWidget@@V?$QFlags@W4WindowType@Qt@@@@@Z")(object,&s,parent,0);
 return object;
}
static void* groupBox(void* parent,const std::string& value) {
 NativeString s(value);auto object=allocate(0x100);
 qt<void*(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","??0QGroupBox@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(object,&s,parent);
 return object;
}
static void* button(void* parent,const std::string& value,std::function<void()> clicked={}) {
 NativeString s(value);auto object=allocate(0x100);
 qt<void*(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","??0QPushButton@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(object,&s,parent);
 qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setAutoDefault@QPushButton@@QEAAX_N@Z")(object,false);
 if(clicked)connectCallback(object,"?clicked@QAbstractButton@@QEAAX_N@Z","?staticMetaObject@QAbstractButton@@2UQMetaObject@@B",L"Qt6Widgets.dll",parent,std::move(clicked));
 return object;
}
static void setEnabled(void* widget,bool value) {qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setEnabled@QWidget@@QEAAX_N@Z")(widget,value);}
static double spinValue(void* spin) {return spin?qt<double(*)(void*)>(L"Qt6Widgets.dll","?value@QDoubleSpinBox@@QEBANXZ")(spin):0;}
static void spinSet(void* spin,double value) {qt<void(*)(void*,double)>(L"Qt6Widgets.dll","?setValue@QDoubleSpinBox@@QEAAXN@Z")(spin,value);}
static void spinRange(void* spin,double low,double high) {qt<void(*)(void*,double,double)>(L"Qt6Widgets.dll","?setRange@QDoubleSpinBox@@QEAAXNN@Z")(spin,low,high);}
static int sliderValue(void* slider) {return qt<int(*)(void*)>(L"Qt6Widgets.dll","?value@QAbstractSlider@@QEBAHXZ")(slider);}
static void sliderSet(void* slider,int value) {qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setValue@QAbstractSlider@@QEAAXH@Z")(slider,value);}
static bool checked(void* check) {return qt<bool(*)(void*)>(L"Qt6Widgets.dll","?isChecked@QAbstractButton@@QEBA_NXZ")(check);}
static void setChecked(void* check,bool value) {
 qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setChecked@QAbstractButton@@QEAAX_N@Z")(check,value);
}

#include "native_settings.h"

static List* editorSelection() {
 auto gui=*reinterpret_cast<byte**>(base+profile->editorContext);
 return gui?reinterpret_cast<List*>(gui+0xe8):nullptr;
}

static void* visibleEditWindow(void* object,int depth=0) {
 if(depth>40)return nullptr;
 if(qt<bool(*)(void*,const char*)>(L"Qt6Core.dll","?inherits@QObject@@QEBA_NPEBD@Z")(object,"EditWindow")&&
    qt<bool(*)(void*)>(L"Qt6Widgets.dll","?isVisible@QWidget@@QEBA_NXZ")(object))return object;
 auto children=qt<const List*(*)(void*)>(L"Qt6Core.dll","?children@QObject@@QEBAAEBV?$QList@PEAVQObject@@@@XZ")(object);
 for(int64_t i=0;i<children->size;++i)
  if(auto editor=visibleEditWindow(children->data[i],depth+1))return editor;
 return nullptr;
}

static void refreshEditorSelection() {
 // Placement may start just as the user switches to another application.
 DWORD foregroundProcess=0;
 GetWindowThreadProcessId(GetForegroundWindow(),&foregroundProcess);
 if(foregroundProcess!=GetCurrentProcessId()||!IsWindowEnabled(mainHwnd))return;
 // Restore the active top-level window before setting focus on its canvas.
 qt<void(*)(void*)>(L"Qt6Widgets.dll","?activateWindow@QWidget@@QEAAXXZ")(mainWidget);
 if(auto editor=visibleEditWindow(mainWidget)) {
  fn<void(*)(void*)>(profile->updateToolSelection)(editor);
  qt<void(*)(void*)>(L"Qt6Widgets.dll","?setFocus@QWidget@@QEAAXXZ")(editor);
 }
}
