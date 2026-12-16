#include <charconv>
#include <commdlg.h>
#include <objbase.h>
#include <wincrypt.h>
#include "vessel_video.h"

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "crypt32.lib")

class QVariant;

class NativeVesselExport : public std::enable_shared_from_this<NativeVesselExport> {
public:
 enum class Kind { preview, multiple, faces, video };

private:
 using Result = std::function<void(const QVariant&)>;
 using Run = void(*)(void*,const void*,const Result&);
 static constexpr size_t block = 128*1024, maxFrame = 16*1024*1024;
 static constexpr std::array angles{0,90,180,270};
 void* page;
 void* parent;
 Run run;
 const bool single,english;
 bool busy=false;
 Kind kind=Kind::preview;
 uint64_t generation=0;
 size_t frame=0,received=0,total=0;
 fs::path output,staging;
 std::vector<fs::path> temporaryFiles;
 std::unique_ptr<VesselVideo> video;
 std::string image;

 std::wstring stem() const {return single?L"taper-warp-v2":L"dual-taper-warp";}
 bool pngFolder() const {return kind==Kind::multiple||kind==Kind::faces;}
 size_t pngCount() const {return kind==Kind::faces?2:kind==Kind::multiple?angles.size():1;}

 fs::path chooseFile() const {
  wchar_t path[32768]{};
  const bool isVideo=kind==Kind::video;
  const auto name=stem()+(isVideo?L"-360.mp4":L".png");
  std::copy(name.begin(),name.end(),path);
  OPENFILENAMEW dialog{};
  dialog.lStructSize=sizeof(dialog);
  dialog.hwndOwner=GetActiveWindow();
  dialog.lpstrFilter=isVideo?L"MP4 (*.mp4)\0*.mp4\0\0":L"PNG (*.png)\0*.png\0\0";
  dialog.lpstrFile=path;
  dialog.nMaxFile=static_cast<DWORD>(std::size(path));
  dialog.lpstrDefExt=isVideo?L"mp4":L"png";
  dialog.lpstrTitle=isVideo?(english?L"Export 360° video":L"Exportar video 360°"):
                            (english?L"Export preview":L"Exportar vista");
  dialog.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_OVERWRITEPROMPT;
  if(GetSaveFileNameW(&dialog))return fs::path(path);
  if(CommDlgExtendedError())throw std::runtime_error("Could not open the export file dialog.");
  return {};
 }

 fs::path chooseDirectory() const {
  const NativeString caption(kind==Kind::faces?(english?"Export front and back":"Exportar frente y reverso"):
                                              (english?"Export multiple previews":"Exportar varias vistas")), initial("");
  String picked;
  qt<void*(*)(void*,void*,const void*,const void*,int)>(L"Qt6Widgets.dll",
   "?getExistingDirectory@QFileDialog@@SA?AVQString@@PEAVQWidget@@AEBV2@1V?$QFlags@W4Option@QFileDialog@@@@@Z")(
    &picked,parent,&caption,&initial,1);
  const auto release=[](String* value){stringFree(*value);};
  const std::unique_ptr<String,decltype(release)> cleanup(&picked,release);
  return fs::u8path(utf8(picked));
 }

 static std::wstring tempName() {
  GUID guid{};
  wchar_t text[40]{};
  if(FAILED(CoCreateGuid(&guid))||!StringFromGUID2(guid,text,40))throw std::runtime_error("Could not name the export staging file.");
  return std::wstring(L".lightburn-preview-")+text;
 }

 static std::string readAsciiResult(const QVariant& value) {
  String text;
  qt<void*(*)(const QVariant*,String*)>(L"Qt6Core.dll","?toString@QVariant@@QEBA?AVQString@@XZ")(&value,&text);
  const auto release=[](String* result){stringFree(*result);};
  const std::unique_ptr<String,decltype(release)> cleanup(&text,release);
  const auto length=at<int64_t>(&text,16);
  const auto data=at<const wchar_t*>(&text,8);
  if(length<=0||length>static_cast<int64_t>(block)||!data)throw std::runtime_error("Incomplete export response.");
  std::string bytes(static_cast<size_t>(length),'\0');
  for(size_t i=0;i<bytes.size();++i) {
   if(data[i]>127)throw std::runtime_error("Invalid export response.");
   bytes[i]=static_cast<char>(data[i]);
  }
  return bytes;
 }

 void execute(const std::string& code,const Result& callback={}) {
  const NativeString script(code);
  run(page,&script,callback);
 }

 void query(const std::string& code,std::function<void(std::string)> receive) {
  execute(code,[weak=weak_from_this(),job=generation,receive=std::move(receive)](const QVariant& value) {
   const auto self=weak.lock();
   if(!self||!self->page||!self->busy||self->generation!=job)return;
   try {receive(readAsciiResult(value));}
   catch(const std::exception& error) {log(error.what());self->finish("error");}
  });
 }

 void cleanup() {
  std::error_code error;
  video.reset();
  for(const auto& file:temporaryFiles)fs::remove(file,error);
  temporaryFiles.clear();
  if(kind!=Kind::preview&&!staging.empty())fs::remove(staging,error);
  staging.clear();
  image.clear();
 }

 void finish(const char* status) {
  cleanup();
  busy=false;
  if(page)execute(std::string("window.finishVesselExport?.('")+status+"');");
 }

