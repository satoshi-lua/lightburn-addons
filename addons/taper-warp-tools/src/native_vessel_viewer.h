#pragma once
#include "vessel_viewer.h"
#include "native_vessel_export.h"
#include <objbase.h>
#include <chrono>
#include <iterator>
#include <memory>
#include <unordered_map>

#pragma comment(lib, "ole32.lib")

static std::string readViewerAsset(const fs::path& path) {
 std::ifstream asset(path, std::ios::binary);
 if (!asset) throw std::runtime_error("Could not open " + path.filename().u8string());
 std::string contents{std::istreambuf_iterator<char>(asset), std::istreambuf_iterator<char>()};
 if (asset.bad() || contents.empty()) throw std::runtime_error("Could not read " + path.filename().u8string());
 return contents;
}

static fs::path newVesselPreviewPath() {
 const auto folder = fs::temp_directory_path() / L"LightBurn Addons Preview";
 fs::create_directories(folder);
 std::error_code error;
 const auto cutoff = fs::file_time_type::clock::now() - std::chrono::hours(24);
 for (fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
  const auto name = it->path().filename().native();
  if (name.compare(0, 9, L"preview-{") || it->path().extension() != L".html") continue;
  std::error_code entryError;
  if (it->symlink_status(entryError).type() != fs::file_type::regular || entryError) continue;
  const auto modified = it->last_write_time(entryError);
  if (!entryError && modified < cutoff) fs::remove(it->path(), entryError);
 }
 GUID id{};
 wchar_t name[40]{};
 if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, name, 40))
  throw std::runtime_error("Could not create a preview file name.");
 return folder / (std::wstring(L"preview-") + name + L".html");
}

struct VesselPreviewFile {
 fs::path path = newVesselPreviewPath();
 ~VesselPreviewFile() {
  std::error_code error;
  fs::remove(path, error);
 }
};

static void ensureWebEngine() {
 if (GetModuleHandleW(L"Qt6WebEngineWidgets.dll")) return;
 const auto widgets = GetModuleHandleW(L"Qt6Widgets.dll");
 wchar_t filename[32768]{};
 const auto length = widgets ? GetModuleFileNameW(widgets, filename, 32768) : 0;
 if (!length || length >= 32768) throw std::runtime_error("Could not locate the host Qt installation.");
 const auto engine = fs::path(filename).parent_path() / L"Qt6WebEngineWidgets.dll";
 // Keep the host's WebEngine module mapped for the lifetime of its Qt application.
 if (!LoadLibraryExW(engine.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS))
  throw std::runtime_error("Qt WebEngine is unavailable in this LightBurn installation.");
}

static std::vector<dtw::VesselPathStyle> vesselPathStyles(const Session& source) {
 std::vector<dtw::VesselPathStyle> styles;
 styles.reserve(static_cast<size_t>(source.paths.size));
 std::unordered_map<const void*,int> layerIds;
 std::unordered_map<const void*,dtw::VesselPathStyle> bySettings;
 const auto isFilled = fn<bool(*)(const void*)>(profile->cutSettingIsFilled);
 const auto isCut = fn<bool(*)(const void*)>(profile->cutSettingIsCut);
 for (int64_t i = 0; i < source.paths.size; ++i) {
  // Native Flatten preserves Shape's CutSetting pointer, including compound paths.
  const auto settings = at<const void*>(source.paths.data[i],0x18);
  if (!settings) {
   styles.push_back({});
   continue;
  }
  auto [entry, inserted] = bySettings.try_emplace(settings);
  if (inserted) {
   // Shape::GetLayer follows this same link on both verified builds.
   const auto owner = at<const void*>(const_cast<void*>(settings),0x58);
   const auto layer = layerIds.try_emplace(owner ? owner : settings,static_cast<int>(layerIds.size())).first;
   const bool fill = isFilled(settings);
   entry->second = {layer->second,fill,!fill || isCut(settings)};
  }
  styles.push_back(entry->second);
 }
 return styles;
}

class QVariant;

class NativeVesselPreview {
 using ScriptResult = std::function<void(const QVariant&)>;
 using RunScript = void(*)(void*,const void*,const ScriptResult&);
 const Session& source;
 NativeSettings& settings;
 std::unique_ptr<VesselPreviewFile> snapshot;
 std::shared_ptr<NativeVesselExport> pngExport;
 void *message=nullptr,*view=nullptr,*page=nullptr;
 RunScript runScript=nullptr;
 bool english=false,loaded=false,frameReady=false,valid=false,closing=false,showingView=false;
 double unitScale=1.;
 std::string pending,sent,failure,messageText;
 const char* tr(const char* es,const char* en) const {return english?en:es;}
 static constexpr std::string_view colorTitle="LightBurn Addons · Vessel color ";
 static constexpr std::string_view studioTitle="LightBurn Addons · Vessel studio ";

