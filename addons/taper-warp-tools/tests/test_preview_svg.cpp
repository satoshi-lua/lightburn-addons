#include "../src/preview_svg.h"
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
 std::cout<<"PASS: preview profiles, original comparison, dimensions and units\n";
}
