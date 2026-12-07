#pragma once

// Inside name_logo_ui. All native interfaces below are for the exact 2.2.01
// hash. The batch uses the existing modal Galvo Frame. It never calls Start.
namespace batch_host {
constexpr uintptr_t frameVtable=0x139eac8, jczVtable=0x13481f8;
constexpr uintptr_t protocolGlobal=0x1f74490, frameCount=0x1f77f38;
constexpr uintptr_t openFrame=0xa3fcf0, setCounter=0xaec190;
constexpr uintptr_t clearJob=0xad1360, rebuild=0xae52c0, updatePoints=0xaf9a50;
constexpr size_t pendingPoints=0xa8, submittedPoints=0xb0;
constexpr const wchar_t* core=L"Qt6Core.dll";
constexpr const wchar_t* widgets=L"Qt6Widgets.dll";

static bool inherits(void* object,const char* klass) {
 return object&&qt<bool(*)(void*,const char*)>(core,"?inherits@QObject@@QEBA_NPEBD@Z")(object,klass);
}
static void* object(void* parent,const wchar_t* name,int depth=0) {
 if(depth>10)return nullptr;
 auto children=qt<const List*(*)(void*)>(core,"?children@QObject@@QEBAAEBV?$QList@PEAVQObject@@@@XZ")(parent);
 for(int64_t i=0;i<children->size;++i) {
  auto child=children->data[i];
  if(objectName(child)==name)return child;
  if(auto found=object(child,name,depth+1))return found;
 }
 return nullptr;
}
static bool cutSelected() {
 // DoAdvancedFrame_Options and ChangeCutSelectedTo use this same checkbox.
 void* ui=at<void*>(mainWidget,0x168);
 auto toggle=ui?at<void*>(ui,0xe88):nullptr;
 return inherits(toggle,"QAbstractButton")&&checked(toggle);
}
static void* protocol() {return *reinterpret_cast<void**>(base+protocolGlobal);}
static bool connected(void* device) {
 return fn<bool(*)(void*)>(0x632d30)(device);
}
static void* requireDevice() {
 auto device=protocol();
 if(!device||at<uintptr_t>(device,0)!=base+jczVtable)
  throw std::runtime_error(tr("El lote requiere un dispositivo JCZ Galvo.","Batch mode requires a JCZ Galvo device."));
 bool rotary=false,split=false;
 if(!fn<bool(*)(void*,bool*)>(0x54d9b0)(device,&rotary)||!fn<bool(*)(void*,bool*)>(0x8eefb0)(device,&split)||rotary||split)
  throw std::runtime_error(tr("Desactiva Rotary Mode y Split Marking para usar el lote.","Turn off Rotary Mode and Split Marking to use Batch mode."));
 if(!connected(device))throw std::runtime_error(tr("Conecta el dispositivo JCZ.","Connect the JCZ device."));
 if(fn<bool(*)(void*)>(0x8f6170)(device))throw std::runtime_error(tr("Espera a que termine el trabajo actual.","Wait for the current job to finish."));
 if(!cutSelected())throw std::runtime_error(tr("Activa Cut Selected Graphics en LightBurn y conserva seleccionados el texto y el logo.","Enable Cut Selected Graphics in LightBurn and keep the name and logo selected."));
 return device;
}
static int count(){return *reinterpret_cast<const int*>(base+frameCount);}
static int value(void* spin){return qt<int(*)(void*)>(widgets,"?value@QSpinBox@@QEBAHXZ")(spin);}
static void spin(void* spin,const char* method,int value){qt<void(*)(void*,int)>(widgets,method)(spin,value);}
static void setValue(void* spin,int val){batch_host::spin(spin,"?setValue@QSpinBox@@QEAAXH@Z",val);}
static bool visible(void* widget){return qt<bool(*)(void*)>(widgets,"?isVisible@QWidget@@QEBA_NXZ")(widget);}
struct BlockSignals {
 using Function=bool(*)(void*,bool);
 Function block;void* object;bool previous;
 explicit BlockSignals(void* widget):block(qt<Function>(core,"?blockSignals@QObject@@QEAA_N_N@Z")),object(widget),previous(block(object,true)){}
 ~BlockSignals(){block(object,previous);}
};
static void plain(void* widget) {
 qt<void(*)(void*,int)>(widgets,"?setTextFormat@QLabel@@QEAAXW4TextFormat@Qt@@@Z")(widget,0);
}
static std::string position(const name_logo::BatchSequence& sequence,const std::vector<std::string>& names) {
 return std::to_string(sequence.current()+1)+" / "+std::to_string(sequence.total())+" · "+names.at(sequence.current());
}
}

