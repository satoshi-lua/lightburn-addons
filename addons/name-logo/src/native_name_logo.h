#pragma once
#include "name_logo.h"
#include "native_text_state.h"
#include "artwork_state.h"
#include "batch.h"
#include "../../../runtime/bridge/qt_event_observer.h"
#include <memory>
#include <cwctype>
#include <commdlg.h>
#pragma comment(lib,"comdlg32.lib")

// Included after native_swap.h; all Qt allocations use the host runtime.
namespace name_logo_ui {
using name_logo::Matrix;using name_logo::Bounds;using name_logo::Point;
static constexpr const char* supportedHash="1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b";
static bool available(){return std::string_view(profile->sha256)==supportedHash;}
static std::string tr(const char* es,const char* en){return swap_ui::tr(es,en);}
static Matrix local(void* shape){return at<Matrix>(shape,0x88);}
static Matrix full(void* shape){Matrix m;fn<void*(*)(void*,Matrix*)>(0x153200)(shape,&m);return m;}
static Matrix parent(void* shape){auto p=at<void*>(shape,0xb8);return p?full(p):Matrix{1,0,0,1,0,0};}
static void transform(void* shape,const Matrix& m){fn<void(*)(void*,const Matrix*)>(0x609fb0)(shape,&m);}
static Bounds bounds(void* shape){auto b=swap_ui::bounds(shape);Bounds r{b.x,b.y,b.width,b.height};if(!name_logo::valid(r))throw std::runtime_error("The artwork has invalid bounds.");return r;}
struct ShapeDelete{void operator()(void* p)const{deleteShape(p);}};
using Owned=std::unique_ptr<void,ShapeDelete>;
static Owned copy(void* shape){return Owned(reinterpret_cast<void*(*)(void*,void*)>((*reinterpret_cast<void***>(shape))[4])(shape,nullptr));}
static std::string text(void* shape){return utf8(at<String>(shape,0x250));}
static bool toolLayerShape(void* shape) {
 if(!shape||type(shape)==10)return false;
 auto setting=at<void*>(shape,0x18);
 return setting&&fn<bool(*)(void*)>(profile->isToolLayer)(setting);
}
static bool vectorLogo(void* shape,int depth=0) {
 if(depth>30)return false;auto t=type(shape);if(t==3||!supported(shape))return false;
 if(t==10){auto c=at<void*>(shape,0xe8);if(!c)return false;for(;c;c=at<void*>(c,8))if(!vectorLogo(c,depth+1))return false;}return true;
}
using Paths=std::vector<dtw::PreviewPath>;
static Paths paths(void* shape) {
 Session s{};fn<void(*)(void*,List*,float)>(profile->flatten)(shape,&s.paths,.01f);prepareSession(s);
 for(auto& path:s.previewPaths)for(auto& p:path){p.x+=(s.minx+s.maxx)/2;p.y=s.flip?s.maxy-p.y:p.y+s.miny;}return std::move(s.previewPaths);
}
static Paths logoPaths(void* shape) {
 auto clone=copy(shape);auto matrix=full(shape);
 fn<void(*)(void*,const Matrix*)>(0x1974a0)(clone.get(),&matrix);return paths(clone.get());
}
struct Source {
 List roots{};void *project=nullptr,*textShape=nullptr,*logoShape=nullptr,*guide=nullptr;
 Owned model;Paths logoPaths;Bounds logoBox;Matrix world{};
 name_logo::ArtworkState fingerprint;
 ~Source(){releaseList(roots);}
 Source() {
  if(!available())throw std::runtime_error("Name + Logo currently requires the verified LightBurn 2.2.01 build.");
  auto selected=editorSelection();
  if(!selected||selected->size<1||selected->size>3)throw std::runtime_error(tr("Selecciona un texto editable y un logo vectorial, o el grupo que contiene ambos.","Select one editable text and one vector logo, or a group containing both."));
  std::vector<void*> artwork;
  for(int64_t i=0;i<selected->size;++i){
   auto shape=selected->data[i];
   if(toolLayerShape(shape)&&type(shape)!=3&&supported(shape)) {
    if(guide)throw std::runtime_error("Select at most one T1/T2 framing guide.");
    guide=shape;
   }else artwork.push_back(shape);
  }
  std::vector<void*> pair;
  if(artwork.size()==1&&type(artwork[0])==10){for(auto c=at<void*>(artwork[0],0xe8);c;c=at<void*>(c,8)){pair.push_back(c);if(pair.size()>2)break;}}
  else pair=artwork;
  if(pair.size()!=2||pair[0]==pair[1])throw std::runtime_error("Select exactly one text object and one logo (the logo may be grouped).");
  for(auto p:pair){if(type(p)==3){if(textShape)throw std::runtime_error("Select only one editable text object.");textShape=p;}else logoShape=p;}
  if(!textShape||!logoShape||!vectorLogo(logoShape)||toolLayerShape(textShape)||toolLayerShape(logoShape))throw std::runtime_error("Use editable text and a vector-only logo on output layers.");
  if(swap_ui::descendant(logoShape,textShape))throw std::runtime_error("Text and logo must be independent objects.");
  for(auto p:pair)if(!swap_positions::nativeMoveAllowed(type(p),at<byte>(p,0x31)))throw std::runtime_error("Unlock both objects before using Name + Logo.");
  for(auto p:artwork)if(at<byte>(p,0x31)&2)throw std::runtime_error("Unlock the selected group first.");
  auto textSupport=name_logo::native_text::support(textShape);
  if(textSupport==name_logo::native_text::Support::AlongPath)throw std::runtime_error("Text on a path is not supported. Use normal horizontal text.");
  if(textSupport==name_logo::native_text::Support::Variable)throw std::runtime_error("Native Variable Text mode is not supported. Set the text mode to Normal; load the name list in this panel.");
  world=full(textShape);
  if(std::abs(world[1])>1e-5||std::abs(world[2])>1e-5||world[0]<=0||world[3]<=0)throw std::runtime_error("Use upright horizontal text. Rotated or mirrored text is not supported yet.");
  auto height=at<float>(textShape,0x1d0);if(!std::isfinite(height)||height<=0)throw std::runtime_error("Invalid text height.");
  name_logo::validateName(text(textShape));
  project=*reinterpret_cast<void**>(base+profile->projectPointer);if(!project)throw std::runtime_error("The editor is unavailable.");
  model=copy(textShape);transform(model.get(),world);
  logoBox=bounds(logoShape);logoPaths=name_logo_ui::logoPaths(logoShape);bounds(textShape);
  roots=retain(*selected);fingerprint=state();
 }
 name_logo::ArtworkState state()const {
  name_logo::ArtworkState result;
  result.name=text(textShape);
  result.storedFont=utf8(at<String>(textShape,0xe8));
  result.storedStyle=utf8(at<String>(textShape,0x100));
  String family;
  qt<void*(*)(void*,void*)>(L"Qt6Gui.dll","?family@QFont@@QEBA?AVQString@@XZ")(static_cast<byte*>(textShape)+0x118,&family);
  result.fontFamily=utf8(family);stringFree(family);
  // LBFont kind, height, horizontal/vertical spacing, alignments, mode and
  // max width belong to the text object. BuildPath mutates its QFont pixel
  // size, metrics and generated bounds while preparing native output.
  constexpr size_t properties[]={0xe0,0x1d0,0x1d4,0x1d8,0x1dc,0x1e0,0x1e4,0x1f0};
  constexpr size_t options[]={0x1e8,0x1e9,0x1ea,0x1eb,0x1ed,0x1ee,0x1ef,0x1f4,0x1f5};
  for(size_t i=0;i<result.textProperties.size();++i)result.textProperties[i]=at<uint32_t>(textShape,properties[i]);
  for(size_t i=0;i<result.textOptions.size();++i)result.textOptions[i]=at<byte>(textShape,options[i]);
  result.textTransform=full(textShape);
  result.logo={full(logoShape),bounds(logoShape)};
  if(guide)result.guide=name_logo::VectorState{full(guide),bounds(guide)};
  return result;
 }
 void validate()const {
  if(*reinterpret_cast<void**>(base+profile->projectPointer)!=project)throw std::runtime_error("The project changed. Use selected pair again.");
  auto selected=editorSelection();if(!selected||selected->size!=roots.size)throw std::runtime_error("Select the captured pair again, or use Use selected pair.");
  void* onlyArtworkRoot=nullptr;
  int artworkRoots=0;
  for(int64_t i=0;i<roots.size;++i){auto p=roots.data[i];
   if(!fn<bool(*)(void*,void*)>(profile->containsShape)(project,p)||std::find(selected->data,selected->data+selected->size,p)==selected->data+selected->size)throw std::runtime_error("The source objects changed. Use selected pair again.");
   if(p==guide){if(!toolLayerShape(p))throw std::runtime_error("The framing guide must stay on T1 or T2.");continue;}
   onlyArtworkRoot=p;++artworkRoots;
   if(at<byte>(p,0x31)&2)throw std::runtime_error("Unlock the source objects first.");
  }
  if(artworkRoots==1){if(type(onlyArtworkRoot)!=10)throw std::runtime_error("The group contents changed. Use selected pair again.");
   auto c=at<void*>(onlyArtworkRoot,0xe8);if(!c||!at<void*>(c,8)||at<void*>(at<void*>(c,8),8)||
   !((c==textShape&&at<void*>(c,8)==logoShape)||(c==logoShape&&at<void*>(c,8)==textShape)))throw std::runtime_error("The group contents changed. Use selected pair again.");}
  for(auto p:{textShape,logoShape})if(!swap_positions::nativeMoveAllowed(type(p),at<byte>(p,0x31))||toolLayerShape(p))throw std::runtime_error("The name or logo is locked or on a tool layer.");
  using Change=name_logo::ArtworkChange;
  auto change=name_logo::artworkChange(fingerprint,state());
  if(name_logo::native_text::support(textShape)!=name_logo::native_text::Support::Normal)change=Change::Typography;
  if(change==Change::None)return;
  std::string message;
  switch(change){
   case Change::Name:message=tr("Cambió el texto del lienzo.","The text on the canvas changed.");break;
   case Change::Typography:message=tr("Cambió la tipografía o el formato.","The font or text formatting changed.");break;
   case Change::TextPosition:message=tr("Cambió la posición o escala del texto.","The text position or scale changed.");break;
   case Change::Logo:message=tr("Cambió el logo o su posición.","The logo or its position changed.");break;
   case Change::Guide:message=tr("Cambió la guía de encuadre.","The framing guide changed.");break;
   case Change::None:break;
  }
  throw std::runtime_error(message+" "+tr("Usa «Usar pareja seleccionada» para actualizar la referencia.","Use selected pair to refresh the template."));
 }
 Owned prepare(const std::string& name,double height)const {
  name_logo::validateName(name);auto result=copy(model.get());auto p=result.get();
  // Both outlines are deeply cloned by TextShape::operator=. BuildPath prefers
  // the stored backup when 0x220 is set, even after SetString; detach it only
  // from this private clone so the installed font generates the new name.
  deleteShape(name_logo::native_text::detachBackup(p));
  auto backup=at<void*>(p,0x288);at<void*>(p,0x288)=nullptr;deleteShape(backup);
  at<float>(p,0x1d0)=float(height/world[3]);at<float>(p,0x1f0)=0;at<byte>(p,0x1f4)=0;
  NativeString value(name);fn<void(*)(void*,const void*)>(0x6099c0)(p,&value);return result;
 }
 void apply(Owned prepared,const name_logo::Plan& plan) {
  validate();auto m=full(prepared.get());Matrix placement{float(plan.xScale),0,0,1,float(plan.text.x),float(plan.text.y)};
  transform(prepared.get(),name_logo::multiply(name_logo::inverse(parent(textShape)),name_logo::multiply(placement,m)));
  auto delta=name_logo::vector(name_logo::inverse(parent(logoShape)),plan.logo);
  float move[2]{float(delta.x),float(delta.y)};
  void* group=fn<void*(*)(void*)>(profile->makeUndoGroup)(allocate(0x50));
  try {
   NativeString title("Name + Logo");qt<void*(*)(void*,const void*)>(L"Qt6Core.dll","??4QString@@QEAAAEAV0@AEBV0@@Z")(static_cast<byte*>(group)+0x18,&title);
   auto edit=fn<void*(*)(void*,void*,void*)>(0x1c38d0)(allocate(0x568),textShape,prepared.get());prepared.release();
   fn<void(*)(void*,void*,void*)>(profile->addUndoNode)(static_cast<byte*>(group)+0x30,nullptr,edit);
   auto node=fn<void*(*)(void*,void*,const float*)>(profile->makeUndoMoveShape)(allocate(0x40),logoShape,move);
   fn<void(*)(void*,void*,void*)>(profile->addUndoNode)(static_cast<byte*>(group)+0x30,nullptr,node);
   fn<void(*)(void*,void*)>(profile->submitUndo)(reinterpret_cast<void*>(base+profile->undoManager),group);group=nullptr;
  }catch(...){if(group){fn<void(*)(void*)>(profile->rollbackUndo)(group);deleteShape(group);}fn<bool(*)(int)>(profile->sendEvent)(1001);throw;}
  fn<bool(*)(int)>(profile->sendEvent)(1001);fingerprint=state();logoBox=bounds(logoShape);logoPaths=name_logo_ui::logoPaths(logoShape);
  // Keep the initial text template, font and vertical anchor across names.
 }
};

static std::string lineText(void* edit){String s;qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","?text@QLineEdit@@QEBA?AVQString@@XZ")(edit,&s);auto t=utf8(s);stringFree(s);return t;}
static void lineSet(void* edit,const std::string& text){NativeString s(text);qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setText@QLineEdit@@QEAAXAEBVQString@@@Z")(edit,&s);}
#include "native_batch.h"

struct Dialog;
static Dialog* active=nullptr;
struct Dialog {
 static constexpr int logoOffsetStepsPerMm=10;
 NativeSettings settings{std::string{"NameLogo/"}};std::unique_ptr<Source> source;
 void *window=nullptr,*loop=nullptr,*preview=nullptr,*status=nullptr,*applyButton=nullptr,*nameEdit=nullptr,*fileLabel=nullptr,*record=nullptr;
 void *right=nullptr,*gap=nullptr,*height=nullptr,*width=nullptr,*shrink=nullptr,*header=nullptr,*column=nullptr,*compare=nullptr;
 void *previous=nullptr,*next=nullptr,*openBatchButton=nullptr,*simulateButton=nullptr;PresetPicker mode,delimiter;
 void *logoOffsetSlider=nullptr,*logoOffsetLabel=nullptr;
 NativeBatch* nativeBatch=nullptr;
 name_logo::Rows rows;std::vector<std::string> list;size_t index=0;std::string lastKey,file;
 double unitScale=1,anchorY=0,capturedLogoOffsetMm=0;std::string unit="mm";UINT_PTR timer=0;
 bool busy=false,ready=false;int lastMode=-2,capturedLogoOffsetStep=0;
 ~Dialog(){if(timer)KillTimer(nullptr,timer);active=nullptr;if(window)deleteQtObject(window);if(loop)deleteQtObject(loop);}
 void* spin(void* layout,const std::string& caption,double value,double low,double high,bool dimension=true) {
  auto row=boxLayout(false);addWidget(row,label(window,caption),1);auto p=allocate(0x100);
  qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QDoubleSpinBox@@QEAA@PEAVQWidget@@@Z")(p,window);
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setDecimals@QDoubleSpinBox@@QEAAXH@Z")(p,dimension?3:0);
  spinRange(p,low,high);spinSet(p,value);
  if(dimension){NativeString s(" "+unit);qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setSuffix@QDoubleSpinBox@@QEAAXAEBVQString@@@Z")(p,&s);}
  addWidget(row,p);addLayout(layout,row);return p;
 }
 void* check(void* layout,const std::string& text,bool value) {
  NativeString s(text);auto p=allocate(0x100);qt<void*(*)(void*,const void*,void*)>(L"Qt6Widgets.dll","??0QCheckBox@@QEAA@AEBVQString@@PEAVQWidget@@@Z")(p,&s,window);setChecked(p,value);addWidget(layout,p);return p;
 }
 void combo(void* layout,PresetPicker& picker,const std::string& caption,std::initializer_list<std::string> choices,int selected=0) {
  addWidget(layout,label(window,caption));picker.combo=allocate(0x100);qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QComboBox@@QEAA@PEAVQWidget@@@Z")(picker.combo,window);
  int i=0;for(auto& choice:choices)picker.insert(i++,choice);picker.select(selected-1);addWidget(layout,picker.combo);
 }
 bool editorYUp() const {
  auto coord=*reinterpret_cast<byte**>(base+profile->coordinateMode);
  if(!coord)throw std::runtime_error("The editor orientation is unavailable.");
  return !coord[3];
 }
 double logoOffsetMm() const {
  const int step=sliderValue(logoOffsetSlider);
  return step==capturedLogoOffsetStep?capturedLogoOffsetMm:step/double(logoOffsetStepsPerMm);
 }
 void showLogoOffset() {
  const double value=logoOffsetMm()*unitScale;
  std::ostringstream display;display.imbue(std::locale::classic());
  if(value>0)display<<'+';
  display<<std::fixed<<std::setprecision(std::abs(unitScale-1)<.0001?3:4)<<value<<" "<<unit;
  setText(logoOffsetLabel,display.str());
 }
 void captureLogoOffset(double offsetMm) {
  capturedLogoOffsetMm=offsetMm;
  capturedLogoOffsetStep=int(std::lround(offsetMm*logoOffsetStepsPerMm));
  // Keep the imported value at its nearest position and leave the middle step for zero.
  if(capturedLogoOffsetStep==0&&offsetMm!=0)capturedLogoOffsetStep=offsetMm>0?1:-1;
  const int limit=std::max(20*logoOffsetStepsPerMm,std::abs(capturedLogoOffsetStep)+5*logoOffsetStepsPerMm);
  qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?setRange@QAbstractSlider@@QEAAXHH@Z")(logoOffsetSlider,-limit,limit);
  sliderSet(logoOffsetSlider,capturedLogoOffsetStep);showLogoOffset();
 }
 void capture() {
  auto captured=std::make_unique<Source>();auto b=bounds(captured->textShape);
  const bool yUp=editorYUp();
  anchorY=b.y+b.height/2;
  captureLogoOffset(name_logo::logoOffsetFromCanvas(captured->logoBox,anchorY,yUp));
  setEnabled(logoOffsetSlider,true);
  spinSet(right,b.x*unitScale+b.width*unitScale);
  spinSet(height,at<float>(captured->model.get(),0x1d0)*captured->world[3]*unitScale);
  if(!source)spinSet(gap,std::max(0.,b.x-captured->logoBox.x-captured->logoBox.width)*unitScale);
  lineSet(nameEdit,mode.index()==0&&!list.empty()?list[index]:text(captured->textShape));source=std::move(captured);lastKey.clear();update();
 }
 void error(const std::string& e){setText(status,e);setEnabled(applyButton,false);ready=false;}
 void safeCapture(){try{capture();}catch(const std::exception& e){error(e.what());}}
 std::string key()const {
  std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(17)<<lineText(nameEdit)<<';'<<spinValue(right)<<';'<<spinValue(gap)<<';'<<spinValue(height)<<';'<<spinValue(width)<<';'<<checked(shrink)<<';'<<sliderValue(logoOffsetSlider)<<';'<<mode.index()<<';'<<checked(compare);return o.str();
 }
 name_logo::Plan plan(void* p)const {
  return name_logo::plan(bounds(p),source->logoBox,spinValue(right)/unitScale,spinValue(gap)/unitScale,anchorY,
   logoOffsetMm(),editorYUp(),spinValue(width)/unitScale,checked(shrink));
 }
 void render(const Paths& textPaths,const name_logo::Plan& p,void* target=nullptr) {
  const bool yUp=editorYUp();
  struct Sample {Paths text;name_logo::Plan layout;std::string caption;};
  std::vector<Sample> samples{{textPaths,p,tr("Nombre actual","Current name")}};
  if(!target&&checked(compare)&&mode.index()==0&&!list.empty()) {
   auto add=[&](const std::string& name,const std::string& caption){
    if(name==lineText(nameEdit))return;
    auto clone=source->prepare(name,spinValue(height)/unitScale);
    try {auto layout=plan(clone.get());samples.push_back({paths(clone.get()),layout,caption});}
    catch(const std::runtime_error&){/* Comparison does not block a valid current name. */}
   };
   add(list.front(),tr("Primer registro","First record"));
   if(list.back()!=list.front())add(list.back(),tr("Último registro","Last record"));
  }
  double x=p.logoBox.x,edge=p.textBox.x+p.textBox.width,maxHeight=0;
  for(auto& sample:samples){auto& l=sample.layout;x=std::min({x,l.logoBox.x,l.textBox.x});
   for(auto b:{l.logoBox,l.textBox})maxHeight=std::max(maxHeight,2*std::max(std::abs(b.y-anchorY),std::abs(b.y+b.height-anchorY)));
  }
  double w=edge-x,pad=std::max(2.,w*.06),step=maxHeight+pad*3,total=step*samples.size();
  std::ostringstream svg;svg.imbue(std::locale::classic());svg<<std::setprecision(10);
  svg<<"<svg xmlns='http://www.w3.org/2000/svg' width='720' height='360' viewBox='"<<x-pad<<" 0 "<<w+pad*2<<' '<<total+pad<<"'><rect x='"<<x-pad<<"' width='"<<w+pad*2<<"' height='"<<total+pad<<"' fill='white'/>";
  svg<<"<path d='M "<<edge<<" 0 V "<<total<<"' stroke='#d57535' stroke-width='.12' stroke-dasharray='.6 .5'/>";
  for(size_t i=0;i<samples.size();++i){auto& sample=samples[i];auto& l=sample.layout;double rowY=step*i+pad+maxHeight/2;
   auto draw=[&](const Paths& paths,double sx,double dx,double dy){
    svg<<"<path fill='none' stroke='#087dcc' stroke-width='.08' d='";
    for(auto& path:paths)for(auto& point:path){double px=point.x*sx+dx,py=point.y+dy-anchorY;if(yUp)py=-py;py+=rowY;svg<<(point.kind==0?'M':'L')<<px<<' '<<py<<' ';}svg<<"'/>";
   };
   draw(source->logoPaths,1,l.logo.x,l.logo.y);draw(sample.text,l.xScale,l.text.x,l.text.y);
   svg<<"<text x='"<<x<<"' y='"<<step*(i+1)-pad*.5<<"' font-family='sans-serif' font-size='"<<std::max(1.,w/55)<<"' fill='#555'>"<<name_logo::escape(sample.caption)<<"</text>";
  }
  svg<<"</svg>";
  auto data=svg.str();alignas(16)byte pixmap[128]{};qt<void*(*)(void*)>(L"Qt6Gui.dll","??0QPixmap@@QEAA@XZ")(pixmap);
  bool ok=qt<bool(*)(void*,const byte*,unsigned,const char*,int)>(L"Qt6Gui.dll","?loadFromData@QPixmap@@QEAA_NPEBEIPEBDV?$QFlags@W4ImageConversionFlag@Qt@@@@@Z")(pixmap,reinterpret_cast<const byte*>(data.data()),unsigned(data.size()),"SVG",0);
  if(ok)qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setPixmap@QLabel@@QEAAXAEBVQPixmap@@@Z")(target?target:preview,pixmap);
  qt<void(*)(void*)>(L"Qt6Gui.dll","??1QPixmap@@UEAA@XZ")(pixmap);if(!ok)throw std::runtime_error("Qt could not render the preview.");
 }
 void update() {
  if(busy||!source)return;
  int currentMode=mode.index();if(currentMode!=lastMode){lastMode=currentMode;if(currentMode==0&&!list.empty())lineSet(nameEdit,list[index]);}
  auto k=key();if(k==lastKey)return;busy=true;lastKey=k;
  try {
   showLogoOffset();
   source->validate();
   bool csv=mode.index()==0;
   setEnabled(openBatchButton,csv&&!list.empty());
   setEnabled(simulateButton,csv&&!list.empty());
   setEnabled(compare,csv&&list.size()>1);setEnabled(nameEdit,!csv);setEnabled(previous,csv&&!list.empty()&&index>0);setEnabled(next,csv&&!list.empty()&&index+1<list.size());
   if(csv&&list.empty())throw std::runtime_error(tr("Carga una lista de nombres.","Load a name list."));
   auto name=lineText(nameEdit);auto p=source->prepare(name,spinValue(height)/unitScale);auto layout=plan(p.get());render(paths(p.get()),layout);
   setText(status,tr("Vista previa: pulsa Apply para actualizar el diseño.","Preview only — click Apply to update the artwork."));setEnabled(applyButton,true);ready=true;
  }catch(const std::exception& e){error(e.what());}busy=false;
 }
 void apply() {
  try {
   if(!source)return;source->validate();
   lastKey.clear();update();if(!ready||!source)return;
   auto p=source->prepare(lineText(nameEdit),spinValue(height)/unitScale);auto layout=plan(p.get());source->apply(std::move(p),layout);
   settings.set("gap",spinValue(gap)/unitScale);settings.set("height",spinValue(height)/unitScale);settings.set("maxWidth",spinValue(width)/unitScale);
   settings.set("shrink",checked(shrink));settings.sync();
   setText(status,tr("Aplicado. Puedes grabar y después elegir el siguiente nombre.","Applied. You can engrave, then choose the next name."));refreshEditorSelection();
  }catch(const std::exception& e){error(e.what());}
 }
 void preflight() const {
  if(!source||mode.index()!=0||list.empty())
   throw std::runtime_error(tr("Selecciona el texto y el logo, y carga una lista.","Select the name and logo and load a list."));
  source->validate();
  std::optional<Bounds> guide;
  if(source->guide){
   auto matrix=full(source->guide);
   const bool parallel=std::abs(matrix[1])<1e-5&&std::abs(matrix[2])<1e-5;
   const bool perpendicular=std::abs(matrix[0])<1e-5&&std::abs(matrix[3])<1e-5;
   if(type(source->guide)!=2||(!parallel&&!perpendicular))
    throw std::runtime_error(tr("Usa un rectángulo T1/T2 alineado a los ejes.","Use an axis-aligned T1/T2 rectangle."));
   guide=bounds(source->guide);
  }
  for(size_t row=0;row<list.size();++row){
   try {
    auto copy=source->prepare(list[row],spinValue(height)/unitScale);
    auto layout=plan(copy.get());
    if(guide) {
     for(auto box:{layout.textBox,layout.logoBox})if(!name_logo::contains(*guide,box))
      throw std::runtime_error(tr("El nombre y el logo deben caber dentro de la guía T1/T2.","The name and logo must fit inside the T1/T2 guide."));
    }
   }catch(const std::exception& e){
    throw std::runtime_error(tr("Registro ","Record ")+std::to_string(row+1)+" · "+e.what());
   }
  }
 }
 void openBatch() {
  try {
   preflight();
   auto moveTo=[this](size_t row){
    auto prepared=source->prepare(list[row],spinValue(height)/unitScale);
    auto layout=plan(prepared.get());
    source->apply(std::move(prepared),layout);
    index=row;lineSet(nameEdit,list[row]);
    setText(record,std::to_string(index+1)+" / "+std::to_string(list.size()));
   };
   NativeBatch batch(*source,list,index,moveTo);
   nativeBatch=&batch;
   try{
    batch.open();
   }catch(const std::exception& e){
    nativeBatch=nullptr;
    if(batch.sequence.completed()>0&&batch.sequence.state()!=name_logo::BatchSequence::State::Finished) {
     chooseRecord(int(batch.sequence.current())-int(index));
     error(tr("Lote detenido en el registro ","Batch paused at record ")+std::to_string(index+1)+" · "+e.what());
     return;
    }
    throw;
   }
   nativeBatch=nullptr;
   lastKey.clear();update();
   setText(status,batch.sequence.state()==name_logo::BatchSequence::State::Finished?
    tr("Lote terminado.","Batch finished."):
    tr("Lote cerrado. El lienzo conserva el último nombre preparado.","Batch closed. The canvas shows the last prepared name."));
  }catch(const std::exception& e){error(e.what());}
 }
 void simulateBatch() {
  struct DeleteDialog{void operator()(void* p)const{deleteQtObject(p);}};
  using State=name_logo::BatchSequence::State;
  try {
   preflight();
   name_logo::BatchSequence sequence(list.size(),index);
   auto create=qt<void*(*)(void*,void*,int)>(batch_host::widgets,"??0QDialog@@QEAA@PEAVQWidget@@V?$QFlags@W4WindowType@Qt@@@@@Z");
   auto reject=qt<void(*)(void*)>(batch_host::widgets,"?reject@QDialog@@UEAAXXZ");
   std::unique_ptr<void,DeleteDialog> dialog(create(allocate(0x100),window,0));
   auto popup=dialog.get();
   NativeString title(tr("Simular lote","Simulate batch"));
   qt<void(*)(void*,const void*)>(batch_host::widgets,"?setWindowTitle@QWidget@@QEAAXAEBVQString@@@Z")(popup,&title);
   auto layout=boxLayout(true,popup),actions=boxLayout(false);
   auto caption=label(popup,"");batch_host::plain(caption);addWidget(layout,caption);
   auto drawing=label(popup,"");addWidget(layout,drawing);
   void *begin=nullptr,*finish=nullptr,*stop=nullptr,*again=nullptr;
   bool interrupted=false;
   auto refresh=[&]{
    if(sequence.state()==State::Preparing) {
     auto shape=source->prepare(list[sequence.current()],spinValue(height)/unitScale);
     render(paths(shape.get()),plan(shape.get()),drawing);
     sequence.ready();
    }
    auto state=sequence.state();
    setEnabled(begin,state==State::Ready);
    setEnabled(finish,state==State::Running);
    setEnabled(stop,state==State::Running);
    setEnabled(again,sequence.canRepeat());
    if(state==State::Finished){setText(caption,tr("Lote simulado completo","Simulated batch finished")+" · "+std::to_string(list.size()));return;}
    auto prefix=state==State::Running?tr("Grabando (simulación)","Engraving (simulation)"):
     (interrupted?tr("Interrumpido. Reintenta","Interrupted. Retry"):tr("Listo (simulación)","Ready (simulation)"));
    setText(caption,prefix+" · "+batch_host::position(sequence,list));
   };
   begin=button(popup,tr("Simular Start","Simulate Start"),[&]{interrupted=false;sequence.started();refresh();});
   finish=button(popup,tr("Simular fin","Simulate finish"),[&]{sequence.finished();refresh();});
   stop=button(popup,tr("Simular Stop","Simulate Stop"),[&]{interrupted=sequence.stopped();refresh();});
   again=button(popup,tr("Repetir último","Repeat last"),[&]{interrupted=false;sequence.repeatLast();refresh();});
   for(auto control:{begin,finish,stop,again})addWidget(actions,control);
   addWidget(actions,button(popup,tr("Cerrar","Close"),[&]{reject(popup);}));
   addLayout(layout,actions);
   refresh();
   qt<int(*)(void*)>(batch_host::widgets,"?exec@QDialog@@UEAAHXZ")(popup);
  }catch(const std::exception& e){error(e.what());}
 }
 void chooseRecord(int delta) {
  if(list.empty())return;index=size_t(std::clamp<int64_t>(int64_t(index)+delta,0,int64_t(list.size())-1));
  lineSet(nameEdit,list[index]);setText(record,std::to_string(index+1)+" / "+std::to_string(list.size()));lastKey.clear();update();
 }
 void rebuildList(){try{list=name_logo::names(rows,size_t(spinValue(column))-1,checked(header));index=0;chooseRecord(0);}catch(const std::exception& e){list.clear();setEnabled(openBatchButton,false);setEnabled(simulateButton,false);error(e.what());}}
 void browse() {
  wchar_t path[32768]{};OPENFILENAMEW request{};request.lStructSize=sizeof(request);request.hwndOwner=mainHwnd;
  request.lpstrFilter=L"UTF-8 names (*.csv;*.txt)\0*.csv;*.txt\0All files\0*.*\0";request.lpstrFile=path;request.nMaxFile=32768;request.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
  if(!GetOpenFileNameW(&request))return;
  try {
   fs::path selected(path);if(fs::file_size(selected)>4*1024*1024)throw std::runtime_error("Use a file smaller than 4 MB.");
   std::ifstream input(selected,std::ios::binary);if(!input)throw std::runtime_error("Could not read the selected file.");
   std::string data((std::istreambuf_iterator<char>(input)),{});
   char sep=delimiter.index()==0?';':',';auto extension=selected.extension().wstring();std::transform(extension.begin(),extension.end(),extension.begin(),[](wchar_t c){return wchar_t(towlower(c));});if(extension==L".txt")sep=0;
   auto parsed=name_logo::parse(std::move(data),sep);rows=std::move(parsed);file=selected.filename().u8string();setText(fileLabel,file);mode.select(0);rebuildList();
  }catch(const std::exception& e){error(e.what());}
 }
 void build() {
  unitScale=*reinterpret_cast<float*>(base+profile->unitScale);
  if(!std::isfinite(unitScale)||unitScale<=0||unitScale>1000)throw std::runtime_error("Invalid editor units.");unit=utf8(*reinterpret_cast<String*>(base+profile->unitSuffix));
  window=allocate(0x100);qt<void*(*)(void*,void*,int)>(L"Qt6Widgets.dll","??0QDialog@@QEAA@PEAVQWidget@@V?$QFlags@W4WindowType@Qt@@@@@Z")(window,mainWidget,0x0b);
  NativeString title("Name + Logo");qt<void(*)(void*,const void*)>(L"Qt6Widgets.dll","?setWindowTitle@QWidget@@QEAAXAEBVQString@@@Z")(window,&title);
  auto root=boxLayout(true,window),body=boxLayout(false),left=boxLayout(true),rightSide=boxLayout(true);
  addWidget(left,button(window,tr("Usar pareja seleccionada","Use selected pair"),[this]{safeCapture();}));
  addWidget(left,label(window,tr("Texto editable + logo vectorial","Editable text + vector logo")));
  auto geometry=groupBox(window,tr("Distribución","Layout"));auto g=boxLayout(true,geometry);
  right=spin(g,tr("Extremo derecho X","Right edge X"),0,-1e6*unitScale,1e6*unitScale);
  gap=spin(g,tr("Separación del logo","Logo gap"),settings.get("gap",2)*unitScale,0,1000*unitScale);
  height=spin(g,tr("Altura del texto","Text height"),settings.get("height",8.55)*unitScale,.01*unitScale,1000*unitScale);
  width=spin(g,tr("Ancho máximo del nombre","Maximum name width"),settings.get("maxWidth",55)*unitScale,.1*unitScale,10000*unitScale);
  auto logoOffsetRow=boxLayout(false);
  addWidget(logoOffsetRow,label(window,tr("Desplazamiento vertical del logo","Logo vertical offset")),1);
  logoOffsetLabel=label(window,"");addWidget(logoOffsetRow,logoOffsetLabel);addLayout(g,logoOffsetRow);
  logoOffsetSlider=allocate(0x100);
  qt<void*(*)(void*,int,void*)>(L"Qt6Widgets.dll","??0QSlider@@QEAA@W4Orientation@Qt@@PEAVQWidget@@@Z")(logoOffsetSlider,1,window);
  addWidget(g,logoOffsetSlider);setEnabled(logoOffsetSlider,false);
  captureLogoOffset(0);
  shrink=check(g,tr("Comprimir nombres largos solo en X","Compress long names in X only"),settings.get("shrink",1)!=0);addWidget(left,geometry);
  auto data=groupBox(window,tr("Nombre / lista","Name / list")),d=boxLayout(true,data);
  combo(d,mode,tr("Origen","Source"),{tr("Manual","Manual"),tr("CSV / lista","CSV / list")});
  combo(d,delimiter,tr("Separador CSV (antes de cargar)","CSV delimiter (before loading)"),{tr("Coma","Comma"),tr("Punto y coma","Semicolon")});
  addWidget(d,button(window,tr("Cargar CSV / TXT…","Load CSV / TXT…"),[this]{browse();}));fileLabel=label(window,tr("Ningún archivo","No file loaded"));addWidget(d,fileLabel);
  header=check(d,tr("Primera fila contiene encabezados","First row contains headers"),true);
  column=spin(d,tr("Columna del nombre","Name column"),1,1,256,false);
  addWidget(d,button(window,tr("Actualizar lista","Refresh list"),[this]{rebuildList();}));
  auto nav=boxLayout(false);previous=button(window,tr("Anterior","Previous"),[this]{chooseRecord(-1);});next=button(window,tr("Siguiente","Next"),[this]{chooseRecord(1);});record=label(window,"0 / 0");addWidget(nav,previous);addWidget(nav,record);addWidget(nav,next);addLayout(d,nav);
  nameEdit=allocate(0x100);qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QLineEdit@@QEAA@PEAVQWidget@@@Z")(nameEdit,window);addWidget(d,nameEdit);addWidget(left,data);
  addWidget(rightSide,label(window,tr("Vista previa del nombre actual","Current name preview")));
  compare=check(rightSide,tr("Comparar con primer y último registro","Compare with first and last records"),false);
  preview=label(window,"");qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?setMinimumSize@QWidget@@QEAAXHH@Z")(preview,720,360);addWidget(rightSide,preview,1);
  auto batchActions=boxLayout(false);
  openBatchButton=button(window,tr("Preparar lote y encuadrar…","Prepare batch and frame…"),[this]{openBatch();});
  simulateButton=button(window,tr("Simular lote…","Simulate batch…"),[this]{simulateBatch();});
  addWidget(batchActions,openBatchButton);addWidget(batchActions,simulateButton);addLayout(rightSide,batchActions);
  setEnabled(openBatchButton,false);setEnabled(simulateButton,false);
  addLayout(body,left);addLayout(body,rightSide,1);addLayout(root,body);status=label(window,"");addWidget(root,status);
  qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setWordWrap@QLabel@@QEAAX_N@Z")(status,true);
  auto buttons=boxLayout(false);applyButton=button(window,tr("Aplicar","Apply"),[this]{apply();});addWidget(buttons,applyButton);addWidget(buttons,button(window,tr("Cerrar","Close"),[this]{qt<void(*)(void*)>(L"Qt6Widgets.dll","?reject@QDialog@@UEAAXXZ")(window);}));addLayout(root,buttons);
  setEnabled(applyButton,false);
  safeCapture();
 }
 static void CALLBACK tick(HWND,UINT,UINT_PTR,DWORD){
  if(active&&!active->nativeBatch)try{active->update();}catch(const std::exception& e){active->error(e.what());}
 }
 void run() {
  loop=allocate(0x100);qt<void*(*)(void*,void*)>(L"Qt6Core.dll","??0QEventLoop@@QEAA@PEAVQObject@@@Z")(loop,nullptr);
  connectCallback(window,"?finished@QDialog@@QEAAXH@Z","?staticMetaObject@QDialog@@2UQMetaObject@@B",L"Qt6Widgets.dll",window,[this]{qt<void(*)(void*)>(L"Qt6Core.dll","?quit@QEventLoop@@QEAAXXZ")(loop);});
  connectCallback(window,"?destroyed@QObject@@QEAAXPEAV1@@Z","?staticMetaObject@QObject@@2UQMetaObject@@B",L"Qt6Core.dll",loop,[this]{window=nullptr;active=nullptr;if(timer){KillTimer(nullptr,timer);timer=0;}qt<void(*)(void*)>(L"Qt6Core.dll","?quit@QEventLoop@@QEAAXXZ")(loop);});
  active=this;timer=SetTimer(nullptr,0,180,tick);if(!timer)throw std::runtime_error("Could not start the preview timer.");
  qt<void(*)(void*)>(L"Qt6Widgets.dll","?show@QWidget@@QEAAXXZ")(window);
  qt<int(*)(void*,int)>(L"Qt6Core.dll","?exec@QEventLoop@@QEAAHV?$QFlags@W4ProcessEventsFlag@QEventLoop@@@@@Z")(loop,0);
 }
};
static void open() {
 if(active||opening)return;
 try{if(!available())throw std::runtime_error("Name + Logo currently requires the verified LightBurn 2.2.01 build.");Dialog dialog;dialog.build();dialog.run();}
 catch(const std::exception& e){NativeString message(e.what());MessageBoxW(mainHwnd,at<const wchar_t*>(&message,8),L"Name + Logo",MB_OK|MB_ICONINFORMATION);}
}
}
