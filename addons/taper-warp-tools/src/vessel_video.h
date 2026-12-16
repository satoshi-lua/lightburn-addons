#pragma once
#include <windows.h>
#include <codecapi.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>

#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

class VesselVideo {
public:
 static constexpr UINT32 width=1080,height=1440,frameRate=30,frameCount=frameRate*6;

private:
 using MediaModule = std::unique_ptr<std::remove_pointer_t<HMODULE>,decltype(&FreeLibrary)>;
 using MicrosoftFactory = Microsoft::WRL::ComPtr<IWICImagingFactory>;

 static void check(HRESULT result,const char* operation) {
  if(FAILED(result))throw std::runtime_error(std::string(operation)+" (HRESULT "+std::to_string(result)+").");
 }

 struct ComApartment {
  HRESULT state=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
  ComApartment() {if(state!=RPC_E_CHANGED_MODE)check(state,"Could not initialize COM for video export");}
  ~ComApartment() {if(SUCCEEDED(state))CoUninitialize();}
 };

 struct MediaFoundation {
  MediaModule platform{LoadLibraryExW(L"mfplat.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32),FreeLibrary};
  MediaModule readWrite{LoadLibraryExW(L"mfreadwrite.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32),FreeLibrary};

  template<typename Function>
  static Function function(HMODULE library,const char* name) {
   const auto proc=library?GetProcAddress(library,name):nullptr;
   if(!proc)throw std::runtime_error("Windows Media Foundation is unavailable.");
   return reinterpret_cast<Function>(proc);
  }

  const decltype(&MFShutdown) shutdown=function<decltype(&MFShutdown)>(platform.get(),"MFShutdown");
  const decltype(&MFCreateMediaType) createMediaType=
   function<decltype(&MFCreateMediaType)>(platform.get(),"MFCreateMediaType");
  const decltype(&MFCreateMemoryBuffer) createBuffer=
   function<decltype(&MFCreateMemoryBuffer)>(platform.get(),"MFCreateMemoryBuffer");
  const decltype(&MFCreateSample) createSample=
   function<decltype(&MFCreateSample)>(platform.get(),"MFCreateSample");
  const decltype(&MFCreateSinkWriterFromURL) createWriter=
   function<decltype(&MFCreateSinkWriterFromURL)>(readWrite.get(),"MFCreateSinkWriterFromURL");

  MediaFoundation() {
   const auto start=function<decltype(&MFStartup)>(platform.get(),"MFStartup");
   check(start(MF_VERSION,MFSTARTUP_FULL),"Could not start Windows Media Foundation");
  }
  ~MediaFoundation() {shutdown();}
 };

 ComApartment apartment;
 MediaFoundation media;
 MicrosoftFactory images;
 Microsoft::WRL::ComPtr<IMFSinkWriter> writer;
 DWORD streamIndex=0;
 unsigned frames=0;
 static constexpr UINT32 stride=width*4;
 static constexpr UINT32 targetBitRate=14000000;
 static constexpr LONGLONG ticksPerSecond=10000000;

 void setVideoType(IMFMediaType* type,const GUID& format) const {
  check(type->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video),"Could not set video media type");
  check(type->SetGUID(MF_MT_SUBTYPE,format),"Could not set video format");
  check(type->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive),"Could not set progressive video");
  check(MFSetAttributeSize(type,MF_MT_FRAME_SIZE,width,height),"Could not set video dimensions");
  check(MFSetAttributeRatio(type,MF_MT_FRAME_RATE,frameRate,1),"Could not set video frame rate");
  check(MFSetAttributeRatio(type,MF_MT_PIXEL_ASPECT_RATIO,1,1),"Could not set video aspect ratio");
 }

public:
 explicit VesselVideo(const std::filesystem::path& file) {
  check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(images.GetAddressOf())),
        "Could not start Windows Imaging Component");
  check(media.createWriter(file.c_str(),nullptr,nullptr,writer.GetAddressOf()),"Could not create the MP4 writer");
  Microsoft::WRL::ComPtr<IMFMediaType> input,output;
  check(media.createMediaType(output.GetAddressOf()),"Could not create the encoded media type");
  setVideoType(output.Get(),MFVideoFormat_H264);
  check(output->SetUINT32(MF_MT_MPEG2_PROFILE,eAVEncH264VProfile_High),"Could not set H.264 High Profile");
  check(output->SetUINT32(MF_MT_AVG_BITRATE,targetBitRate),"Could not set target video bit rate");
  check(writer->AddStream(output.Get(),&streamIndex),"Could not add the H.264 video stream");
  check(media.createMediaType(input.GetAddressOf()),"Could not create the source media type");
  setVideoType(input.Get(),MFVideoFormat_RGB32);
  check(input->SetUINT32(MF_MT_DEFAULT_STRIDE,stride),"Could not set the source row stride");
  check(writer->SetInputMediaType(streamIndex,input.Get(),nullptr),"Could not configure the H.264 video encoder");
  check(writer->BeginWriting(),"Could not start writing the MP4");
 }