 void writeFrame() {
  if(image.size()<24||image.compare(0,8,"\x89PNG\r\n\x1a\n"))throw std::runtime_error("The exported frame was not a PNG.");
  if(kind==Kind::video) {
   if(image.size()<4||image.compare(0,2,"\xff\xd8"))throw std::runtime_error("Invalid video frame image.");
   video->append(image);
   if(++frame<VesselVideo::frameCount) {requestFrame();return;}
   video->finish();
   if(!MoveFileExW(temporaryFiles.front().c_str(),output.c_str(),MOVEFILE_REPLACE_EXISTING))
    throw std::runtime_error("Could not save the MP4 at the selected destination.");
   finish("saved");
   return;
  }
  if(image.size()<24||image.compare(0,8,"\x89PNG\r\n\x1a\n"))throw std::runtime_error("The exported view was not a PNG.");
  auto file=staging;
  if(kind==Kind::multiple)file/=L"vista-"+std::to_wstring(angles.at(frame))+L".png";
  if(kind==Kind::faces)file/=frame==0?(english?L"front.png":L"frente.png"):(english?L"back.png":L"reverso.png");
  const auto handle=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(handle==INVALID_HANDLE_VALUE)throw std::runtime_error("Could not create the export staging file.");
  DWORD written=0;
  const bool complete=WriteFile(handle,image.data(),static_cast<DWORD>(image.size()),&written,nullptr)&&written==image.size();
  CloseHandle(handle);
  temporaryFiles.push_back(std::move(file));
  if(!complete)throw std::runtime_error("Could not write the exported PNG.");
  if(pngFolder()&&++frame<pngCount()) {
   requestFrame();
   return;
  }
  if(pngFolder()) {
   const auto folder=output/(stem()+(kind==Kind::faces?L"-front-back":L"-360"));
   for(int suffix=1;suffix<=1000;++suffix) {
    const auto target=suffix==1?folder:fs::path(folder.wstring()+L"-"+std::to_wstring(suffix));
    if(MoveFileExW(staging.c_str(),target.c_str(),0)) {finish("saved");return;}
    if(!fs::exists(target))break;
   }
   throw std::runtime_error("Could not publish the folder of vessel views.");
  }
  if(!MoveFileExW(staging.c_str(),output.c_str(),MOVEFILE_REPLACE_EXISTING))
   throw std::runtime_error("Could not save the exported PNG at the selected destination.");
  finish("saved");
 }

 void requestBlock() {
  const auto count=std::min(block,total-received);
  query("window.vesselExportPart("+std::to_string(frame)+','+std::to_string(received)+','+std::to_string(count)+')',
        [this,count](const std::string& base64) {
   if(base64.size()!=count)throw std::runtime_error("Incomplete exported frame.");
   auto size=static_cast<DWORD>(count/4*3);
   const auto offset=image.size();
   image.resize(offset+size);
   if(!CryptStringToBinaryA(base64.data(),static_cast<DWORD>(count),CRYPT_STRING_BASE64|CRYPT_STRING_STRICT,
       reinterpret_cast<BYTE*>(image.data()+offset),&size,nullptr,nullptr))throw std::runtime_error("Invalid export encoding.");
   image.resize(offset+size);
   received+=count;
   if(received==total)writeFrame();
   else requestBlock();
  });
 }

 void requestFrame() {
  const auto index=std::to_string(frame);
  const auto script=kind==Kind::video?
   "window.renderVesselVideoFrame("+index+','+std::to_string(VesselVideo::frameCount)+','+
     std::to_string(VesselVideo::width)+','+std::to_string(VesselVideo::height)+')':
   "window.vesselExportPart("+index+",0,0)";
  query(script,[this](const std::string& size) {
   const auto parsed=std::from_chars(size.data(),size.data()+size.size(),total);
   if(parsed.ec!=std::errc{}||parsed.ptr!=size.data()+size.size()||!total||total>maxFrame||total%4)
    throw std::runtime_error("Invalid exported frame size.");
   image.clear();
   image.reserve(total/4*3);
   received=0;
   requestBlock();
  });
 }

public:
 NativeVesselExport(void* sourcePage,void* window,Run executeScript,bool useSingle,bool useEnglish)
    :page(sourcePage),parent(window),run(executeScript),single(useSingle),english(useEnglish){}
 ~NativeVesselExport(){cleanup();}
 void close(){page=nullptr;cleanup();}
 void cancelVideo(){if(busy&&kind==Kind::video)finish("cancelled");}

 void begin(Kind selected) {
  if(!page||busy)return;
  ++generation;
  busy=true;
  kind=selected;
  frame=0;
  try {
   output=pngFolder()?chooseDirectory():chooseFile();
   if(!page||!busy)return;
   if(output.empty()) {finish("cancelled");return;}
   const auto root=pngFolder()?output:output.parent_path();
   if(kind!=Kind::preview) {
    const auto directory=root/tempName();
    if(!fs::create_directory(directory))throw std::runtime_error("Could not stage the vessel views.");
    staging=directory;
   } else {
    staging=root/(tempName()+L".png");
   }
   temporaryFiles.reserve(pngCount());
   if(kind==Kind::video) {
    temporaryFiles.push_back(staging/L"video.mp4");
    video=std::make_unique<VesselVideo>(temporaryFiles.front());
   }
   requestFrame();
  } catch(const std::exception& e) {log(e.what());finish("error");}
 }
};