struct NativeBatch {
 using State=name_logo::BatchSequence::State;
 Source& source;
 const std::vector<std::string>& names;
 std::function<void(std::size_t)> place;
 name_logo::BatchSequence sequence;
 void* device=nullptr;
 void *frame=nullptr,*limit=nullptr,*stopAt=nullptr,*start=nullptr,*repeat=nullptr,*continuous=nullptr,*reset=nullptr,*toolOnly=nullptr;
 void *status=nullptr,*repeatLast=nullptr,*closeButton=nullptr;
 int baseline=0,expectedGate=0,previousLimit=0,previousMinimum=0,previousMaximum=0;
 bool previousStopAt=false,previousRepeat=false,previousContinuous=false,previousToolOnly=false;
 bool captured=false,attached=false,refreshing=false,fault=false,inTick=false,interrupted=false,rejectFrame=false;
 ULONGLONG refreshSince=0,lastPoll=0;
 std::string issue;
 std::string displayedStatus;

 NativeBatch(Source& selected,const std::vector<std::string>& list,size_t first,std::function<void(std::size_t)> apply):
  source(selected),names(list),place(std::move(apply)),sequence(list.size(),first) {}
 bool running()const {return frame&&at<byte>(frame,0x68);}
 void showStatus(const std::string& msg) {
  if(status&&msg!=displayedStatus){setText(status,msg);displayedStatus=msg;}
 }
 void paint() {
  if(!frame||!status)return;
  setEnabled(repeatLast,!fault&&!running()&&!sequence.repeating()&&sequence.canRepeat()&&canArm());
  setEnabled(closeButton,!running());
  if(fault){showStatus(issue);return;}
  if(sequence.state()==State::Finished){showStatus(tr("Lote terminado","Batch finished")+" · "+std::to_string(sequence.total())+" / "+std::to_string(sequence.total()));return;}
  auto prefix=tr("Preparando","Preparing");
  if(sequence.state()==State::Ready)prefix=interrupted?tr("Interrumpido. Reintenta","Interrupted. Retry"):tr("Lista para grabar","Ready to engrave");
  if(sequence.state()==State::Running)prefix=at<byte>(frame,0x69)?tr("En pausa","Paused"):tr("Grabando","Engraving");
  showStatus(prefix+" · "+batch_host::position(sequence,names));
 }
 void setGate(int allowedCount) {
  if(!captured||allowedCount<0)throw std::runtime_error("The native job counter is unavailable.");
  batch_host::BlockSignals spinBlock(limit),checkBlock(stopAt);
  batch_host::setValue(limit,allowedCount);
  setChecked(stopAt,true);
  expectedGate=allowedCount;
  if(batch_host::value(limit)!=allowedCount||!checked(stopAt))throw std::runtime_error("The native one-job limit could not be set.");
  fn<void(*)(void*)>(batch_host::setCounter)(frame);
  if(running())setEnabled(start,false);
 }
 bool canArm() const {
  return baseline<std::numeric_limits<int>::max()-1&&(!previousStopAt||baseline<previousLimit);
 }
 void stopWith(const std::string& message) {
  fault=true;issue=message;
  if(frame&&captured) {
   // Closing the gate is allowed while marking. It does not stop that job.
   try{setGate(batch_host::count());}catch(...){setEnabled(start,false);rejectFrame=true;}
  }else if(frame)rejectFrame=true;
  paint();
 }
 void restore() {
  if(!captured)return;
  // The native dialog is already hiding. Restore any pre-existing stricter
  // Stop At setting and the normal framing controls before it is destroyed.
  batch_host::BlockSignals limitBlock(limit),stopBlock(stopAt),repeatBlock(repeat),continuousBlock(continuous);
  batch_host::spin(limit,"?setMaximum@QSpinBox@@QEAAXH@Z",previousMaximum);
  batch_host::spin(limit,"?setMinimum@QSpinBox@@QEAAXH@Z",previousMinimum);
  batch_host::setValue(limit,previousLimit);
  setChecked(stopAt,previousStopAt);
  setChecked(repeat,previousRepeat);
  setChecked(continuous,previousContinuous);
  if(toolOnly){batch_host::BlockSignals toolBlock(toolOnly);setChecked(toolOnly,previousToolOnly);}
  captured=false;
 }
 bool framedShape(void* shape)const {
  for(int64_t i=0;i<source.roots.size;++i){
   auto root=source.roots.data[i];
   if(root==shape||swap_ui::descendant(root,shape))return true;
  }
  return false;
 }
 void checkFrameArtwork() const {
  const auto& shapes=at<List>(frame,0x168);
  if(shapes.size<=0||shapes.size>10000||!shapes.data)throw std::runtime_error("Live Framing has no artwork for this batch.");
  bool hasText=false,hasLogo=false,hasGuide=false;
  for(int64_t i=0;i<shapes.size;++i) {
   auto shape=shapes.data[i];
   if(!shape||!framedShape(shape))throw std::runtime_error("Live Framing contains artwork outside the selected pair.");
   hasText|=shape==source.textShape||swap_ui::descendant(shape,source.textShape);
   hasLogo|=shape==source.logoShape||swap_ui::descendant(shape,source.logoShape)||swap_ui::descendant(source.logoShape,shape);
   hasGuide|=shape==source.guide;
  }
  if(!hasText||!hasLogo)throw std::runtime_error("Both the name and logo must be enabled for output.");
  if(source.guide&&!hasGuide)throw std::runtime_error("Enable framing on the selected T1/T2 guide.");
 }
 void waitForFrame() {
  // The existing native timer submits new points on pointer inequality. Its
  // last-submitted pointer is a cache key, not an owned object.
  at<void*>(frame,batch_host::submittedPoints)=nullptr;
  refreshing=true;
  refreshSince=GetTickCount64();
 }
 void prepare(bool changeArtwork) {
  setGate(baseline);
  source.validate();
  if(changeArtwork)place(sequence.current());
  checkFrameArtwork();
  // On the next native Start, generate cuts from the freshly placed artwork.
  fn<void(*)(void*)>(batch_host::clearJob)(frame);
  fn<void(*)(void*)>(batch_host::rebuild)(frame);
  fn<void(*)(void*)>(batch_host::updatePoints)(frame);
  waitForFrame();
  paint();
 }
 void addStatus() {
  auto layout=qt<void*(*)(void*)>(batch_host::widgets,"?layout@QWidget@@QEBAPEAVQLayout@@XZ")(frame);
  if(!batch_host::inherits(layout,"QGridLayout"))throw std::runtime_error("The Live Framing layout could not be verified.");
  auto panel=allocate(0x100);
  qt<void*(*)(void*,void*,int)>(batch_host::widgets,"??0QWidget@@QEAA@PEAV0@V?$QFlags@W4WindowType@Qt@@@@@Z")(panel,frame,0);
  auto stack=boxLayout(true,panel),actions=boxLayout(false);
  status=label(panel,"");batch_host::plain(status);
  qt<void(*)(void*,bool)>(batch_host::widgets,"?setWordWrap@QLabel@@QEAAX_N@Z")(status,true);
  addWidget(stack,status);
  repeatLast=button(panel,tr("Repetir último","Repeat last"),[this]{
   if(!frame||fault||running()||refreshing||!canArm()||batch_host::count()!=baseline)return;
   if(sequence.repeatLast())try{interrupted=false;prepare(true);}catch(const std::exception& e){stopWith(e.what());}
  });
  closeButton=button(panel,tr("Cerrar lote","Close batch"),[this]{
   if(frame&&!running())qt<void(*)(void*)>(batch_host::widgets,"?reject@QDialog@@UEAAXXZ")(frame);
  });
  addWidget(actions,repeatLast);addWidget(actions,closeButton);addLayout(stack,actions);
  auto row=qt<int(*)(void*)>(batch_host::widgets,"?rowCount@QGridLayout@@QEBAHXZ")(layout);
  auto columns=qt<int(*)(void*)>(batch_host::widgets,"?columnCount@QGridLayout@@QEBAHXZ")(layout);
  qt<void(*)(void*,void*,int,int,int,int,int)>(batch_host::widgets,"?addWidget@QGridLayout@@QEAAXPEAVQWidget@@HHHHV?$QFlags@W4AlignmentFlag@Qt@@@@@Z")(layout,panel,row,0,1,columns,0);
 }
 void attach(void* dialog) {
  using namespace batch_host;
  frame=dialog;
  auto ui=at<void*>(frame,0x58);
  if(!ui)throw std::runtime_error("Live Framing controls are unavailable.");
  const auto control=[&](size_t offset,const wchar_t* name,const char* klass) {
   auto ptr=at<void*>(ui,offset);
   if(!inherits(ptr,klass)||objectName(ptr)!=name)throw std::runtime_error("Live Framing controls do not match this adapter.");
   return ptr;
  };
  stopAt=control(0xa8,L"cbStopAt","QAbstractButton");
  limit=control(0xb0,L"sbStopAt","QSpinBox");
  start=control(0x98,L"pbStart","QAbstractButton");
  repeat=control(0x48,L"cbRepeat","QAbstractButton");
  continuous=control(0x50,L"cbContinuous","QAbstractButton");
  reset=object(frame,L"pbResetCounter");
  if(!inherits(reset,"QAbstractButton"))throw std::runtime_error("The Live Framing count reset is unavailable.");
  previousLimit=value(limit);previousStopAt=checked(stopAt);
  previousMinimum=qt<int(*)(void*)>(widgets,"?minimum@QSpinBox@@QEBAHXZ")(limit);
  previousMaximum=qt<int(*)(void*)>(widgets,"?maximum@QSpinBox@@QEBAHXZ")(limit);
  previousRepeat=checked(repeat);previousContinuous=checked(continuous);
  baseline=count();
  if(baseline<0||baseline>=std::numeric_limits<int>::max()-1)throw std::runtime_error("Reset the Live Framing count before opening the batch.");
  captured=true;
  {
   BlockSignals spinBlock(limit),repeatBlock(repeat),continuousBlock(continuous);
   spin(limit,"?setMinimum@QSpinBox@@QEAAXH@Z",0);
   spin(limit,"?setMaximum@QSpinBox@@QEAAXH@Z",std::numeric_limits<int>::max()-1);
   setChecked(repeat,false);setChecked(continuous,false);
  }
  setGate(baseline);
  for(auto widget:{stopAt,limit,repeat,continuous,reset})setEnabled(widget,false);
  if(source.guide){
   toolOnly=control(0x68,L"cbToolLayersOnly","QAbstractButton");
   previousToolOnly=checked(toolOnly);
   {BlockSignals blocker(toolOnly);setChecked(toolOnly,true);}
   setEnabled(toolOnly,false);
  }
  addStatus();
  if(!canArm())throw std::runtime_error("The existing Stop At limit has already been reached.");
  if(at<void*>(frame,0x28)!=device||running())throw std::runtime_error("The Live Framing device or state changed.");
  attached=true;
  prepare(false);
 }
 bool event(void* watched,unsigned type,void* event) {
  if(!watched)return false;
  if(type==17&&!frame&&!attached&&at<uintptr_t>(watched,0)==base+batch_host::frameVtable) {
   try{attach(watched);}catch(const std::exception& e){stopWith(e.what());}
  }else if(watched!=frame)return false;
  else if(type==18) {
   restore();
   frame=nullptr;status=nullptr;repeatLast=nullptr;closeButton=nullptr;
  }else if(type==1){
   if(rejectFrame){
    // The native stop limit could not be set. Close and consume this
    // specific Frame timer event before its pedal polling runs.
    qt<void(*)(void*)>(batch_host::widgets,"?reject@QDialog@@UEAAXXZ")(frame);
    return true;
   }
   // Poll on native Frame timer events. Qt's zero-interval Frame timer
   // may keep a lower-priority Windows WM_TIMER from running promptly.
   tick();
  }else if(type==6&&captured&&!running()&&!fault){
   int key=qt<int(*)(void*)>(L"Qt6Gui.dll","?key@QKeyEvent@@QEBAHXZ")(event);
   if((key>=0x01000012&&key<=0x01000017)||key==','||key=='.'||key=='<'||key=='>')
    stopWith(tr("El encuadre se movió. Cierra y vuelve a capturar la selección.","Framing alignment changed. Close the batch and recapture the selection."));
  }
  return false;
 }
 void tick() {
  using namespace batch_host;
  if(!frame||!attached||fault||inTick)return;
  auto time=GetTickCount64();
  if(time-lastPoll<40&&count()==baseline)return;
  if(!visible(frame))return;
  lastPoll=time;
  inTick=true;
  try {
   if(device!=protocol()||!connected(device)||!cutSelected())throw std::runtime_error("The device or selected-output setting changed. Reopen the batch.");
   if(!checked(stopAt)||value(limit)!=expectedGate||checked(repeat)||checked(continuous))
    throw std::runtime_error("Live Framing limits changed. Reopen the batch.");
   int now=count();
   if(now<baseline||now>baseline+1)throw std::runtime_error("Unexpected change in the native job count. Check the current piece.");
   if(now==baseline+1) {
    if(expectedGate!=now||!sequence.finished())throw std::runtime_error("LightBurn completed an unexpected job. Check the current piece.");
    baseline=now;
    interrupted=false;
    if(sequence.state()==State::Finished)setGate(baseline);
    else {
     if(!canArm())throw std::runtime_error("The original Stop At limit was reached. The next record has not been armed.");
     prepare(true);
    }
   }else if(running()){
    if(sequence.state()==State::Preparing||sequence.state()==State::Finished)
     throw std::runtime_error("LightBurn started before the batch was ready. Check the current piece.");
    sequence.started();
   }else if(sequence.stopped()) {
    interrupted=true;
    setGate(baseline);
    waitForFrame();
   }
   if(refreshing&&!running()){
    auto points=at<List*>(frame,pendingPoints);
    if(source.guide&&points!=&at<List>(frame,0x150))throw std::runtime_error("The fixed T1/T2 frame is not available.");
    if(points&&points->size>0&&points==at<List*>(frame,submittedPoints)){
     source.validate();
     if(count()!=baseline||!canArm())throw std::runtime_error("The next record could not be armed.");
     setGate(baseline+1);sequence.ready();refreshing=false;
    }else if(GetTickCount64()-refreshSince>4000)throw std::runtime_error("LightBurn did not refresh the framing geometry. Batch paused.");
   }
   paint();
  }catch(const std::exception& e){stopWith(e.what());}
  inTick=false;
 }
 void open() {
  device=batch_host::requireDevice();
  if(fn<bool(*)(void*)>(0x53e4c0)(source.project))
   throw std::runtime_error("Turn off output for existing native Variable Text layers before starting a batch.");
  auto application=qt<void*(*)()>(batch_host::core,"?instance@QCoreApplication@@SAPEAV1@XZ")();
  telegram::QtEventObserverFor<struct NameLogoFrameTag> observer(GetModuleHandleW(batch_host::core),application,
   [this](void* watched,unsigned type,void* event){return this->event(watched,type,event);},true);
  place(sequence.current());
  fn<void(*)(void*)>(batch_host::openFrame)(mainWidget);
  if(!attached&&!fault)throw std::runtime_error("Live Framing was not opened for this batch.");
  if(fault)throw std::runtime_error(issue);
 }
};