 void revealView(bool visible) {
  if(showingView==visible)return;
  qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setVisible@QWidget@@UEAAX_N@Z")(message,!visible);
  if(!visible)qt<void(*)(void*)>(L"Qt6Widgets.dll","?raise@QWidget@@QEAAXXZ")(message);
  showingView=visible;
 }

 void publish() {
  if(!loaded||!valid||closing||!failure.empty())return;
  if(pending!=sent) {
   const NativeString script("window.updateTaperWarpPreview?.("+pending+");");
   runScript(page,&script,ScriptResult{});
   sent=pending;
  }
  if(frameReady)revealView(true);
 }

 void fail(const std::string& error) {
  log(error);
  failure=tr("No se pudo cargar el visor 3D. Puedes usar la pestaña 2D.",
             "The 3D preview could not load. You can use the 2D tab.");
  if(valid)showMessage(failure);
 }

 void mountView(void* parent,void* layout) {
  ensureWebEngine();
  const auto constructView=qt<void*(*)(void*,void*)>(L"Qt6WebEngineWidgets.dll","??0QWebEngineView@@QEAA@PEAVQWidget@@@Z");
  view=constructView(allocate(0x200),parent);
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setContextMenuPolicy@QWidget@@QEAAXW4ContextMenuPolicy@Qt@@@Z")(view,0);
  qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?setSizePolicy@QWidget@@QEAAXW4Policy@QSizePolicy@@0@Z")(view,13,13);
  qt<int(*)(void*,void*)>(L"Qt6Widgets.dll","?addWidget@QStackedLayout@@QEAAHPEAVQWidget@@@Z")(layout,view);
  qt<void(*)(void*)>(L"Qt6Widgets.dll","?raise@QWidget@@QEAAXXZ")(message);

  connectSignal(view,"?loadFinished@QWebEngineView@@QEAAX_N@Z","?staticMetaObject@QWebEngineView@@2UQMetaObject@@B",
                L"Qt6WebEngineWidgets.dll",parent,[this](void** arguments){
   if(closing)return;
   loaded=arguments&&arguments[1]&&*static_cast<const bool*>(arguments[1]);
   if(loaded)publish();
   else fail("Qt WebEngine could not load the local 3D preview.");
  });
  connectSignal(view,"?titleChanged@QWebEngineView@@QEAAXAEBVQString@@@Z","?staticMetaObject@QWebEngineView@@2UQMetaObject@@B",
                L"Qt6WebEngineWidgets.dll",parent,[this](void** arguments){
   if(closing||!arguments||!arguments[1])return;
   const auto title=utf8(*static_cast<const String*>(arguments[1]));
   if(title=="LightBurn Addons · 3D ready") {
    frameReady=true;
    publish();
   } else if(title=="LightBurn Addons · 3D failed") {
    fail("The 3D preview could not render the vessel.");
   } else if(title=="LightBurn Addons · Cancel video export") {
    if(pngExport)pngExport->cancelVideo();
   } else if(title=="LightBurn Addons · Export preview"||title=="LightBurn Addons · Export multiple previews"||
             title=="LightBurn Addons · Export both faces"||title=="LightBurn Addons · Export 360 video") {
    using Kind=NativeVesselExport::Kind;
    const auto kind=title=="LightBurn Addons · Export 360 video"?Kind::video:
      title=="LightBurn Addons · Export multiple previews"?Kind::multiple:
      title=="LightBurn Addons · Export both faces"?Kind::faces:Kind::preview;
    if(auto activeExport=pngExport;activeExport&&loaded)activeExport->begin(kind);
   } else if(title.compare(0,colorTitle.size(),colorTitle)==0) {
    const auto color=title.substr(colorTitle.size());
    if(dtw::validVesselColor(color)) {
     settings.setTextValue(settings.prefix+"previewVesselColor",color);
     if(!settings.sync())log("Could not save the 3D vessel color.");
    }
   } else if(title.compare(0,studioTitle.size(),studioTitle)==0) {
    const auto separator=title.find(':',studioTitle.size());
    if(separator!=std::string::npos) {
     const auto scene=title.substr(studioTitle.size(),separator-studioTitle.size());
     const auto vignette=title.substr(separator+1);
     if(dtw::validStudioScene(scene)&&(vignette=="0"||vignette=="1")) {
      settings.setTextValue(settings.prefix+"previewStudioScene",scene);
      settings.setTextValue(settings.prefix+"previewStudioVignette",vignette);
      if(!settings.sync())log("Could not save the 3D vessel studio.");
     }
    }
   }
  });
 }

