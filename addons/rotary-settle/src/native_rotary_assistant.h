#pragma once

#include "native_rotary_settle.h"
#include "../../rotary-shape-check/src/native_rotary_test_pattern.h"

namespace rotary_assistant_ui {
constexpr auto widgets=L"Qt6Widgets.dll";

class Assistant {
 static constexpr int insertPatternResult=2;
 const bool english;
 void *window=nullptr,*limits=nullptr,*result=nullptr,*select=nullptr;
 void *enableDelay=nullptr,*duration=nullptr,*saveStatus=nullptr;
 std::optional<rotary_shape_check::Scope> validated;

 const char* tr(const char* es,const char* en) const {return english?en:es;}

 static void visible(void* widget,bool show) {
  qt<void(*)(void*,bool)>(widgets,"?setVisible@QWidget@@UEAAX_N@Z")(widget,show);
 }

 static void* wrappedLabel(void* parent,const std::string& text) {
  auto value=label(parent,text);
  qt<void(*)(void*,bool)>(widgets,"?setWordWrap@QLabel@@QEAAX_N@Z")(value,true);
  return value;
 }

 void updateValidation(bool runCheck) {
  validated.reset();
  visible(select,false);
  visible(result,false);
  try {
   auto scope=rotary_shape_check::activeSelection(english);
   const auto& settings=scope.settings;
   std::ostringstream limit;
   limit.imbue(std::locale::classic());
   limit<<tr("Selección actual · Eje ","Current selection · Axis ")
        <<(settings.axis==rotary_shape_check::Axis::x?'X':'Y')
        <<tr(" · Tamaño máximo "," · Max Shape Size ")<<std::fixed<<std::setprecision(3)<<settings.maximum<<" mm";
   if(!settings.whole)
    limit<<'\n'<<tr("La opción de grabar formas completas está desactivada.",
                    "Run Whole Shapes, If Possible is off.");
   setText(limits,limit.str());
   if(!runCheck)return;

   const auto report=rotary_shape_check::inspectSelection(scope);
   std::ostringstream text;
   text.imbue(std::locale::classic());
   if(scope.selected.empty())
    text<<tr("Selecciona las formas que quieres validar en el lienzo.","Select the shapes you want to check on the canvas.");
   else if(!report.total)
    text<<tr("La selección no tiene formas con salida habilitada.","The selection has no shapes with output enabled.");
   else if(!report.oversized)
    text<<tr("Todas las formas cumplen el límite. Formas revisadas: ",
             "All shapes fit the limit. Shapes checked: ")<<report.total;
   else
    text<<report.oversized<<tr(" de "," of ")<<report.total
        <<tr(" formas exceden el límite."," shapes exceed the limit.");
   if(report.total)
    text<<tr(" Tamaño mayor: "," Largest size: ")<<std::fixed<<std::setprecision(3)<<report.largest<<" mm.";
   if(!report.grouped.empty())
    text<<'\n'<<tr("Al seleccionar, se separarán del grupo solo las formas excedidas. Puedes revertirlo con Deshacer.",
                     "Selecting separates only the oversized shapes from their groups. Undo restores the groups.");
   if(report.oversized>report.selection.size())
    text<<'\n'<<(report.oversized-report.selection.size())
        <<tr(" formas agrupadas están bloqueadas o vinculadas y no se pueden separar.",
             " grouped shapes are locked or linked and cannot be separated.");
   setText(result,text.str());
   visible(result,true);
   if(!report.selection.empty())validated=std::move(scope);
   visible(select,validated.has_value());
  }catch(const std::exception& e){setText(limits,e.what());}
 }

 void addValidation(void* root) {
  auto section=groupBox(window,tr("Validar tamaño de formas","Check shape size"));
  auto layout=boxLayout(true,section);
  limits=wrappedLabel(section,"");
  result=wrappedLabel(section,"");
  addWidget(layout,limits);
  addWidget(layout,result);
  auto buttons=boxLayout(false);
  addWidget(buttons,button(section,tr("Validar selección","Check Selection"),[this]{updateValidation(true);}));
  select=button(section,tr("Seleccionar formas excedidas","Select Oversized Shapes"),[this]{
   qt<void(*)(void*)>(widgets,"?accept@QDialog@@UEAAXXZ")(window);
  });
  addWidget(buttons,select);
  addLayout(layout,buttons);
  addWidget(root,section);
  updateValidation(false);
 }

 void addTestPattern(void* root) {
  auto section=groupBox(window,tr("Prueba de tamaño máximo","Maximum shape size test"));
  auto layout=boxLayout(true,section);
  addWidget(layout,wrappedLabel(section,tr(
   "En un proyecto de prueba, inserta seis bandas de 20 a 45 mm en una capa de Relleno y usa una sola pasada.",
   "In a test project, insert six bands from 20 to 45 mm on a Fill layer and use one pass.")));
  addWidget(layout,wrappedLabel(section,tr(
   "En Marcado rotativo, activa grabar formas completas y usa 50 mm como tamaño máximo durante la prueba.",
   "In Rotary Marking, enable Run Whole Shapes, If Possible and set a 50 mm maximum for the test.")));
  addWidget(layout,button(section,tr("Insertar patrón de prueba","Insert Test Pattern"),[this]{
   qt<void(*)(void*,int)>(widgets,"?done@QDialog@@UEAAXH@Z")(window,insertPatternResult);
  }));
  addWidget(root,section);
 }

