#include "../src/vessel_viewer.h"
#include <cassert>
#include <iostream>
int main() {
 dtw::Parameters p{87,0,73,0,143,0,20};
 std::vector<dtw::PreviewPath> paths{{{0,-20,0},{1,20,0},{1,20,100},{1,-20,100},{1,-20,0}}};
 auto original=dtw::previewSvg(p,true,40,paths,700,540,true,true,false,1,"mm",{});
 auto warped=dtw::previewSvg(p,true,40,paths,700,540,false,true,false,1,"mm",{});
 assert(original!=warped);
 auto artwork=[](const std::string& svg){auto start=svg.find("<path d='",svg.find("stroke-linejoin='round'>"));assert(start!=std::string::npos);return svg.substr(start,svg.find("/>",start)-start);};
 p.strength=0;
 auto zero=dtw::previewSvg(p,true,40,paths,700,540,false,true,false,1,"mm",{});
 assert(artwork(zero)==artwork(original));
 p.strength=.5;
 auto half=dtw::previewSvg(p,true,40,paths,700,540,false,true,false,1,"mm",{});
 assert(artwork(half)!=artwork(original)&&artwork(half)!=artwork(warped));
 p.strength=1;
 assert(warped.find("<rect width='700' height='540' fill='#ffffff'/>")!=std::string::npos);
 assert(warped.find("87 mm")!=std::string::npos&&warped.find("73 mm")!=std::string::npos);
 assert(warped.find("Tramo cónico")!=std::string::npos);
 auto inch=dtw::previewSvg(p,true,40,paths,700,540,false,true,true,1/25.4,"in",{});
 assert(inch.find("Tapered section")!=std::string::npos&&inch.find("in")!=std::string::npos);
 dtw::Parameters dual{80,60,70,20,108,.49,4};
 auto zoned=dtw::previewSvg(dual,false,40,paths,700,540,false,true,false,1,"mm",{});
 assert(zoned.find("Transición")!=std::string::npos&&zoned.find("28 mm")!=std::string::npos);
 auto dualOriginal=dtw::previewSvg(dual,false,40,paths,700,540,true,true,false,1,"mm",{});
 dual.strength=.5;
 auto dualHalf=dtw::previewSvg(dual,false,40,paths,700,540,false,true,false,1,"mm",{});
 assert(artwork(dualHalf)!=artwork(zoned)&&artwork(dualHalf)!=artwork(dualOriginal));
 dual.strength=0.;
 auto dualZero=dtw::previewSvg(dual,false,40,paths,700,540,false,true,false,1,"mm",{});
 assert(artwork(dualZero)==artwork(dualOriginal));
 const auto settings=dtw::vesselPreviewParameters(dual,true);
 assert(settings.find("compensate:true,top:80,bottom:70,height:108,upper:60,lower:20")!=std::string::npos);
 assert(settings.find(",offset:4,strength:0,pair:false}")!=std::string::npos);
 const std::vector<dtw::VesselPathStyle> styles{{2,true,false}};
 for(bool single:{true,false}) {
  std::ostringstream page;
  dtw::writeVesselPreviewPage(page,"<!-- VESSEL_VIEWER_SCRIPTS -->","","",single?p:dual,single,false,false,paths,styles);
  assert(page.str().find("{compensate:false,")!=std::string::npos);
  assert(page.str().find("pointStride:3,paths:[{layer:2,fill:true,stroke:false,points:[0,-20,0,1,20,0,")!=std::string::npos);
  assert(page.str().find("taperWarpPreview.scene=\"mist\";")!=std::string::npos);
  assert(page.str().find("taperWarpPreview.vignette=true;")!=std::string::npos);
  std::ostringstream studio;
  dtw::writeVesselPreviewPage(studio,"<!-- VESSEL_VIEWER_SCRIPTS -->","","",single?p:dual,single,false,false,paths,styles,
                              "#123456",true,single?"graphite":"invalid scene",false);
  assert(studio.str().find(single?"taperWarpPreview.scene=\"graphite\";":"taperWarpPreview.scene=\"mist\";")!=std::string::npos);
  assert(studio.str().find("taperWarpPreview.vignette=false;")!=std::string::npos);
  std::ostringstream compensated;
  dtw::writeVesselPreview(compensated,single?p:dual,single,true,true,paths,{{3,false,true}});
  assert(compensated.str().find("{compensate:true,")!=std::string::npos);
  assert(compensated.str().find("{layer:3,fill:false,stroke:true,points:")!=std::string::npos);
 }
 const std::vector<dtw::PreviewPath> twoDesigns{
  {{0,-80,12},{1,-45,35}}, {}, {{0,27,190},{1,46,202}}, {{0,25,195},{1,53,208}}
 };
 const auto faces=dtw::splitVesselDesigns(twoDesigns,2);
 assert(faces);
 assert((*faces)[0].start==0&&(*faces)[0].end==1&&(*faces)[0].center==-62.5&&(*faces)[0].height==23);
 assert((*faces)[1].start==1&&(*faces)[1].end==3&&(*faces)[1].top==190&&(*faces)[1].width==28&&(*faces)[1].height==18);
 assert(!dtw::splitVesselDesigns({twoDesigns[0],{}},1));
 std::ostringstream pairPage;
 dtw::writeVesselPreviewPage(pairPage,"<!-- VESSEL_VIEWER_SCRIPTS -->","","",p,true,true,false,twoDesigns,
                            std::vector<dtw::VesselPathStyle>(4),"#123456",true,"gallery",true,faces,true,1/25.4);
 assert(pairPage.str().find("taperWarpPreview.pair=true;")!=std::string::npos);
 assert(pairPage.str().find("designs=[{start:0,end:1,center:-62.5,top:12,width:35,height:23},{start:1,end:3,center:39,top:190,width:28,height:18}]")!=std::string::npos);
 std::cout<<"PASS: preview profiles, original comparison, dimensions and units\n";
}