 void start(const Params& p,bool compensate,bool pair) {
  const auto getPage=qt<void*(*)(void*)>(L"Qt6WebEngineWidgets.dll","?page@QWebEngineView@@QEBAPEAVQWebEnginePage@@XZ");
  const auto load=qt<void(*)(void*,const void*)>(L"Qt6WebEngineWidgets.dll","?load@QWebEngineView@@QEAAXAEBVQUrl@@@Z");
  const auto fromLocalFile=qt<void*(*)(void*,const void*)>(L"Qt6Core.dll","?fromLocalFile@QUrl@@SA?AV1@AEBVQString@@@Z");
  const auto destroyUrl=qt<void(*)(void*)>(L"Qt6Core.dll","??1QUrl@@QEAA@XZ");
  runScript=qt<RunScript>(L"Qt6WebEngineCore.dll","?runJavaScript@QWebEnginePage@@QEAAXAEBVQString@@AEBV?$function@$$A6AXAEBVQVariant@@@Z@std@@@Z");
  const auto assets=home/L"viewer";
  const auto html=readViewerAsset(assets/L"vessel-viewer.html");
  const auto renderer=readViewerAsset(assets/L"vessel-studio-radiance.js")+"\n"+
                      readViewerAsset(assets/L"vessel-studio.js")+"\n"+
                      readViewerAsset(assets/L"vessel-viewer.js");
  const auto optionalModels=assets/L"taper-warp-models.js";
  const auto models=fs::exists(optionalModels)?readViewerAsset(optionalModels):std::string{};
  page=getPage(view);
  if(!page)throw std::runtime_error("Qt WebEngine did not create a preview page.");
  pngExport=std::make_shared<NativeVesselExport>(page,view,runScript,source.single,english);
  snapshot=std::make_unique<VesselPreviewFile>();
  {
   std::ofstream file(snapshot->path,std::ios::binary);
   file.exceptions(std::ios::badbit|std::ios::failbit);
   dtw::writeVesselPreviewPage(file,html,renderer,models,p,source.single,english,compensate,
                              source.previewPaths,vesselPathStyles(source),
                              settings.text(settings.prefix+"previewVesselColor"),true,
                              settings.text(settings.prefix+"previewStudioScene"),
                              settings.text(settings.prefix+"previewStudioVignette")!="0",
                              source.vesselDesigns,pair,unitScale);
   file.close();
  }
  const NativeString file(snapshot->path.u8string());
  alignas(16) byte url[32]{};
  fromLocalFile(url,&file);
  sent=pending;
  load(view,url);
  destroyUrl(url);
 }

public:
 NativeVesselPreview(const Session& s,NativeSettings& preferences):source(s),settings(preferences){}
 void mount(void* parent,bool useEnglish,double displayScale) {
  english=useEnglish;
  unitScale=displayScale;
  const auto layout=qt<void*(*)(void*,void*)>(L"Qt6Widgets.dll","??0QStackedLayout@@QEAA@PEAVQWidget@@@Z")(allocate(0x100),parent);
  // StackAll gives the WebEngine view its final geometry while the label covers it.
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setStackingMode@QStackedLayout@@QEAAXW4StackingMode@1@@Z")(layout,1);
  messageText=tr("Cargando vista 3D…","Loading 3D preview…");
  message=label(parent,messageText);
  qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setWordWrap@QLabel@@QEAAX_N@Z")(message,true);
  qt<void(*)(void*,int)>(L"Qt6Widgets.dll","?setAlignment@QLabel@@QEAAXV?$QFlags@W4AlignmentFlag@Qt@@@@@Z")(message,0x84);
  qt<void(*)(void*,bool)>(L"Qt6Widgets.dll","?setAutoFillBackground@QWidget@@QEAAX_N@Z")(message,true);
  qt<void(*)(void*,int,int)>(L"Qt6Widgets.dll","?setSizePolicy@QWidget@@QEAAXW4Policy@QSizePolicy@@0@Z")(message,13,13);
  qt<int(*)(void*,void*)>(L"Qt6Widgets.dll","?addWidget@QStackedLayout@@QEAAHPEAVQWidget@@@Z")(layout,message);
  try {mountView(parent,layout);}
  catch(const std::exception& e) {fail(e.what());showMessage(failure);}
 }
 void showMessage(const std::string& text) {
  if(messageText!=text) {
   setText(message,text);
   messageText=text;
  }
  revealView(false);
 }
 void showUnavailable(const std::string& text) {
  valid=false;
  showMessage(text);
 }
 void update(const Params& p,bool compensate,bool pair=false) {
  valid=true;
  try {
   if(!failure.empty()) {showMessage(failure);return;}
   pending=dtw::vesselPreviewParameters(p,compensate,pair);
   if(!frameReady||!loaded)showMessage(tr("Cargando vista 3D…","Loading 3D preview…"));
   if(!snapshot)start(p,compensate,pair);
   publish();
  } catch(const std::exception& e) {fail(e.what());}
 }
 void shutdown() {closing=true;if(pngExport)pngExport->close();}
};