 void saveDelay() {
  try {
   const int ms=qt<int(*)(void*)>(widgets,"?value@QSpinBox@@QEBAHXZ")(duration);
   if(rotary_settle_ui::saveDelay(checked(enableDelay),ms)) {
    setText(saveStatus,tr("Espera guardada.","Delay saved."));
    return;
   }
  }catch(const std::exception& e){log(std::string("Could not save the rotary delay: ")+e.what());}
  setText(saveStatus,tr("No se pudo guardar la espera del rotativo.","Could not save the rotary delay."));
 }

 void addDelay(void* root) {
  auto section=groupBox(window,tr("Espera del rotativo","Rotary settle delay"));
  auto layout=boxLayout(true,section);
  addWidget(root,section);
  if(!rotary_settle_ui::observer) {
   addWidget(layout,wrappedLabel(section,tr("La espera no está disponible en esta sesión.",
                                            "The delay is unavailable in this session.")));
   return;
  }

  const NativeString caption(tr("Activar espera después del giro","Enable delay after rotation"));
  enableDelay=qt<void*(*)(void*,const void*,void*)>(widgets,"??0QCheckBox@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(allocate(0x100),&caption,section);
  setChecked(enableDelay,rotary_settle_ui::enabled);
  addWidget(layout,enableDelay);
  addWidget(layout,wrappedLabel(section,tr("Se aplica con la opción de grabar formas completas.",
                                          "Applies with Run Whole Shapes, If Possible.")));

  duration=qt<void*(*)(void*,void*)>(widgets,"??0QSpinBox@@QEAA@PEAVQWidget@@@Z")(allocate(0x100),section);
  qt<void(*)(void*,int,int)>(widgets,"?setRange@QSpinBox@@QEAAXHH@Z")(duration,0,rotary_settle::maxDelayMs);
  qt<void(*)(void*,int)>(widgets,"?setValue@QSpinBox@@QEAAXH@Z")(duration,rotary_settle_ui::delayMs);
  const NativeString units(" ms");
  qt<void(*)(void*,const void*)>(widgets,"?setSuffix@QSpinBox@@QEAAXAEBVQString@@@Z")(duration,&units);
  setEnabled(duration,rotary_settle_ui::enabled);
  auto row=boxLayout(false);
  addWidget(row,label(section,tr("Duración","Duration")));
  addWidget(row,duration);
  saveStatus=wrappedLabel(section,"");
  addWidget(row,saveStatus,1);
  addWidget(row,button(section,tr("Guardar espera","Save Delay"),[this]{saveDelay();}));
  addLayout(layout,row);
  connectCallback(enableDelay,"?toggled@QAbstractButton@@QEAAX_N@Z","?staticMetaObject@QAbstractButton@@2UQMetaObject@@B",widgets,section,[this]{
   setEnabled(duration,checked(enableDelay));
   setText(saveStatus,"");
  });
  connectCallback(duration,"?valueChanged@QSpinBox@@QEAAXH@Z","?staticMetaObject@QSpinBox@@2UQMetaObject@@B",widgets,section,[this]{
   setText(saveStatus,"");
  });
 }

 public:
 explicit Assistant(bool englishUI):english(englishUI){}

 void run() {
  window=qt<void*(*)(void*,void*,int)>(widgets,"??0QDialog@@QEAA@PEAVQWidget@@V?$QFlags@W4WindowType@Qt@@@@@Z")(allocate(0x100),mainWidget,0);
  std::unique_ptr<void,decltype(&deleteQtObject)> close(window,deleteQtObject);
  const NativeString title(tr("Asistente de rotativo","Rotary Assistant"));
  qt<void(*)(void*,const void*)>(widgets,"?setWindowTitle@QWidget@@QEAAXAEBVQString@@@Z")(window,&title);
  auto root=boxLayout(true,window);
  addValidation(root);
  addTestPattern(root);
  addDelay(root);
  addWidget(root,button(window,tr("Cerrar","Close"),[this]{
   qt<void(*)(void*)>(widgets,"?reject@QDialog@@UEAAXXZ")(window);
  }));
  qt<void(*)(void*,int,int)>(widgets,"?resize@QWidget@@QEAAXHH@Z")(window,560,390);
  const int action=qt<int(*)(void*)>(widgets,"?exec@QDialog@@UEAAHXZ")(window);
  close.reset();
  if(action==insertPatternResult) {
   rotary_shape_check::insertTestPattern(rotary_shape_check::activeSelection(english),english);
   return;
  }
  if(action!=1||!validated)return;
  const auto scope=rotary_shape_check::activeSelection(english);
  if(scope.project!=validated->project||scope.first!=validated->first||scope.device!=validated->device||
     scope.settings.axis!=validated->settings.axis||scope.settings.maximum!=validated->settings.maximum||
     scope.selected!=validated->selected)
   throw std::runtime_error(tr("La selección o la configuración del rotativo cambió. Vuelve a validar.",
                               "The selection or rotary settings changed. Run the shape check again."));
  rotary_shape_check::selectShapes(rotary_shape_check::inspectSelection(scope),
                                  tr("Seleccionar formas excedidas","Select Oversized Shapes"));
 }
};

static void open() {
 if(opening||!rotary_settle_ui::supported())return;
 const bool english=rotary_settle_ui::englishUI();
 try{Assistant(english).run();}
 catch(const std::exception& e){
  NativeString message(e.what());
  MessageBoxW(mainHwnd,at<const wchar_t*>(&message,8),english?L"Rotary Assistant":L"Asistente de rotativo",MB_OK|MB_ICONWARNING);
 }
}
} // namespace rotary_assistant_ui
