#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "../src/telegram_service.h"
#include "../src/completion_identity.h"
#include <cassert>
#include <iostream>
#include <cstring>

using namespace telegram;
static const Config fixture{"123456:ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789","9007199254740991",true};
template<class F>void throws(F f){bool caught=false;try{f();}catch(const std::exception&){caught=true;}assert(caught);}
template<class F>void eventually(F f){auto end=std::chrono::steady_clock::now()+std::chrono::seconds(3);while(!f()){assert(std::chrono::steady_clock::now()<end);std::this_thread::sleep_for(std::chrono::milliseconds(2));}}
int main() {
 assert(validToken(fixture.token));assert(!validToken("1:invalid/token"));assert(!validToken("abc:ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"));
 assert(validChat(fixture.chat));assert(validChat("-1001234567890"));assert(!validChat("1e5"));assert(!validChat("0"));assert(!validChat("9223372036854775808"));assert(!validChat("+123"));
 auto c=decode(encode(fixture));assert(c.token==fixture.token&&c.chat==fixture.chat&&c.enabled);
 auto unicode=JsonReader("\"caf\\u00e9 \\ud83d\\ude00\"").parse();assert(unicode.value==u8"café 😀");
 assert(JsonReader(quote("a\n\"b\\")).parse().value=="a\n\"b\\");
 for(auto malformed:{"{} garbage","[1,]","{\"x\":1,\"x\":2}","\"\\ud800\"","01","trueX","1e","\"bad\nvalue\""})throws([&]{JsonReader(malformed).parse();});
 throws([]{JsonReader(std::string(40,'[')).parse();});
 auto updates=checkedReply({200,R"({"ok":true,"result":[{"message":{"text":"/start","chat":{"id":9007199254740991,"type":"private"}}},{"message":{"text":"/start","chat":{"id":9007199254740991,"type":"private"}}},{"message":{"text":"/start","chat":{"id":-123,"type":"group"}}},{"message":{"text":"hello","chat":{"id":456,"type":"private"}}}]})"});
 auto chats=privateStartChats(updates);assert(chats.size()==1&&chats[0]==fixture.chat);
 for(unsigned status:{401,403,409,429,500})throws([&]{checkedReply({status,"not JSON"});});
 throws([]{checkedReply({200,R"({"ok":"true","result":{}})"});});
 assert(completionEvent(1025)&&!completionEvent(1001));assert(supportsCompletion("1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b"));assert(!supportsCompletion("68a80dabab4b05c3773a231d3aaaa0adf64df61b4bee2aeced6fa369b0ef149b"));
 OperationIdentity first{100,200,{123456789,0}},second{100,200,{123456790,0}};
 CompletionHistory history;assert(history.accept(first));assert(!history.accept(first));assert(history.accept(second));assert(!history.accept(first));assert(!history.accept(second));
 assert(history.accept(std::nullopt)&&history.accept(std::nullopt));
 // Synthetic native layouts: all known families, stale/invalid clocks,
 // unsupported builds and unknown vtables. Never inspect a host process.
 for(auto layout:std::vector<std::array<uintptr_t,3>>{{0x13481f8,0x68,0x210},{0x1345278,0x68,0x2e0},{0x133f918,0x258,0x90}}) {
  constexpr uintptr_t image=0x10000000,protocol=0x30000000,worker=0x40000000;
  uintptr_t vtable=image+layout[0];std::array<int64_t,2> clock{1234567890123,0};
  auto reader=[&](uintptr_t address,void* output,size_t size){
   const void* value=nullptr;size_t expected=0;
   if(address==image+0x1f74490){value=&protocol;expected=sizeof(protocol);}
   else if(address==protocol){value=&vtable;expected=sizeof(vtable);}
   else if(address==protocol+layout[1]){value=&worker;expected=sizeof(worker);}
   else if(address==worker+layout[2]){value=clock.data();expected=sizeof(clock);}
   if(!value||size!=expected)return false;std::memcpy(output,value,size);return true;
  };
  auto key=completionIdentity(image,"1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b",reader);
  assert(key&&key->worker==worker&&key->started==clock);
  clock[0]=0;assert(!completionIdentity(image,"1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b",reader));
  assert(!completionIdentity(image,"unsupported",reader));
  vtable=0;assert(!completionIdentity(image,"1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b",reader));
 }

 // Block a fake transport while enqueueing a second real completion. The GUI
 // producer must remain free; separate short jobs must not be debounced away.
 std::mutex m;std::condition_variable cv;bool release=false,entered=false;int sends=0;
 {
  Service service([&](const std::string& token,const std::string& method,const std::string& body){
   assert(token==fixture.token&&method=="sendMessage");auto payload=JsonReader(body).parse();assert(payload.get("chat_id").value==fixture.chat);
   std::unique_lock<std::mutex> lock(m);entered=true;cv.notify_all();cv.wait(lock,[&]{return release;});++sends;cv.notify_all();return Reply{200,R"({"ok":true,"result":{"message_id":1}})"};
  });
  CompletionHistory notifications;
  auto notify=[&](const OperationIdentity& identity){if(notifications.accept(identity))service.onEvent(1025,"operation completed");};
  service.configure(fixture);service.onEvent(1001,"ignored");notify(first);notify(first);
  {std::unique_lock<std::mutex> lock(m);assert(cv.wait_for(lock,std::chrono::seconds(3),[&]{return entered;}));}
  notify(second);notify(second);notify(first);
  {std::lock_guard<std::mutex> lock(m);release=true;}cv.notify_all();
  eventually([&]{std::lock_guard<std::mutex> lock(m);return sends==2;});
  eventually([&]{return service.lastDelivery()=="Completion notification sent.";});
  auto disabled=fixture;disabled.enabled=false;service.configure(disabled);service.onEvent(1025,"disabled");
 }
 assert(sends==2);
 {
  Service service([](const std::string&,const std::string& method,const std::string&){return method=="getMe"?Reply{200,R"({"ok":true,"result":{"id":1}})"}:Reply{200,R"({"ok":true,"result":[{"message":{"text":"/start","chat":{"id":12,"type":"private"}}},{"message":{"text":"/start","chat":{"id":34,"type":"private"}}}]})"};});
  auto ticket=service.request(Action::Discover,fixture);eventually([&]{return service.latest().ticket==ticket;});assert(!service.latest().success&&service.latest().chat.empty());
 }
 {
  int attempts=0;Service service([&](const std::string&,const std::string&,const std::string&)->Reply{++attempts;throw std::runtime_error("Delivery unknown.");});
  auto ticket=service.request(Action::Test,fixture);eventually([&]{return service.latest().ticket==ticket;});assert(!service.latest().success&&attempts==1);
 }
 {
  int attempts=0;Service service([&](const std::string&,const std::string&,const std::string&){if(++attempts==1)return Reply{429,R"({"ok":false,"parameters":{"retry_after":1}})"};return Reply{200,R"({"ok":true,"result":{"message_id":2}})"};});
  auto ticket=service.request(Action::Test,fixture);eventually([&]{return service.latest().ticket==ticket;});assert(service.latest().success&&attempts==2);
 }
 std::cout<<"PASS: Telegram parsing, exact chat IDs, config, private chat discovery, passive events, asynchronous queue, disabled state and ambiguous delivery\n";
}
