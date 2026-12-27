#include "../src/name_logo.h"
#include "../src/native_text_state.h"
#include "../src/batch.h"
#include "../src/artwork_state.h"
#include <cassert>
#include <iostream>
#include <functional>
#include <limits>

using namespace name_logo;
static bool near(double a,double b){return std::abs(a-b)<.0001;}
static void fails(const std::function<void()>& f){bool caught=false;try{f();}catch(const std::exception&){caught=true;}assert(caught);}
int main(){
 using State=BatchSequence::State;
 fails([]{BatchSequence empty(0);});
 BatchSequence batch(3);
 assert(batch.state()==State::Preparing&&!batch.finished()&&!batch.canRepeat());
 batch.ready();batch.started();
 assert(batch.state()==State::Running&&batch.current()==0);
 assert(batch.stopped()&&batch.current()==0&&batch.completed()==0&&!batch.finished());
 batch.ready();batch.started();
 assert(batch.finished()&&batch.current()==1&&batch.completed()==1);
 assert(!batch.finished()&&batch.state()==State::Preparing);
 batch.ready();
 assert(batch.repeatLast()&&batch.current()==0&&batch.repeating()&&batch.completed()==1);
 batch.ready();batch.started();
 assert(batch.stopped()&&batch.current()==0&&batch.repeating());
 batch.ready();batch.started();
 assert(batch.finished()&&batch.current()==1&&batch.completed()==1&&!batch.repeating());
 // The native counter may report a very short successful job before the UI
 // sees its Running state. Once armed, accept that count exactly once.
 batch.ready();
 assert(batch.finished()&&batch.current()==2&&batch.completed()==2);
 batch.ready();batch.started();
 assert(batch.finished()&&batch.state()==State::Finished&&batch.completed()==3);
 // Reconstructing paths between jobs can round the same vector extents
 // differently. Keep the batch armed for negligible drift and reject edits.
 ArtworkState expected;
 expected.name="Ana";expected.fontFamily="Example Script";
 expected.textTransform={1,0,0,1,145,100};
 expected.logo={{1,0,0,1,137,100},{137,96,6,8}};
 expected.guide=VectorState{{1,0,0,1,120,95},{120,95,60,10}};
 auto recomputed=expected;
 recomputed.textTransform[4]=std::nextafter(145.f,146.f);
 recomputed.logo.box.width+=.00025;
 recomputed.guide->box.y-=.0002;
 assert(artworkChange(expected,recomputed)==ArtworkChange::None);
 recomputed.name="María";
 assert(artworkChange(expected,recomputed)==ArtworkChange::Name);
 recomputed=expected;recomputed.textProperties[1]=1;
 assert(artworkChange(expected,recomputed)==ArtworkChange::Typography);
 recomputed=expected;recomputed.textTransform[4]+=.04f;
 assert(artworkChange(expected,recomputed)==ArtworkChange::TextPosition);
 recomputed=expected;recomputed.logo.box.width+=.04;
 assert(artworkChange(expected,recomputed)==ArtworkChange::Logo);
 recomputed=expected;recomputed.guide->transform[4]+=.04f;
 assert(artworkChange(expected,recomputed)==ArtworkChange::Guide);
 recomputed=expected;recomputed.textTransform[4]=std::nanf("");
 assert(artworkChange(expected,recomputed)==ArtworkChange::TextPosition);
 BatchSequence resumed(3,1);
 resumed.ready();
 assert(resumed.current()==1&&!resumed.canRepeat());
 assert(resumed.finished()&&resumed.current()==2);
 resumed.ready();
 assert(resumed.repeatLast()&&resumed.current()==1);
 assert(!batch.finished()&&batch.repeatLast()&&batch.current()==2);
 batch.ready();batch.started();
 assert(batch.finished()&&batch.state()==State::Finished&&batch.completed()==3);
 assert(contains({118,95,62,10},{120,96,60,8}));
 assert(!contains({118,95,62,10},{117,96,63,8}));
 // A normal editable text loaded with HasBackupPath must be accepted. The
 // stored outline is distinct from the actual text-on-a-path link.
 std::array<unsigned char,0x2a0> original{};
 auto write=[&](size_t offset,const auto& value){std::memcpy(original.data()+offset,&value,sizeof(value));};
 std::uintptr_t backup=0x12340;write(native_text::backupOffset,backup);original[native_text::useBackupOffset]=1;
 assert(native_text::support(original.data())==native_text::Support::Normal);
 auto clone=original;assert(native_text::detachBackup(clone.data())==reinterpret_cast<void*>(backup));
 assert(clone[native_text::useBackupOffset]==0&&native_text::read<void*>(clone.data(),native_text::backupOffset)==nullptr);
 assert(original[native_text::useBackupOffset]==1&&native_text::read<std::uintptr_t>(original.data(),native_text::backupOffset)==backup);
 std::uintptr_t path=0x56780;write(native_text::alongPathOffset,path);
 assert(native_text::support(original.data())==native_text::Support::AlongPath);
 path=0;write(native_text::alongPathOffset,path);int variable=2;write(native_text::modeOffset,variable);
 assert(native_text::support(original.data())==native_text::Support::Variable);
 variable=0;write(native_text::modeOffset,variable);assert(native_text::support(original.data())==native_text::Support::Normal);
 Bounds logo{142,96,6,8};
 for(bool yUp:{false,true})for(double length:{20.,40.,80.}){
  const Bounds text{150,98,length,8};
  auto p=plan(text,logo,179.34,2,102,0,yUp,55,true);
  assert(near(p.textBox.x+p.textBox.width,179.34));
  assert(near(p.textBox.x-(p.logoBox.x+p.logoBox.width),2));
  assert(near(p.textBox.height,8)&&near(p.logoBox.width,6)&&near(p.logoBox.height,8));
  assert(near(p.textBox.width,std::min(length,55.)));
  assert(near(150*p.xScale+p.text.x,p.textBox.x));
  assert(near((150+length)*p.xScale+p.text.x,179.34));
  assert(near(p.logoBox.y,98));
  for(double offset:{-2.4,0.,1.3}){
   const Bounds shortLogo{142,92,6,4};
   auto shifted=plan(text,shortLogo,179.34,2,102,offset,yUp,55,true);
   auto otherName=plan({150,96,length,12},shortLogo,179.34,2,102,offset,yUp,55,true);
   assert(near(shifted.logoBox.y,100+(yUp?offset:-offset)));
   assert(near(shifted.logoBox.y,otherName.logoBox.y)&&near(shortLogo.y+shifted.logo.y,shifted.logoBox.y));
   assert(near(shifted.logoBox.x,p.logoBox.x)&&near(shifted.logoBox.height,shortLogo.height));
   assert(near(shifted.text.x,p.text.x)&&near(shifted.text.y,p.text.y)&&near(shifted.xScale,p.xScale));
  }
  for(double logoY:{93.527,100.,105.115}){
   const Bounds placedLogo{142,logoY,6,4};
   const double textCenterY=text.y+text.height/2;
   const double imported=logoOffsetFromCanvas(placedLogo,textCenterY,yUp);
   const double delta=logoY+placedLogo.height/2-textCenterY;
   assert(near(imported,yUp?delta:-delta));
   auto fromCanvas=plan(text,placedLogo,179.34,2,textCenterY,imported,yUp,55,true);
   auto nextName=plan({150,96,30,12},placedLogo,179.34,2,textCenterY,imported,yUp,55,true);
   assert(near(fromCanvas.logoBox.y,logoY)&&near(fromCanvas.logo.y,0));
   assert(near(nextName.logoBox.y,logoY)&&near(nextName.logo.y,0));
  }
 }
 fails([&]{plan({0,0,80,8},logo,179,2,100,0,false,55,false);});
 fails([&]{plan({0,0,20,8},logo,179,-2,100,0,false,55,true);});
 fails([&]{plan({0,0,20,0},logo,179,2,100,0,false,55,true);});
 fails([&]{plan({0,0,20,8},logo,179,2,100,std::numeric_limits<double>::infinity(),false,55,true);});
 Matrix parent{0,2,-3,0,120,80},world{1,0,0,1,150,100};
 auto inv=inverse(parent),local=multiply(inv,world),restored=multiply(parent,local);
 for(size_t i=0;i<6;++i)assert(near(restored[i],world[i]));
 auto delta=vector(inv,{20,-7}),again=vector(parent,delta);assert(near(again.x,20)&&near(again.y,-7));
 fails([]{inverse({0,0,0,0,0,0});});
 auto list=names(parse("\xef\xbb\xbfname,id\r\n\"Ana, María\",1\r\n\"Jo\"\"se\",2\r\n\r\n"),0,true);
 assert(list.size()==2&&list[0]=="Ana, María"&&list[1]=="Jo\"se");
 assert(names(parse("id;name\n1;Ángel\n2;Mónica\n",';'),1,true).at(1)=="Mónica");
 assert(names(parse("Ana, María\n Pedro \n",0),0,false).at(0)=="Ana, María");
 assert(names(parse("Ana\nPedro",0),0,false).at(1)=="Pedro");
 assert(names(parse("Ana \"María\"\r\nPedro",0),0,false).at(0)=="Ana \"María\"");
 fails([]{parse("\"unclosed");});fails([]{parse("\"Ana\"x,2");});fails([]{parse("A\"na,2");});
 fails([]{names(parse("id,name\n1,Ana\n2\n"),1,true);});
 fails([]{names(parse("name\n\"Ana\nMaría\"\n"),0,true);});
 fails([]{Rows rows(10001,{"Ana"});names(rows,0,false);});
 fails([]{names(parse("name\n",0),0,true);});
 fails([]{validateName(std::string(513,'x'));});fails([]{validateName(" \t ");});
 fails([]{parse(std::string("\xc0\xaf",2));});fails([]{parse(std::string("\xed\xa0\x80",3));});
 assert(validUtf8("Ángel 🦋"));assert(!validUtf8(std::string("\xf0\x9f",2)));
 assert(escape("<&\"")=="&lt;&amp;&quot;");
 std::cout<<"Name + Logo text detection, layout, CSV, frame fit and batch sequencing tests passed\n";
}
