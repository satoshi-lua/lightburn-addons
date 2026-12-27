#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace name_logo {
struct Point {double x=0,y=0;};
struct Bounds {double x=0,y=0,width=0,height=0;};
using Matrix=std::array<float,6>;
inline bool valid(Bounds b) {
 return std::isfinite(b.x)&&std::isfinite(b.y)&&std::isfinite(b.width)&&std::isfinite(b.height)&&
  std::abs(b.x)<1e7&&std::abs(b.y)<1e7&&b.width>0&&b.height>0&&b.width<1e6&&b.height<1e6;
}
inline Matrix multiply(const Matrix& a,const Matrix& b) {
 return {a[0]*b[0]+a[2]*b[1],a[1]*b[0]+a[3]*b[1],a[0]*b[2]+a[2]*b[3],a[1]*b[2]+a[3]*b[3],
 a[0]*b[4]+a[2]*b[5]+a[4],a[1]*b[4]+a[3]*b[5]+a[5]};
}
inline Matrix inverse(const Matrix& m) {
 double d=double(m[0])*m[3]-double(m[1])*m[2];
 if(!std::isfinite(d)||std::abs(d)<1e-10)throw std::runtime_error("The parent transformation is singular.");
 Matrix r{float(m[3]/d),float(-m[1]/d),float(-m[2]/d),float(m[0]/d),0,0};
 r[4]=-r[0]*m[4]-r[2]*m[5];r[5]=-r[1]*m[4]-r[3]*m[5];return r;
}
inline Point vector(const Matrix& m,Point p){return {m[0]*p.x+m[2]*p.y,m[1]*p.x+m[3]*p.y};}
inline double logoOffsetFromCanvas(Bounds logo,double textCenterY,bool yUp) {
 const double delta=logo.y+logo.height/2-textCenterY;
 return yUp?delta:-delta;
}
struct Plan {Point text,logo;double xScale=1;Bounds textBox,logoBox;};
inline Plan plan(Bounds text,Bounds logo,double right,double gap,double centerY,double logoOffsetMm,bool yUp,double maxWidth,bool shrink) {
 if(!valid(text)||!valid(logo)||!std::isfinite(right)||std::abs(right)>1e6||!std::isfinite(gap)||gap<0||gap>1e5||
 !std::isfinite(centerY)||!std::isfinite(logoOffsetMm)||!std::isfinite(maxWidth)||maxWidth<=0||maxWidth>1e5)
  throw std::runtime_error("Check the text and layout dimensions.");
 Plan p;p.xScale=shrink?std::min(1.,maxWidth/text.width):1.;
 if(!shrink&&text.width>maxWidth+.001)throw std::runtime_error("The name exceeds the maximum width. Enable horizontal compression or increase the limit.");
 p.textBox={right-text.width*p.xScale,centerY-text.height/2,text.width*p.xScale,text.height};
 p.text={p.textBox.x-text.x*p.xScale,p.textBox.y-text.y};
 double y=centerY-logo.height/2+(yUp?logoOffsetMm:-logoOffsetMm);
 p.logoBox={p.textBox.x-gap-logo.width,y,logo.width,logo.height};
 p.logo={p.logoBox.x-logo.x,p.logoBox.y-logo.y};
 if(!valid(p.textBox)||!valid(p.logoBox))throw std::runtime_error("The resulting position is out of range.");return p;
}
inline std::string trim(std::string s) {
 auto white=[](unsigned char c){return c==' '||c=='\t'||c=='\r';};
 while(!s.empty()&&white(s.back()))s.pop_back();size_t i=0;while(i<s.size()&&white(s[i]))++i;return s.substr(i);
}
inline bool validUtf8(std::string_view s) {
 for(size_t i=0;i<s.size();) {
  unsigned c=(unsigned char)s[i++];if(c<128)continue;
  int n;unsigned cp,min;
  if(c>=0xc2&&c<=0xdf){n=1;cp=c&31;min=128;}else if(c>=0xe0&&c<=0xef){n=2;cp=c&15;min=2048;}
  else if(c>=0xf0&&c<=0xf4){n=3;cp=c&7;min=65536;}else return false;
  while(n--){if(i==s.size())return false;c=(unsigned char)s[i++];if((c&192)!=128)return false;cp=(cp<<6)|(c&63);}
  if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;
 }return true;
}
inline void validateName(const std::string& name) {
 if(trim(name).empty()||name.size()>512||!validUtf8(name))throw std::runtime_error("Enter a name of up to 512 UTF-8 bytes.");
 for(unsigned char c:name)if(c<32||c==127)throw std::runtime_error("Names must contain one line of printable text.");
}
using Rows=std::vector<std::vector<std::string>>;
inline Rows parse(std::string input,char delimiter=',') {
 if(input.size()>4*1024*1024||!validUtf8(input))throw std::runtime_error("Use a UTF-8 file smaller than 4 MB.");
 if(input.compare(0,3,"\xef\xbb\xbf")==0)input.erase(0,3);
 if(!delimiter){
  Rows lines;size_t start=0;
  for(size_t i=0;i<input.size();++i)if(input[i]=='\n'||input[i]=='\r'){
   lines.push_back({input.substr(start,i-start)});if(lines.size()>10001)throw std::runtime_error("Too many names.");
   if(input[i]=='\r'&&i+1<input.size()&&input[i+1]=='\n')++i;start=i+1;
  }
  if(start<input.size())lines.push_back({input.substr(start)});return lines;
 }
 Rows rows;std::vector<std::string> row;std::string cell;bool quoted=false,closed=false,start=true;
 auto finishCell=[&]{row.push_back(cell);cell.clear();closed=false;start=true;if(row.size()>256)throw std::runtime_error("Too many columns.");};
 auto finishRow=[&]{finishCell();rows.push_back(row);row.clear();if(rows.size()>10001)throw std::runtime_error("Use at most 10,000 names plus a header.");};
 for(size_t i=0;i<input.size();++i) {
  char c=input[i];
  if(quoted){if(c=='"'){if(i+1<input.size()&&input[i+1]=='"'){cell+='"';++i;}else{quoted=false;closed=true;}}else cell+=c;continue;}
  if(c==delimiter&&delimiter){finishCell();continue;}
  if(c=='\n'||c=='\r'){if(c=='\r'&&i+1<input.size()&&input[i+1]=='\n')++i;finishRow();continue;}
  if(closed){if(c==' '||c=='\t')continue;throw std::runtime_error("Unexpected text after a CSV quote.");}
  if(c=='"'&&start){quoted=true;start=false;continue;}
  if(c=='"')throw std::runtime_error("Unexpected quote in a CSV field.");
  cell+=c;start=false;
 }
 if(quoted)throw std::runtime_error("Unclosed CSV quote.");
 if(!cell.empty()||!row.empty()||closed)finishRow();return rows;
}
inline std::vector<std::string> names(const Rows& rows,size_t column,bool header) {
 std::vector<std::string> out;
 for(size_t i=header?1:0;i<rows.size();++i){const auto& row=rows[i];
  bool blank=true;for(auto& c:row)if(!trim(c).empty())blank=false;if(blank)continue;
  if(column>=row.size())throw std::runtime_error("The selected column is missing in a record.");
  auto n=trim(row[column]);validateName(n);out.push_back(n);if(out.size()>10000)throw std::runtime_error("Use at most 10,000 names.");
 }
 if(out.empty())throw std::runtime_error("No names were found in the selected column.");return out;
}
inline std::string escape(std::string_view text) {
 std::string s;for(char c:text){if(c=='&')s+="&amp;";else if(c=='<')s+="&lt;";else if(c=='>')s+="&gt;";else if(c=='"')s+="&quot;";else s+=c;}return s;
}
}
