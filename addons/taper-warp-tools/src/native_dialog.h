#pragma once
#include <functional>
#include <array>
#include "preview_svg.h"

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
#include "geometry_reference.h"
#include "native_vessel_viewer.h"

struct PresetPicker {
 void *combo=nullptr,*replace=nullptr;
 int index() const {return qt<int(*)(void*)>(L"Qt6Widgets.dll","?currentIndex@QComboBox@@QEBAHXZ")(combo)-1;}
 void select(int index) {
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setCurrentIndex@QComboBox@@QEAAXH@Z")(combo,index+1);
 }
 void insert(int row,const std::string& text) {
  NativeString name(text);
  alignas(16) byte value[64]{};
  qt<void*(*)(void*,double)>(L"Qt6Core.dll","??0QVariant@@QEAA@N@Z")(value,0.);
  qt<void(*)(void*,int,const void*,const void*)>(L"Qt6Widgets.dll","?insertItem@QComboBox@@QEAAXHAEBVQString@@AEBVQVariant@@@Z")(combo,row,&name,value);
  qt<void(*)(void*)>(L"Qt6Core.dll","??1QVariant@@QEAA@XZ")(value);
 }
};

static void* taperMenu=nullptr;
struct NativeDialog;
static NativeDialog* activeDialog=nullptr;
struct NativeDialog {
 Session& source;
 NativeSettings settings;
 NativeVesselPreview vesselPreview;
 bool english=false,original=false,updating=false,failed=false;
 double unitScale=1,lastOffset=-1;
 int lastSlider=-1;
 void* dialog=nullptr;
 std::array<void*,6> spins{};
 void *positionSlider=nullptr,*curve=nullptr,*curveText=nullptr,*transition=nullptr,*preview=nullptr,*error=nullptr,*apply=nullptr,*zones=nullptr;
 void *strength=nullptr,*strengthText=nullptr;
 void *compensationCheck=nullptr,*pathNote=nullptr,*holdOriginal=nullptr,*previewTabs=nullptr;
 void *place=nullptr,*positionText=nullptr;
 void *pairCheck=nullptr,*designPositionBox=nullptr,*engravingPositionBox=nullptr,*selectionDimensions=nullptr;
 PresetPicker geometryPicker,positionPicker,rotationPicker;
 static constexpr std::array rotations{dtw::Rotation::None,dtw::Rotation::Clockwise,dtw::Rotation::Counterclockwise,dtw::Rotation::HalfTurn};
 std::vector<dtw::GeometryPreset> geometryPresets;
 std::vector<dtw::PositionPreset> positionPresets;
 static constexpr const char* positionKey="EngravingPositions/profiles";
 std::string unit="mm",lastRenderKey;
 UINT_PTR timer=0;
 static constexpr int placeReferenceResult=2;
 NativeDialog(Session& s):source(s),settings(s.single),vesselPreview(s,settings) {
  if(taperMenu) {
   String title;qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","?title@QMenu@@QEBA?AVQString@@XZ")(taperMenu,&title);
   auto name=utf8(title);stringFree(title);name.erase(std::remove(name.begin(),name.end(),'&'),name.end());english=name.find("Laser Tools")!=std::string::npos;
  }
  float scale=*reinterpret_cast<float*>(base+profile->unitScale);
  if(std::isfinite(scale)&&scale>0&&scale<1000)unitScale=scale;
  auto text=utf8(*reinterpret_cast<String*>(base+profile->unitSuffix));
  if(!text.empty()) {unit=text;while(!unit.empty()&&unit.front()==' ')unit.erase(unit.begin());}
  else if(std::abs(unitScale-1)>.0001)unit="in";
  try {build();}catch(...) {if(dialog){deleteQtObject(dialog);dialog=nullptr;}throw;}
 }
 ~NativeDialog(){if(timer)KillTimer(nullptr,timer);activeDialog=nullptr;vesselPreview.shutdown();if(dialog)deleteQtObject(dialog);}
 std::string tr(const char* es,const char* en)const{return english?en:es;}
 template<class Preset>
 void buildPicker(PresetPicker& picker,void* parent,void* layout,const std::string& title,
                  const std::string& empty,const std::vector<Preset>& entries,
                  std::function<void()> choose,std::function<void(bool)> savePreset) {
  addWidget(layout,label(parent,title));
  picker.combo=allocate(0x100);
  qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QComboBox@@QEAA@PEAVQWidget@@@Z")(picker.combo,parent);
  picker.insert(0,empty);
  for(size_t i=0;i<entries.size();++i)picker.insert(int(i+1),entries[i].name);
  addWidget(layout,picker.combo);
  auto buttons=boxLayout(false);
  addWidget(buttons,button(parent,tr("Guardar como…","Save as…"),[savePreset]{savePreset(false);}),1);
  picker.replace=button(parent,tr("Actualizar","Update"),[savePreset]{savePreset(true);});
  addWidget(buttons,picker.replace,1);addLayout(layout,buttons);
  connectCallback(picker.combo,"?activated@QComboBox@@QEAAXH@Z","?staticMetaObject@QComboBox@@2UQMetaObject@@B",L"Qt6Widgets.dll",parent,std::move(choose));
 }
 template<class Preset>
 int remembered(const std::vector<Preset>& entries,const char* key) {
  const auto name=settings.text(settings.prefix+key);
  const auto found=std::find_if(entries.begin(),entries.end(),[&](const auto& p){return p.name==name;});
  return found==entries.end()?-1:int(found-entries.begin());
 }
 std::string askPresetName(const std::string& details) {
  NativeString title(details.empty()?tr("Guardar perfil","Save profile"):tr("Guardar perfil de posición","Save Position Profile")),
   prompt(details.empty()?tr("Nombre del perfil","Profile name"):details+"\n"+tr("Nombre del perfil","Profile name")),initial("");
  String answer;bool accepted=false;
  qt<void*(*)(void*,void*,const void*,const void*,int,const void*,bool*,int,int)>(L"Qt6Widgets.dll","?getText@QInputDialog@@SA?AVQString@@PEAVQWidget@@AEBV2@1W4EchoMode@QLineEdit@@1PEA_NV?$QFlags@W4WindowType@Qt@@@@V?$QFlags@W4InputMethodHint@Qt@@@@@Z")(&answer,dialog,&title,&prompt,0,&initial,&accepted,0,0);
  auto name=utf8(answer);stringFree(answer);
  if(!accepted)return {};
  auto first=name.find_first_not_of(" \t\r\n");
  if(first==std::string::npos||name.size()>120||name.find_first_of("\r\n")!=std::string::npos)
   throw std::runtime_error(tr("Escribe un nombre de perfil válido.","Enter a valid profile name."));
  return name.substr(first,name.find_last_not_of(" \t\r\n")-first+1);
 }
 template<class Preset>
 bool savePreset(PresetPicker& picker,std::vector<Preset>& entries,const std::string& key,Preset value,bool replace,const std::string& details={}) {
  int index=picker.index();
  if(replace) {
   if(index<0||size_t(index)>=entries.size())return false;
   value.name=entries[index].name;
  } else {
   if(entries.size()>=100)throw std::runtime_error(tr("Ya hay 100 perfiles guardados.","There are already 100 saved profiles."));
   value.name=askPresetName(details);
   if(value.name.empty())return false;
   if(std::any_of(entries.begin(),entries.end(),[&](const auto& entry){return entry.name==value.name;}))
    throw std::runtime_error(tr("Ese nombre ya existe. Usa otro nombre o elige Actualizar.","That name already exists. Choose another name or use Update."));
   index=int(entries.size());
  }
  auto next=entries;
  if(replace)next[index]=std::move(value);
  else next.push_back(std::move(value));
  const auto previous=settings.text(key);
  settings.setTextValue(key,dtw::encodePresets(next));
  if(!settings.sync()) {
   settings.setTextValue(key,previous);
   throw std::runtime_error(tr("No se pudo guardar el perfil.","Could not save the profile."));
  }
  entries=std::move(next);
  if(!replace)picker.insert(index+1,entries[index].name);
  picker.select(index);
  return true;
 }
 void presetAction(const std::function<void()>& action) {
  try {action();}
  catch(const std::exception& e) {
   log(e.what());
   NativeString message(e.what()),title(tr("Perfiles","Profiles"));
   MessageBoxW(mainHwnd,at<const wchar_t*>(&message,8),at<const wchar_t*>(&title,8),MB_OK|MB_ICONINFORMATION);
  }
 }
 void chooseGeometry() {
  const int index=geometryPicker.index();
  setEnabled(geometryPicker.replace,index>=0);
  if(index<0)return;
  const auto& p=geometryPresets.at(index).geometry;
  const double values[]={p.top,p.upper,p.bottom,p.lower,p.height};
  for(int i=0;i<5;++i)if(spins[i])spinSet(spins[i],values[i]*unitScale);
  if(curve)sliderSet(curve,int(std::lround(p.curve*100)));
  sliderSet(strength,int(std::lround(p.strength*100)));
  update();
 }
 dtw::Rotation selectedRotation() const {
  return rotations.at(rotationPicker.index()+1);
 }
 std::optional<dtw::Placement> targetPosition() const {
  const int index=positionPicker.index();
  if(!checked(place)||index<0)return std::nullopt;
  auto saved=positionPresets.at(index).placement;
  saved.rotation=selectedRotation();
  return saved;
 }
 std::string positionSummary(dtw::Placement saved) const {
  std::ostringstream text;
  text<<std::fixed<<std::setprecision(std::abs(unitScale-1)<.0001?2:4)
   <<"X "<<saved.center.x*unitScale<<" "<<unit<<"  ·  Y "<<saved.center.y*unitScale<<" "<<unit;
  text<<(saved.geometryReference?tr("  ·  Centro del área","  ·  Area center"):tr("  ·  Centro","  ·  Center"));
  return text.str();
 }
 void showPosition() {
  const int index=positionPicker.index();
  setEnabled(positionPicker.replace,index>=0);setEnabled(place,index>=0);
  if(index<0) {
   rotationPicker.select(-1);
   setChecked(place,false);setText(positionText,tr("Sin posición guardada","No saved position"));return;
  }
  const auto& saved=positionPresets.at(index).placement;
  const auto rotation=std::find(rotations.begin(),rotations.end(),saved.rotation);
  rotationPicker.select(int(rotation-rotations.begin())-1);
  setText(positionText,positionSummary(saved));
 }
 std::string rotationText(dtw::Rotation rotation) const {
  switch(rotation) {
   case dtw::Rotation::Clockwise:return tr("90° horario","90° clockwise");
   case dtw::Rotation::Counterclockwise:return tr("90° antihorario","90° counterclockwise");
   case dtw::Rotation::HalfTurn:return "180°";
   default:return tr("0° — Sin giro","0° — No rotation");
  }
 }
 void placeGeometryReference() {
  const auto p=parameters();
  if(!dtw::validGeometry(p))throw std::runtime_error(tr("Revisa las medidas del recipiente.","Check the vessel dimensions."));
  const auto widgets=L"Qt6Widgets.dll";
  constexpr int toolWindow=0x0b; // Qt::Tool
  constexpr int doesNotAcceptFocus=0x00200000; // Qt::WindowDoesNotAcceptFocus
  auto panel=allocate(0x100);
  qt<void*(*)(void*,void*,int)>(widgets,"??0QDialog@@QEAA@PEAVQWidget@@V?$QFlags@W4WindowType@Qt@@@@@Z")(
   panel,mainWidget,toolWindow|doesNotAcceptFocus);
  struct PanelCleanup {void* panel;~PanelCleanup(){deleteQtObject(panel);}} cleanup{panel};
  NativeString title(tr("Colocar referencia geométrica","Place Geometry Reference"));
  qt<void(*)(void*,const void*)>(widgets,"?setWindowTitle@QWidget@@QEAAXAEBVQString@@@Z")(panel,&title);
  const auto turn=selectedRotation();
  const auto dimensions=dtw::referenceSize(p.height,turn);
  std::optional<dtw::Placement> saved;
  GeometryReference* guide=nullptr;
  auto layout=boxLayout(true,panel);
  auto instructions=label(panel,tr("Mueve o gira el rectángulo T1 en el lienzo.","Move or rotate the T1 rectangle on the canvas."));
  addWidget(layout,instructions);
  auto buttons=boxLayout(false);
  auto confirmButton=button(panel,tr("Confirmar posición","Confirm Position"),[&,this]{
   const auto center=guide->center();
   if(!center) {
    setText(instructions,tr("No se encontró el rectángulo de referencia.","Could not find the reference rectangle."));
    return;
   }
   const auto angle=guide->rotation(turn,source.flip);
   if(!angle) {
    setText(instructions,tr("Usa un giro de 0°, 90° o 180°.","Use a rotation of 0°, 90°, or 180°."));
    return;
   }
   saved=dtw::Placement{*center,*angle,true};
   qt<void(*)(void*)>(L"Qt6Widgets.dll","?accept@QDialog@@UEAAXXZ")(panel);
  });
  auto cancelButton=button(panel,tr("Cancelar","Cancel"),[panel]{
   qt<void(*)(void*)>(L"Qt6Widgets.dll","?reject@QDialog@@UEAAXXZ")(panel);
  });
  constexpr int noFocus=0; // Qt::NoFocus
  const auto setFocusPolicy=qt<void(*)(void*,int)>(widgets,"?setFocusPolicy@QWidget@@QEAAXW4FocusPolicy@Qt@@@Z");
  setFocusPolicy(panel,noFocus);
  setFocusPolicy(confirmButton,noFocus);
  setFocusPolicy(cancelButton,noFocus);
  addWidget(buttons,confirmButton);
  addWidget(buttons,cancelButton);
  addLayout(layout,buttons);
  alignas(16) byte loop[128]{};
  qt<void*(*)(void*,void*)>(L"Qt6Core.dll","??0QEventLoop@@QEAA@PEAVQObject@@@Z")(loop,nullptr);
  struct LoopCleanup {void* loop;~LoopCleanup(){qt<void(*)(void*)>(L"Qt6Core.dll","??1QEventLoop@@UEAA@XZ")(loop);}} loopCleanup{loop};
  int result=0;
  connectCallback(panel,"?finished@QDialog@@QEAAXH@Z","?staticMetaObject@QDialog@@2UQMetaObject@@B",widgets,panel,[&]{
   result=qt<int(*)(void*)>(L"Qt6Widgets.dll","?result@QDialog@@QEBAHXZ")(panel);
   qt<void(*)(void*,int)>(L"Qt6Core.dll","?exit@QEventLoop@@QEAAXH@Z")(loop,result);
  });
  {
   GeometryReference reference(source,dimensions);
   guide=&reference;
   constexpr int showWithoutActivating=98; // Qt::WA_ShowWithoutActivating
   qt<void(*)(void*,int,bool)>(widgets,"?setAttribute@QWidget@@QEAAXW4WidgetAttribute@Qt@@_N@Z")(panel,showWithoutActivating,true);
   qt<void(*)(void*)>(widgets,"?show@QWidget@@QEAAXXZ")(panel);
   reference.refreshSelection();
   // Reapply focus once the message loop has handled the window transition.
   timer=SetTimer(nullptr,0,USER_TIMER_MINIMUM,finishPlacementFocus);
   qt<int(*)(void*,int)>(L"Qt6Core.dll","?exec@QEventLoop@@QEAAHV?$QFlags@W4ProcessEventsFlag@QEventLoop@@@@@Z")(loop,0);
   if(timer) {
    KillTimer(nullptr,timer);
    timer=0;
   }
  }
  if(result!=1||!saved||!IsWindow(mainHwnd))return;
  if(savePreset(positionPicker,positionPresets,positionKey,dtw::PositionPreset{"",*saved},false,
     positionSummary(*saved)+"  ·  "+rotationText(saved->rotation))) {
   showPosition();setChecked(place,true);
  }
 }
 void buildEngravingPosition(void* root) {
  auto group=groupBox(dialog,tr("Posición de grabado","Engraving position"));
  engravingPositionBox=group;
  auto layout=boxLayout(false,group),profilesLayout=boxLayout(true),placement=boxLayout(true);
  buildPicker(positionPicker,group,profilesLayout,tr("Perfil de posición","Position profile"),
   tr("Sin perfil","No profile"),positionPresets,[this]{showPosition();},
   [this](bool replace){presetAction([&]{
    auto saved=dtw::Placement{{(source.minx+source.maxx)/2,(source.miny+source.maxy)/2},selectedRotation()};
    const int index=positionPicker.index();
    if(replace&&index>=0&&positionPresets.at(index).placement.geometryReference) {
     saved=positionPresets.at(index).placement;
     saved.rotation=selectedRotation();
    }
    const auto center=saved.center;
    if(!dtw::validPosition(center))throw std::runtime_error(tr("La posición está fuera de rango.","Position is out of range."));
    savePreset(positionPicker,positionPresets,positionKey,dtw::PositionPreset{"",saved},replace);
    showPosition();
   });});
  NativeString text(tr("Colocar en la posición guardada","Place at saved position"));
  place=allocate(0x100);
  qt<void*(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","??0QCheckBox@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(place,&text,group);
  positionText=label(group,"");
  addWidget(placement,place);addWidget(placement,positionText);
  auto rotationRow=boxLayout(false);
  addWidget(rotationRow,label(group,tr("Rotación al colocar","Placement rotation")));
  rotationPicker.combo=allocate(0x100);
  qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QComboBox@@QEAA@PEAVQWidget@@@Z")(rotationPicker.combo,group);
  for(size_t i=0;i<rotations.size();++i)rotationPicker.insert(int(i),rotationText(rotations[i]));
  addWidget(rotationRow,rotationPicker.combo);addLayout(placement,rotationRow);
  addWidget(placement,button(group,tr("Colocar referencia geométrica…","Place Geometry Reference…"),
   [this]{qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?done@QDialog@@UEAAXH@Z")(dialog,placeReferenceResult);}));
  addLayout(layout,profilesLayout);addLayout(layout,placement,1);addWidget(root,group);
  positionPicker.select(remembered(positionPresets,"lastPositionProfile"));
  setChecked(place,settings.get("placeAtSavedPosition",0)!=0);
  showPosition();
 }
 void row(void* form,const std::string& name,void* widget) {
  NativeString text(name);qt<void(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","?addRow@QFormLayout@@QEAAXAEBVQString@@PEAVQWidget@@@Z")(form,&text,widget);
 }
 void* spin(void* parent,double value,bool zeroAllowed=false) {
  auto object=allocate(0x100);qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QDoubleSpinBox@@QEAA@PEAVQWidget@@@Z")(object,parent);
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setDecimals@QDoubleSpinBox@@QEAAXH@Z")(object,std::abs(unitScale-1)<.0001?2:4);
  spinRange(object,zeroAllowed?0:.01*unitScale,10000*unitScale);
  NativeString suffix(" "+unit);qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setSuffix@QDoubleSpinBox@@QEAAXAEBVQString@@@Z")(object,&suffix);
  spinSet(object,value*unitScale);return object;
 }
 void* slider(void* parent,int maximum,int value) {
  auto object=allocate(0x100);qt<void*(*)(void*,int,void*)>(L"Qt6Widgets.dll","??0QSlider@@QEAA@W4Orientation@Qt@@PEAVQWidget@@@Z")(object,1,parent);
  qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?setRange@QAbstractSlider@@QEAAXHH@Z")(object,0,maximum);sliderSet(object,value);return object;
 }
 void build() {
  dialog=allocate(0x100);qt<void*(*)(void*,void*,int)>(L"Qt6Widgets.dll","??0QDialog@@QEAA@PEAVQWidget@@V?$QFlags@W4WindowType@Qt@@@@@Z")(dialog,mainWidget,0);
  NativeString title(source.single?"Taper Warp v2":"Dual Taper Warp");
  qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setWindowTitle@QWidget@@QEAAXAEBVQString@@@Z")(dialog,&title);
  qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?resize@QWidget@@QEAAXHH@Z")(dialog,1100,800);
  auto root=boxLayout(true,dialog),body=boxLayout(false),left=boxLayout(true),right=boxLayout(true);
  addLayout(root,body,1);addLayout(body,left);addLayout(body,right,1);
  auto group=groupBox(dialog,tr("Geometría del recipiente","Vessel geometry"));
  auto geometryLayout=boxLayout(true,group);
  const auto geometryKey=settings.prefix+"geometryProfiles";
  geometryPresets=dtw::decodePresets<dtw::GeometryPreset>(settings.text(geometryKey),
   [this](const auto& p){return dtw::validGeometry(p.geometry)&&(!source.single||(!p.geometry.upper&&!p.geometry.lower&&!p.geometry.curve));});
  positionPresets=dtw::decodePresets<dtw::PositionPreset>(settings.text(positionKey),
   [](const auto& p){return dtw::validPosition(p.placement.center);});
  buildPicker(geometryPicker,group,geometryLayout,tr("Perfil de geometría","Geometry profile"),
   tr("Personalizado","Custom"),geometryPresets,[this]{chooseGeometry();},
   [this,geometryKey](bool replace){presetAction([&]{
    auto p=parameters();
    if(!dtw::validGeometry(p))throw std::runtime_error(tr("Revisa las medidas del recipiente.","Check the vessel dimensions."));
    savePreset(geometryPicker,geometryPresets,geometryKey,dtw::GeometryPreset{"",p},replace);
    setEnabled(geometryPicker.replace,geometryPicker.index()>=0);
   });});
  geometryPicker.select(remembered(geometryPresets,"lastGeometryProfile"));
  setEnabled(geometryPicker.replace,geometryPicker.index()>=0);
  auto form=allocate(0x100);qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QFormLayout@@QEAA@PEAVQWidget@@@Z")(form,nullptr);
  addLayout(geometryLayout,form);
  const double defaults[]={source.single?87.:80.,source.single?0.:60.,source.single?73.:70.,source.single?0.:20.,source.single?143.:108.};
  const char* keys[]={"topDiameter","upperStraight","bottomDiameter","lowerStraight","referenceHeight"};
  const std::string names[]={tr("Diámetro superior","Top diameter"),tr("Recta superior","Upper straight"),tr("Diámetro inferior","Bottom diameter"),tr("Recta inferior","Lower straight"),source.single?tr("Altura de referencia","Reference height"):tr("Altura total","Total height")};
  for(int i=0;i<5;i++)if(!source.single||i==0||i==2||i==4) {
   spins[i]=spin(group,settings.get(keys[i],defaults[i]),i==1||i==3);row(form,names[i],spins[i]);
  }
  if(!source.single) {
   curve=slider(group,100,int(std::clamp(settings.get("curvePercent",49),0.,100.)));
   curveText=label(group,"");auto cr=boxLayout(false);addWidget(cr,curve,1);addWidget(cr,curveText);
   NativeString name(tr("Intensidad de curva","Curve strength"));
   qt<void(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","?addRow@QFormLayout@@QEAAXAEBVQString@@PEAVQLayout@@@Z")(form,&name,cr);
   transition=label(group,"");row(form,tr("Transición","Transition"),transition);
  }
  strength=slider(group,100,int(std::clamp(settings.get("deformationPercent",100),0.,100.)));
  strengthText=label(group,"");auto amountRow=boxLayout(false);addWidget(amountRow,strength,1);addWidget(amountRow,strengthText);
  NativeString amountName(tr("Deformación","Deformation"));
  qt<void(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","?addRow@QFormLayout@@QEAAXAEBVQString@@PEAVQLayout@@@Z")(form,&amountName,amountRow);
  NativeString compensationText(tr("Aplicar compensación","Apply compensation"));
  compensationCheck=allocate(0x100);
  qt<void*(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","??0QCheckBox@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(compensationCheck,&compensationText,group);
  setChecked(compensationCheck,true);
  addWidget(geometryLayout,compensationCheck);
  addWidget(left,group);
  if(source.vesselDesigns) {
   NativeString text(tr("Frente y reverso","Front and back"));
   pairCheck=qt<void*(*)(void*,const void*,void*)>(L"Qt6Widgets.dll",
    "??0QCheckBox@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(allocate(0x100),&text,dialog);
   setChecked(pairCheck,source.shapes[0].grouped&&source.shapes[1].grouped);
   addWidget(left,pairCheck);
  }
  auto position=groupBox(dialog,tr("Posición del diseño","Design position")),pl=boxLayout(true,position);
  designPositionBox=position;
  addWidget(pl,label(position,tr("Desde el borde superior","Distance from top")));
  const double H=spinValue(spins[4])/unitScale;
  const double maxOffset=std::max(0.,H-(source.maxy-source.miny));
  spins[5]=spin(position,std::clamp(settings.get("offset",maxOffset/2),0.,maxOffset),true);spinRange(spins[5],0,maxOffset*unitScale);
  addWidget(pl,spins[5]);positionSlider=slider(position,10000,maxOffset?int(spinValue(spins[5])/unitScale/maxOffset*10000):0);addWidget(pl,positionSlider);
  lastOffset=spinValue(spins[5]);lastSlider=sliderValue(positionSlider);
  addWidget(pl,button(position,tr("Centrar verticalmente","Center vertically"),[this]{spinSet(spins[5],std::max(0.,spinValue(spins[4])-(source.maxy-source.miny)*unitScale)/2);update();}));
  addWidget(pl,label(position,tr("La altura del diseño se conserva.","Design height is preserved.")));addWidget(left,position);
  std::ostringstream dims;dims<<std::fixed<<std::setprecision(2)<<(source.maxx-source.minx)*unitScale<<" × "<<(source.maxy-source.miny)*unitScale<<" "<<unit;
  selectionDimensions=label(dialog,tr("Selección: ","Selection: ")+dims.str());
  addWidget(left,selectionDimensions);
  pathNote=label(dialog,"");
  qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setWordWrap@QLabel@@QEAAX_N@Z")(pathNote,true);addWidget(left,pathNote);
  error=label(dialog,"");qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setWordWrap@QLabel@@QEAAX_N@Z")(error,true);addWidget(left,error);
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?addStretch@QBoxLayout@@QEAAXH@Z")(left,1);
  previewTabs=qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QTabWidget@@QEAA@PEAVQWidget@@@Z")(allocate(0x100),dialog);
  const auto widget=qt<void*(*)(void*,void*,int)>(L"Qt6Widgets.dll","??0QWidget@@QEAA@PEAV0@V?$QFlags@W4WindowType@Qt@@@@@Z");
  const auto addTab=qt<int(*)(void*,void*,const void*)>(L"Qt6Widgets.dll","?addTab@QTabWidget@@QEAAHPEAVQWidget@@AEBVQString@@@Z");
  auto tab3d=widget(allocate(0x100),previewTabs,0);
  auto tab2d=widget(allocate(0x100),previewTabs,0);
  NativeString text3d("3D"),text2d("2D");
  vesselPreview.mount(tab3d,english,unitScale);
  addTab(previewTabs,tab3d,&text3d);
  addTab(previewTabs,tab2d,&text2d);
  addWidget(right,previewTabs,1);
  auto layout2d=boxLayout(true,tab2d);
  preview=label(tab2d,"");
  qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setWordWrap@QLabel@@QEAAX_N@Z")(preview,true);
  qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?setMinimumSize@QWidget@@QEAAXHH@Z")(preview,610,480);
  qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?setSizePolicy@QWidget@@QEAAXW4Policy@QSizePolicy@@0@Z")(preview,13,13);
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setAlignment@QLabel@@QEAAXV?$QFlags@W4AlignmentFlag@Qt@@@@@Z")(preview,0x84);addWidget(layout2d,preview,1);
  auto options=boxLayout(false);
  holdOriginal=button(tab2d,tr("Mantener para ver original","Hold to view original"));addWidget(options,holdOriginal);
  connectCallback(holdOriginal,"?pressed@QAbstractButton@@QEAAXXZ","?staticMetaObject@QAbstractButton@@2UQMetaObject@@B",L"Qt6Widgets.dll",dialog,[this]{original=true;update();});
  connectCallback(holdOriginal,"?released@QAbstractButton@@QEAAXXZ","?staticMetaObject@QAbstractButton@@2UQMetaObject@@B",L"Qt6Widgets.dll",dialog,[this]{original=false;update();});
  NativeString ztext(source.single?tr("Mostrar referencia","Show reference"):tr("Mostrar zonas","Show zones"));
  zones=allocate(0x100);qt<void*(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","??0QCheckBox@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(zones,&ztext,tab2d);
  qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setChecked@QAbstractButton@@QEAAX_N@Z")(zones,settings.get("showZones",1)!=0);
  addWidget(options,zones);addLayout(layout2d,options);
  buildEngravingPosition(root);
  auto buttons=allocate(0x100);qt<void*(*)(void*,int,void*)>(L"Qt6Widgets.dll","??0QDialogButtonBox@@QEAA@V?$QFlags@W4StandardButton@QDialogButtonBox@@@@PEAVQWidget@@@Z")(buttons,0x400|0x400000,dialog);
  apply=qt<void*(*)(void*,int)>(L"Qt6Widgets.dll","?button@QDialogButtonBox@@QEBAPEAVQPushButton@@W4StandardButton@1@@Z")(buttons,0x400);
  NativeString atext(tr("Aplicar","Apply"));qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setText@QAbstractButton@@QEAAXAEBVQString@@@Z")(apply,&atext);
  connectCallback(buttons,"?accepted@QDialogButtonBox@@QEAAXXZ","?staticMetaObject@QDialogButtonBox@@2UQMetaObject@@B",L"Qt6Widgets.dll",dialog,[this]{applyChanges();});
  connectCallback(buttons,"?rejected@QDialogButtonBox@@QEAAXXZ","?staticMetaObject@QDialogButtonBox@@2UQMetaObject@@B",L"Qt6Widgets.dll",dialog,[this]{qt<void(*)(void*)>(L"Qt6Widgets.dll","?reject@QDialog@@UEAAXXZ")(dialog);});
  connectCallback(compensationCheck,"?toggled@QAbstractButton@@QEAAX_N@Z","?staticMetaObject@QAbstractButton@@2UQMetaObject@@B",L"Qt6Widgets.dll",dialog,[this]{original=false;update();});
  connectCallback(place,"?toggled@QAbstractButton@@QEAAX_N@Z","?staticMetaObject@QAbstractButton@@2UQMetaObject@@B",L"Qt6Widgets.dll",dialog,[this]{update();});
  connectCallback(previewTabs,"?currentChanged@QTabWidget@@QEAAXH@Z","?staticMetaObject@QTabWidget@@2UQMetaObject@@B",L"Qt6Widgets.dll",dialog,[this]{original=false;update();});
  if(pairCheck)connectCallback(pairCheck,"?toggled@QAbstractButton@@QEAAX_N@Z","?staticMetaObject@QAbstractButton@@2UQMetaObject@@B",
                              L"Qt6Widgets.dll",dialog,[this]{showFaceMode();update();});
  showFaceMode();
  addWidget(root,buttons);settings.geometry(dialog,false);
 }
 bool pairMode()const {return pairCheck&&checked(pairCheck);}
 void showFaceMode() {
  if(!pairCheck)return;
  const bool pair=pairMode();
  const auto visible=qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setVisible@QWidget@@UEAAX_N@Z");
  visible(designPositionBox,!pair);
  visible(engravingPositionBox,!pair);
  visible(selectionDimensions,!pair);
  visible(apply,!pair);
  NativeString compensation(pair?tr("Compensar vista previa","Compensate preview"):tr("Aplicar compensación","Apply compensation"));
  qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setText@QAbstractButton@@QEAAXAEBVQString@@@Z")(compensationCheck,&compensation);
  qt<void(*)(void*,int,bool)>(L"Qt6Widgets.dll","?setTabEnabled@QTabWidget@@QEAAXH_N@Z")(previewTabs,1,!pair);
 }
 Params parameters()const {
  return {spinValue(spins[0])/unitScale,spinValue(spins[1])/unitScale,
          spinValue(spins[2])/unitScale,spinValue(spins[3])/unitScale,
          spinValue(spins[4])/unitScale,curve?sliderValue(curve)/100.:0.,spinValue(spins[5])/unitScale,sliderValue(strength)/100.};
 }
 std::string displayedLength(double value)const {
  std::ostringstream text;
  text.imbue(std::locale::classic());
  text<<std::fixed<<std::setprecision(std::abs(unitScale-1)<.0001?2:4)<<value<<" "<<unit;
  return text.str();
 }
 std::string fitLimit(double value,bool minimum)const {
  const double factor=std::abs(unitScale-1)<.0001?100.:10000.;
  const double scaled=value*unitScale*factor;
  const double rounded=minimum?std::ceil(scaled):std::floor(scaled);
  return displayedLength(rounded/factor);
 }
 std::string fitMessage(dtw::ArtworkFit fit,const Params& p,double designHeight)const {
  switch(fit) {
   case dtw::ArtworkFit::TooTall: {
    const auto heightField=source.single?tr("«Altura de referencia»","Reference height"):
                                         tr("«Altura total»","Total height");
    return tr("El diseño supera la altura útil de ","The design exceeds the available height of ")
           +displayedLength(p.height*unitScale)+tr(".\nPara que quepa, ajusta ",".\nSet ")
           +heightField+tr(" a un mínimo de "," to at least ")
           +fitLimit(designHeight-dtw::fitTolerance,true)
           +tr(" o reduce la altura del diseño."," or reduce the height of the design.");
   }
   case dtw::ArtworkFit::OffsetOutside:
    return tr("El desplazamiento deja parte del diseño fuera del área.\nDistancia máxima desde el borde superior: ",
              "The offset puts part of the design outside the area.\nMaximum distance from the top: ")
           +fitLimit(std::max(0.,p.height-designHeight+dtw::fitTolerance),false)+".";
   case dtw::ArtworkFit::InvalidGeometry:
    if(!source.single&&p.height<=p.upper+p.lower)
     return tr("La altura total debe superar la suma de las dos zonas rectas.",
               "Total height must exceed the combined straight sections.");
    return tr("Revisa los diámetros y las alturas del recipiente.",
              "Check the vessel diameters and heights.");
   case dtw::ArtworkFit::Fits:
    return {};
  }
  return {};
 }
 void showPreviewUnavailable(const std::string& reason) {
  lastRenderKey.clear();
  const auto message=tr("⚠ Vista previa no disponible\n\n","⚠ Preview unavailable\n\n")+reason;
  setText(preview,message);
  vesselPreview.showUnavailable(message);
 }
 dtw::PreviewTheme theme()const {
  auto palette=qt<const void*(*)(void*)>(L"Qt6Widgets.dll","?palette@QWidget@@QEBAAEBVQPalette@@XZ")(preview);
  auto color=[&](int role){auto c=qt<const void*(*)(const void*,int,int)>(L"Qt6Gui.dll","?color@QPalette@@QEBAAEBVQColor@@W4ColorGroup@1@W4ColorRole@1@@Z")(palette,0,role);
   unsigned rgba=qt<unsigned(*)(const void*)>(L"Qt6Gui.dll","?rgba@QColor@@QEBAIXZ")(c);
   std::ostringstream s;s<<"#"<<std::hex<<std::setw(6)<<std::setfill('0')<<(rgba&0xffffff);return s.str();};
  return {color(9),color(0),color(12)};
 }
 void update() {
  if(updating||failed)return;updating=true;
  try {
   const bool pair=pairMode();
   const double designHeight=pair?std::max((*source.vesselDesigns)[0].height,(*source.vesselDesigns)[1].height):
                                  source.maxy-source.miny;
   auto p=parameters();
   if(pair) {
    p.offset=0;
   } else {
    double maxOffset=std::max(0.,spinValue(spins[4])-designHeight*unitScale);
    spinRange(spins[5],0,maxOffset);
    int sv=sliderValue(positionSlider);double ov=spinValue(spins[5]);
    if(sv!=lastSlider&&ov==lastOffset) {spinSet(spins[5],maxOffset*sv/10000.);ov=spinValue(spins[5]);}
    else {sv=maxOffset?int(std::lround(ov/maxOffset*10000)):0;sliderSet(positionSlider,sv);}
    lastOffset=ov;lastSlider=sv;p=parameters();
   }
   if(curveText)setText(curveText,std::to_string(sliderValue(curve))+" %");
   setText(strengthText,std::to_string(sliderValue(strength))+" %");
   if(transition) {std::ostringstream value;value<<std::fixed<<std::setprecision(2)<<(p.height-p.upper-p.lower)*unitScale<<" "<<unit;setText(transition,value.str());}
   const auto fit=dtw::artworkFit(p,designHeight);
   const bool compensate=checked(compensationCheck);
   const auto position=pair?std::nullopt:targetPosition();
   const bool showOriginal=original||!compensate;
   setEnabled(holdOriginal,compensate);
   setEnabled(strength,compensate);
   setEnabled(apply,!pair&&dtw::canApply(compensate,position,fit));
   setText(pathNote,pair?tr("Ajusta las caras en la vista 3D. Este modo prepara vistas para exportar.",
                            "Adjust the faces in the 3D view. This mode prepares previews for export."):
    compensate||(position&&position->rotation!=dtw::Rotation::None)
    ?tr("Los vectores se convierten en trazados subdivididos.","Vectors are converted to subdivided paths."):"");
   setText(error,!pair&&!compensate&&!position
    ?tr("Elige un perfil y activa Colocar en la posición guardada.",
        "Choose a profile and enable Place at saved position."):"");
   if(fit!=dtw::ArtworkFit::Fits) {
    showPreviewUnavailable(fitMessage(fit,p,designHeight));
    updating=false;
    return;
   }
   if(qt<int(*)(void*)>(L"Qt6Widgets.dll","?currentIndex@QTabWidget@@QEBAHXZ")(previewTabs)==0) {
    if(qt<bool(*)(void*)>(L"Qt6Widgets.dll","?isVisible@QWidget@@QEBA_NXZ")(dialog))
     vesselPreview.update(p,compensate,pair);
    updating=false;
    return;
   }
   auto r=qt<const int*(*)(void*)>(L"Qt6Widgets.dll","?geometry@QWidget@@QEBAAEBVQRect@@XZ")(preview);
   int width=std::clamp(r[2]-r[0]+1,610,2400),height=std::clamp(r[3]-r[1]+1,480,1800);
   const auto colors=theme();bool showZones=checked(zones);
   std::ostringstream key;key.imbue(std::locale::classic());key<<std::setprecision(17)<<p.top<<','<<p.upper<<','<<p.bottom<<','<<p.lower<<','<<p.height<<','<<p.curve<<','<<p.offset<<','<<p.strength<<','<<width<<','<<height<<','<<showOriginal<<','<<showZones<<','<<colors.background<<colors.text<<colors.accent;
   if(key.str()!=lastRenderKey) {
    auto svg=dtw::previewSvg(p,source.single,source.maxx-source.minx,source.previewPaths,width,height,showOriginal,showZones,english,unitScale,unit,colors);
    alignas(16) byte pixmap[128]{};
    qt<void*(*)(void*)>(L"Qt6Gui.dll","??0QPixmap@@QEAA@XZ")(pixmap);
    bool loaded=qt<bool(*)(void*,const byte*,unsigned,const char*,int)>(L"Qt6Gui.dll","?loadFromData@QPixmap@@QEAA_NPEBEIPEBDV?$QFlags@W4ImageConversionFlag@Qt@@@@@Z")(pixmap,reinterpret_cast<const byte*>(svg.data()),unsigned(svg.size()),"SVG",0);
    if(loaded)qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setPixmap@QLabel@@QEAAXAEBVQPixmap@@@Z")(preview,pixmap);
    qt<void(*)(void*)>(L"Qt6Gui.dll","??1QPixmap@@UEAA@XZ")(pixmap);
    if(!loaded)throw std::runtime_error(tr("El renderizador SVG de Qt no pudo dibujar la vista previa.","Qt could not render the SVG preview."));
    lastRenderKey=key.str();
   }
  }catch(const std::exception& e){
   log(e.what());
   showPreviewUnavailable(tr("No se pudo dibujar la vista previa. Consulta bridge.log.",
                             "Could not draw the preview. See bridge.log."));
   setEnabled(apply,false);
   failed=true;
  }
  updating=false;
 }
 void applyChanges() {
  if(pairMode())return;
  try {update();if(failed)return;commit(source,parameters(),targetPosition(),checked(compensationCheck));qt<void(*)(void*)>(L"Qt6Widgets.dll","?accept@QDialog@@UEAAXXZ")(dialog);}
  catch(const std::exception& e) {
   if(undoGroup){fn<void(*)(void*)>(profile->rollbackUndo)(undoGroup);deleteShape(undoGroup);undoGroup=nullptr;}
   log(e.what());setText(error,e.what());setEnabled(apply,false);failed=true;
  }
 }
 void save() {
  settings.geometry(dialog,true);
  const int geometryIndex=geometryPicker.index(),positionIndex=positionPicker.index();
  settings.setTextValue(settings.prefix+"lastGeometryProfile",geometryIndex<0?"":geometryPresets.at(geometryIndex).name);
  const bool pair=pairMode();
  if(!pair) {
   settings.setTextValue(settings.prefix+"lastPositionProfile",positionIndex<0?"":positionPresets.at(positionIndex).name);
   settings.set("placeAtSavedPosition",checked(place)?1:0);
  }
  try {
   auto p=parameters();
   if(pair) {
    p.offset=0;
    if(dtw::artworkFit(p,std::max((*source.vesselDesigns)[0].height,(*source.vesselDesigns)[1].height))!=dtw::ArtworkFit::Fits)return;
   } else validate(p,source);
   const char* keys[]={"topDiameter","upperStraight","bottomDiameter","lowerStraight","referenceHeight","offset"};
   double values[]={p.top,p.upper,p.bottom,p.lower,p.height,p.offset};
   for(int i=0;i<(pair?5:6);i++)settings.set(keys[i],values[i]);
   settings.set("curvePercent",p.curve*100);settings.set("showZones",checked(zones)?1:0);
   settings.set("deformationPercent",p.strength*100);
  }catch(const std::exception&){/* Keep previous valid dimensions. */}
 }
 static void CALLBACK finishPlacementFocus(HWND,UINT,UINT_PTR timerId,DWORD) {
  if(!activeDialog||activeDialog->timer!=timerId)return;
  KillTimer(nullptr,timerId);
  activeDialog->timer=0;
  try {GeometryReference::refreshSelection();}
  catch(const std::exception& error) {log(error.what());}
 }
 static void CALLBACK tick(HWND,UINT,UINT_PTR,DWORD){if(activeDialog)activeDialog->update();}
 int exec() {
  activeDialog=this;
  int result=0;
  do {
   update();timer=SetTimer(nullptr,0,125,tick);
   if(!timer)throw std::runtime_error(tr("No se pudo actualizar la vista previa.","Could not update the preview."));
   result=qt<int(*)(void*)>(L"Qt6Widgets.dll","?exec@QDialog@@UEAAHXZ")(dialog);
   KillTimer(nullptr,timer);timer=0;
   if(result==placeReferenceResult)presetAction([this]{placeGeometryReference();});
  }while(result==placeReferenceResult&&IsWindow(mainHwnd));
  if(IsWindow(mainHwnd))save();
  return result;
 }
};
