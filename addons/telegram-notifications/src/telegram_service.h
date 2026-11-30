#pragma once
#include "telegram_core.h"
#include <windows.h>
#include <wincred.h>
#include <winhttp.h>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#pragma comment(lib,"winhttp.lib")
#pragma comment(lib,"advapi32.lib")

namespace telegram {
inline constexpr wchar_t credentialName[]=L"LightBurnAddons/Telegram/v1";
inline Config loadConfig() {
 PCREDENTIALW credential=nullptr;
 if(!CredReadW(credentialName,CRED_TYPE_GENERIC,0,&credential)) {
  if(GetLastError()==ERROR_NOT_FOUND)return {};
  throw std::runtime_error("Could not read Telegram settings from Windows Credential Manager.");
 }
 std::string blob(reinterpret_cast<char*>(credential->CredentialBlob),credential->CredentialBlobSize);
 CredFree(credential);return decode(blob);
}
inline void saveConfig(const Config& c) {
 if(!validToken(c.token)||(!c.chat.empty()&&!validChat(c.chat))||(c.enabled&&!validChat(c.chat)))throw std::runtime_error("Enter a valid bot token and Chat ID before enabling notifications.");
 auto blob=encode(c);CREDENTIALW credential{};credential.Type=CRED_TYPE_GENERIC;credential.TargetName=const_cast<wchar_t*>(credentialName);
 credential.CredentialBlob=reinterpret_cast<LPBYTE>(blob.data());credential.CredentialBlobSize=static_cast<DWORD>(blob.size());credential.Persist=CRED_PERSIST_LOCAL_MACHINE;
 if(!CredWriteW(&credential,0))throw std::runtime_error("Could not save Telegram settings in Windows Credential Manager.");
}
inline void forgetConfig() {
 if(!CredDeleteW(credentialName,CRED_TYPE_GENERIC,0)&&GetLastError()!=ERROR_NOT_FOUND)throw std::runtime_error("Could not remove Telegram settings from Windows Credential Manager.");
}
struct InternetHandle {
 HINTERNET h=nullptr;
 explicit InternetHandle(HINTERNET v):h(v){if(!h)throw std::runtime_error("Could not open a secure Telegram connection.");}
 ~InternetHandle(){if(h)WinHttpCloseHandle(h);}
 InternetHandle(const InternetHandle&)=delete;InternetHandle& operator=(const InternetHandle&)=delete;
};
inline Reply httpRequest(const std::string& token,const std::string& method,const std::string& body) {
 if(!validToken(token)||(method!="getMe"&&method!="getUpdates"&&method!="sendMessage"))throw std::runtime_error("Invalid Telegram request settings.");
 InternetHandle session(WinHttpOpen(L"LightBurnAddons/Telegram",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
 if(!WinHttpSetTimeouts(session.h,5000,5000,5000,5000))throw std::runtime_error("Could not configure Telegram connection timeouts.");
 InternetHandle connection(WinHttpConnect(session.h,L"api.telegram.org",INTERNET_DEFAULT_HTTPS_PORT,0));
 std::string path="/bot"+token+"/"+method;std::wstring widePath(path.begin(),path.end());
 InternetHandle request(WinHttpOpenRequest(connection.h,L"POST",widePath.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE));
 DWORD disable=WINHTTP_DISABLE_REDIRECTS;
 if(!WinHttpSetOption(request.h,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof(disable)))throw std::runtime_error("Could not restrict Telegram redirects.");
 if(!WinHttpSendRequest(request.h,L"Content-Type: application/json\r\n",DWORD(-1L),const_cast<char*>(body.data()),DWORD(body.size()),DWORD(body.size()),0)||!WinHttpReceiveResponse(request.h,nullptr))
  throw std::runtime_error("Telegram connection failed or timed out. Delivery may be unknown; no automatic resend was made.");
 Reply reply;DWORD bytes=sizeof(DWORD),status=0;
 if(!WinHttpQueryHeaders(request.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&bytes,WINHTTP_NO_HEADER_INDEX))throw std::runtime_error("Could not read Telegram response status.");
 reply.status=status;auto started=GetTickCount64();
 for(;;) {
  char chunk[8192];DWORD read=0;
  if(!WinHttpReadData(request.h,chunk,sizeof(chunk),&read))throw std::runtime_error("Telegram response was interrupted. Delivery may be unknown.");
  if(!read)break;
  if(reply.body.size()+read>2*1024*1024||GetTickCount64()-started>20000)throw std::runtime_error("Telegram response exceeded its size or time limit.");
  reply.body.append(chunk,read);
 }return reply;
}
enum class Action {Discover,Test,Completion};
struct Result {uint64_t ticket=0;Action action=Action::Test;bool success=false;std::string chat,message;};
class Service {
public:
 using Transport=std::function<Reply(const std::string&,const std::string&,const std::string&)>;
private:
 struct Job {uint64_t ticket;Action action;Config config;std::string message;};
 mutable std::mutex mutex;std::condition_variable wake;
 std::deque<Job> queue;Config config;Result result;std::string delivery="No notifications sent yet.";
 bool stopping=false;uint64_t serial=0;Transport transport;std::thread worker;
 Result execute(const Job& job) {
  Result r;r.ticket=job.ticket;r.action=job.action;
  try {
   if(job.action==Action::Discover) {
    checkedReply(transport(job.config.token,"getMe","{}"));
    auto chats=privateStartChats(checkedReply(transport(job.config.token,"getUpdates","{\"timeout\":0,\"limit\":100,\"allowed_updates\":[\"message\"]}")));
    if(chats.empty())throw std::runtime_error("Send /start to your bot in Telegram, then click Find chat again. You can also enter Chat ID manually.");
    if(chats.size()!=1)throw std::runtime_error("Multiple private chats were found. Enter your own Chat ID manually; no chat was selected.");
    r.chat=chats.front();r.message="Chat found: "+r.chat+". Verify it with Send test message, then Save.";
   } else {
    auto body="{\"chat_id\":"+quote(job.config.chat)+",\"text\":"+quote(job.message)+"}";
    auto response=transport(job.config.token,"sendMessage",body);
    // Only retry explicit rate-limit rejections. Network errors are ambiguous
    // and automatically retrying those could duplicate a delivered message.
    if(response.status==429) {
     int seconds=0;auto json=JsonReader(response.body).parse();auto& wait=json.get("parameters").get("retry_after");
     if(wait.type==Json::Number){auto p=std::from_chars(wait.value.data(),wait.value.data()+wait.value.size(),seconds);if(p.ec!=std::errc{}||p.ptr!=wait.value.data()+wait.value.size())seconds=0;}
     if(seconds>0&&seconds<=15) {
      std::unique_lock<std::mutex> lock(mutex);
      if(wake.wait_for(lock,std::chrono::seconds(seconds),[&]{return stopping;}))throw std::runtime_error("Telegram sender stopped.");
      lock.unlock();response=transport(job.config.token,"sendMessage",body);
     }
    }
    checkedReply(response);r.message=job.action==Action::Test?"Test message sent. Check Telegram.":"Completion notification sent.";
   }r.success=true;
  }catch(const std::exception& e){r.message=e.what();}catch(...){r.message="Telegram request failed.";}
  return r;
 }
 void run() {
  for(;;) {
   Job job;
   {std::unique_lock<std::mutex> lock(mutex);wake.wait(lock,[&]{return stopping||!queue.empty();});if(stopping)return;job=std::move(queue.front());queue.pop_front();}
   auto value=execute(job);
   {std::lock_guard<std::mutex> lock(mutex);if(job.action==Action::Completion)delivery=value.message;else result=std::move(value);}
  }
 }
 uint64_t enqueueLocked(Action action,const Config& c,std::string message) {
  if(stopping)throw std::runtime_error("Telegram sender is shutting down.");
  if(queue.size()>=64)throw std::runtime_error("Telegram send queue is full. Check the network connection.");
  auto ticket=++serial;queue.push_back({ticket,action,c,std::move(message)});wake.notify_one();return ticket;
 }
public:
 explicit Service(Transport request=httpRequest):transport(std::move(request)),worker([this]{run();}){}
 ~Service(){stop();if(worker.joinable())worker.join();}
 Service(const Service&)=delete;Service& operator=(const Service&)=delete;
 void stop(){std::lock_guard<std::mutex> lock(mutex);stopping=true;queue.clear();wake.notify_all();}
 void configure(Config c){std::lock_guard<std::mutex> lock(mutex);config=std::move(c);queue.erase(std::remove_if(queue.begin(),queue.end(),[](const Job& j){return j.action==Action::Completion;}),queue.end());}
 Config settings()const{std::lock_guard<std::mutex> lock(mutex);return config;}
 Result latest()const{std::lock_guard<std::mutex> lock(mutex);return result;}
 std::string lastDelivery()const{std::lock_guard<std::mutex> lock(mutex);return delivery;}
 uint64_t request(Action action,const Config& c) {
  if(action==Action::Completion||!validToken(c.token)||(action==Action::Test&&!validChat(c.chat)))throw std::runtime_error("Enter a valid token and, for the test, a valid Chat ID.");
  std::lock_guard<std::mutex> lock(mutex);return enqueueLocked(action,c,"LightBurn Addons: Telegram notifications are connected.");
 }
 void onEvent(unsigned type,std::string completionText) noexcept {
  if(!completionEvent(type))return;
  try{std::lock_guard<std::mutex> lock(mutex);if(!stopping&&config.enabled&&validToken(config.token)&&validChat(config.chat))enqueueLocked(Action::Completion,config,std::move(completionText));}
  catch(...){try{std::lock_guard<std::mutex> lock(mutex);delivery="Completion notification could not be queued.";}catch(...){}}
 }
};
}
