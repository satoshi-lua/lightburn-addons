#pragma once
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace telegram {
// Small bounded JSON reader for Bot API responses. Numbers retain their exact
// spelling: Telegram chat identifiers must never pass through floating point.
struct Json {
 enum Type {Null, Boolean, Number, Text, Array, Object} type=Null;
 std::string value;
 std::vector<Json> items;
 std::map<std::string,Json> fields;
 const Json& get(const std::string& key)const {
  static const Json empty;auto i=fields.find(key);return i==fields.end()?empty:i->second;
 }
 bool isTrue()const{return type==Boolean&&value=="true";}
};
class JsonReader {
 std::string_view input;size_t pos=0,nodes=0;
 [[noreturn]] void fail()const{throw std::runtime_error("Invalid Telegram JSON response.");}
 void space(){while(pos<input.size()&&(input[pos]==' '||input[pos]=='\r'||input[pos]=='\n'||input[pos]=='\t'))++pos;}
 bool take(char c){space();if(pos<input.size()&&input[pos]==c){++pos;return true;}return false;}
 unsigned hex4(){unsigned n=0;for(int i=0;i<4;i++) {if(pos>=input.size())fail();char c=input[pos++];unsigned v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:99;if(v>15)fail();n=n*16+v;}return n;}
 static void appendUtf8(std::string& s,unsigned c) {
  if(c<0x80)s+=char(c);
  else if(c<0x800){s+=char(0xc0|(c>>6));s+=char(0x80|(c&63));}
  else if(c<0x10000){s+=char(0xe0|(c>>12));s+=char(0x80|((c>>6)&63));s+=char(0x80|(c&63));}
  else{s+=char(0xf0|(c>>18));s+=char(0x80|((c>>12)&63));s+=char(0x80|((c>>6)&63));s+=char(0x80|(c&63));}
 }
 std::string text() {
  if(!take('"'))fail();std::string s;
  while(pos<input.size()) {
   unsigned char c=input[pos++];if(c=='"')return s;if(c<32)fail();
   if(c!='\\'){s+=char(c);continue;}
   if(pos>=input.size())fail();c=input[pos++];
   switch(c) {
    case '"':case '\\':case '/':s+=char(c);break;
    case 'b':s+='\b';break;case 'f':s+='\f';break;case 'n':s+='\n';break;case 'r':s+='\r';break;case 't':s+='\t';break;
    case 'u':{unsigned cp=hex4();if(cp>=0xd800&&cp<=0xdbff){if(pos+2>input.size()||input.substr(pos,2)!="\\u")fail();pos+=2;unsigned low=hex4();if(low<0xdc00||low>0xdfff)fail();cp=0x10000+((cp-0xd800)<<10)+low-0xdc00;}else if(cp>=0xdc00&&cp<=0xdfff)fail();appendUtf8(s,cp);break;}
    default:fail();
   }
  }fail();
 }
 Json read(unsigned depth) {
  if(depth>32||++nodes>100000)fail();space();if(pos>=input.size())fail();Json j;
  if(input[pos]=='"'){j.type=Json::Text;j.value=text();return j;}
  if(take('{')){j.type=Json::Object;if(take('}'))return j;do{auto key=text();if(!take(':'))fail();auto val=read(depth+1);if(!j.fields.emplace(key,std::move(val)).second)fail();}while(take(','));if(!take('}'))fail();return j;}
  if(take('[')){j.type=Json::Array;if(take(']'))return j;do{j.items.push_back(read(depth+1));}while(take(','));if(!take(']'))fail();return j;}
  for(auto word:{"true","false","null"})if(input.substr(pos,std::char_traits<char>::length(word))==word){pos+=std::char_traits<char>::length(word);j.type=word[0]=='n'?Json::Null:Json::Boolean;j.value=word;return j;}
  auto begin=pos;if(input[pos]=='-')++pos;
  if(pos>=input.size())fail();
  if(input[pos]=='0')++pos;else{if(input[pos]<'1'||input[pos]>'9')fail();while(pos<input.size()&&input[pos]>='0'&&input[pos]<='9')++pos;}
  if(pos<input.size()&&input[pos]=='.'){++pos;auto start=pos;while(pos<input.size()&&input[pos]>='0'&&input[pos]<='9')++pos;if(start==pos)fail();}
  if(pos<input.size()&&(input[pos]=='e'||input[pos]=='E')){++pos;if(pos<input.size()&&(input[pos]=='+'||input[pos]=='-'))++pos;auto start=pos;while(pos<input.size()&&input[pos]>='0'&&input[pos]<='9')++pos;if(start==pos)fail();}
  j.type=Json::Number;j.value=std::string(input.substr(begin,pos-begin));return j;
 }
public:
 explicit JsonReader(std::string_view s):input(s){if(s.size()>2*1024*1024)fail();}
 Json parse(){auto j=read(0);space();if(pos!=input.size())fail();return j;}
};
inline std::string quote(std::string_view value) {
 std::string s="\"";const char* hex="0123456789abcdef";
 for(unsigned char c:value){if(c=='"'||c=='\\'){s+='\\';s+=char(c);}else if(c<32){s+="\\u00";s+=hex[c>>4];s+=hex[c&15];}else s+=char(c);}return s+'"';
}
inline bool validToken(std::string_view s) {
 auto split=s.find(':');if(split<1||split>20||split==std::string_view::npos||s.size()<25||s.size()>256)return false;
 for(size_t i=0;i<s.size();i++)if(i!=split) {
  char c=s[i];if(i<split){if(c<'0'||c>'9')return false;}
  else if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
 }return true;
}
inline bool validChat(std::string_view s) {
 if(s.empty()||s.size()>20)return false;int64_t id=0;auto r=std::from_chars(s.data(),s.data()+s.size(),id);
 return r.ec==std::errc{}&&r.ptr==s.data()+s.size()&&id!=0;
}
struct Config {std::string token,chat;bool enabled=false;};
inline std::string encode(const Config& c){return "{\"token\":"+quote(c.token)+",\"chat\":"+quote(c.chat)+",\"enabled\":"+(c.enabled?"true":"false")+"}";}
inline Config decode(std::string_view text) {
 auto j=JsonReader(text).parse();Config c{j.get("token").value,j.get("chat").value,j.get("enabled").isTrue()};
 if(j.type!=Json::Object||!validToken(c.token)||(!c.chat.empty()&&!validChat(c.chat))||(c.enabled&&!validChat(c.chat)))throw std::runtime_error("Invalid saved Telegram settings.");return c;
}
struct Reply {unsigned status=0;std::string body;};
inline Json checkedReply(const Reply& reply) {
 if(reply.status==401||reply.status==404)throw std::runtime_error("Bot token was rejected. Check the token from BotFather.");
 if(reply.status==403)throw std::runtime_error("The bot cannot send to this chat. Open the bot and send /start.");
 if(reply.status==409)throw std::runtime_error("The bot is used by a webhook or another connection. Use a dedicated bot or enter Chat ID manually.");
 if(reply.status==429)throw std::runtime_error("Telegram rate limit reached. Try again later.");
 if(reply.status!=200)throw std::runtime_error("Telegram request failed (HTTP "+std::to_string(reply.status)+").");
 auto json=JsonReader(reply.body).parse();if(!json.get("ok").isTrue())throw std::runtime_error("Telegram rejected the request. Check the bot and Chat ID.");return json;
}
inline std::vector<std::string> privateStartChats(const Json& json) {
 if(json.get("result").type!=Json::Array)throw std::runtime_error("Unexpected Telegram chat response.");
 std::vector<std::string> chats;
 for(const auto& update:json.get("result").items) {
  const auto& m=update.get("message");const auto& chat=m.get("chat");const auto& text=m.get("text");const auto& id=chat.get("id");
  if(chat.get("type").value!="private"||text.type!=Json::Text||id.type!=Json::Number||!validChat(id.value))continue;
  if(text.value!="/start"&&text.value.rfind("/start ",0)!=0)continue;
  if(std::find(chats.begin(),chats.end(),id.value)==chats.end())chats.push_back(id.value);
 }return chats;
}
inline bool supportsCompletion(std::string_view hash){return hash=="1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b";}
inline bool completionEvent(unsigned type){return type==1025;}
}