 void append(std::string& png) {
  Microsoft::WRL::ComPtr<IWICStream> imageStream;
  Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
  Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
  Microsoft::WRL::ComPtr<IWICFormatConverter> rgb;
  check(images->CreateStream(imageStream.GetAddressOf()),"Could not create the video image stream");
  check(imageStream->InitializeFromMemory(reinterpret_cast<BYTE*>(png.data()),static_cast<DWORD>(png.size())),
        "Could not read a video frame");
  check(images->CreateDecoderFromStream(imageStream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,decoder.GetAddressOf()),
        "Could not decode a video frame");
  check(decoder->GetFrame(0,frame.GetAddressOf()),"Could not load a video frame");
  UINT frameWidth=0,frameHeight=0;
  check(frame->GetSize(&frameWidth,&frameHeight),"Could not read video frame dimensions");
  if(frameWidth!=width||frameHeight!=height)throw std::runtime_error("Unexpected video frame dimensions.");
  check(images->CreateFormatConverter(rgb.GetAddressOf()),"Could not create the video color converter");
  check(rgb->Initialize(frame.Get(),GUID_WICPixelFormat32bppBGR,WICBitmapDitherTypeNone,nullptr,0,
                        WICBitmapPaletteTypeCustom),"Could not convert a video frame to RGB");

  Microsoft::WRL::ComPtr<IMFMediaBuffer> buffer;
  Microsoft::WRL::ComPtr<IMFSample> sample;
  constexpr DWORD bytes=stride*height;
  check(media.createBuffer(bytes,buffer.GetAddressOf()),"Could not allocate a video frame");
  BYTE* pixels=nullptr;
  check(buffer->Lock(&pixels,nullptr,nullptr),"Could not lock a video frame");
  const auto copied=rgb->CopyPixels(nullptr,stride,bytes,pixels);
  check(buffer->Unlock(),"Could not unlock a video frame");
  check(copied,"Could not copy a video frame");
  check(buffer->SetCurrentLength(bytes),"Could not set the video frame length");
  check(media.createSample(sample.GetAddressOf()),"Could not allocate a video sample");
  check(sample->AddBuffer(buffer.Get()),"Could not set the video sample buffer");
  const auto start=frames*ticksPerSecond/frameRate;
  const auto end=(frames+1)*ticksPerSecond/frameRate;
  check(sample->SetSampleTime(start),"Could not set video frame time");
  check(sample->SetSampleDuration(end-start),"Could not set video frame duration");
  check(writer->WriteSample(streamIndex,sample.Get()),"Could not encode a video frame");
  ++frames;
 }

 void finish() {
  if(frames!=frameCount)throw std::runtime_error("The video export is missing frames.");
  check(writer->Finalize(),"Could not finish the MP4");
  writer.Reset();
 }
};
