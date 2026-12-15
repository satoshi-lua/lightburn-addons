#pragma once
#include "preview_svg.h"
#include <ostream>
#include <string_view>

namespace dtw {
inline constexpr std::string_view defaultVesselColor = "#0c0d0d";

inline bool validVesselColor(std::string_view color) {
 if(color.size()!=7||color.front()!='#')return false;
 return color.substr(1).find_first_not_of("0123456789abcdefABCDEF")==std::string_view::npos;
}

inline bool validStudioScene(std::string_view scene) {
 return scene=="mist"||scene=="gallery"||scene=="graphite";
}

struct VesselPathStyle {
 int layer = 0;
 bool fill = false;
 bool stroke = true;
};

inline std::string vesselPreviewParameters(const Parameters& p, bool compensate) {
 std::ostringstream out;
 out.imbue(std::locale::classic());
 out << std::setprecision(17)
     << "{compensate:" << (compensate ? "true" : "false")
     << ",top:" << p.top << ",bottom:" << p.bottom << ",height:" << p.height
     << ",upper:" << p.upper << ",lower:" << p.lower << ",curve:" << p.curve
     << ",offset:" << p.offset << ",strength:" << p.strength << '}';
 return out.str();
}

inline void writeVesselPreview(std::ostream& out, const Parameters& p, bool single,
                               bool english, bool compensate, const std::vector<PreviewPath>& paths,
                               const std::vector<VesselPathStyle>& styles) {
 if (styles.size() != paths.size()) throw std::runtime_error("Invalid artwork layer data for 3D preview.");
 out.imbue(std::locale::classic());
 out << std::setprecision(9);
 out << "window.taperWarpPreview={single:" << (single ? "true" : "false")
     << ",english:" << (english ? "true" : "false")
     << ",...(" << vesselPreviewParameters(p,compensate) << "),pointStride:3,paths:[";
 bool firstPath = true;
 for (size_t i = 0; i < paths.size(); ++i) {
  const auto& path = paths[i];
  if (path.empty()) continue;
  if (!firstPath) out << ',';
  firstPath = false;
  const auto& style = styles[i];
  out << "{layer:" << style.layer << ",fill:" << (style.fill ? "true" : "false")
      << ",stroke:" << (style.stroke ? "true" : "false") << ",points:[";
  bool firstPoint = true;
  for (const auto& point : path) {
   if (!std::isfinite(point.x) || !std::isfinite(point.y))
    throw std::runtime_error("Invalid vector coordinates for 3D preview.");
   if (!firstPoint) out << ',';
   firstPoint = false;
   out << point.kind << ',' << point.x << ',' << point.y;
  }
  out << "]}";
 }
 out << "]};";
}

inline void writeVesselPreviewPage(std::ostream& out, std::string_view page, std::string_view renderer,
                                   std::string_view models, const Parameters& p, bool single, bool english, bool compensate,
                                   const std::vector<PreviewPath>& paths, const std::vector<VesselPathStyle>& styles,
                                   std::string_view color=defaultVesselColor, bool exportAvailable=false,
                                   std::string_view scene="mist", bool vignette=true) {
 constexpr std::string_view marker = "<!-- VESSEL_VIEWER_SCRIPTS -->";
 const auto insertAt = page.find(marker);
 if (insertAt == std::string_view::npos) throw std::runtime_error("The 3D viewer page is incomplete.");
 out << page.substr(0, insertAt) << "<script>\n";
 writeVesselPreview(out, p, single, english, compensate, paths, styles);
 out << "\nwindow.taperWarpPreview.color=\"" << (validVesselColor(color)?color:defaultVesselColor) << "\";"
     << "\nwindow.taperWarpPreview.exportAvailable=" << (exportAvailable?"true":"false") << ';'
     << "\nwindow.taperWarpPreview.scene=\"" << (validStudioScene(scene)?scene:"mist") << "\";"
     << "\nwindow.taperWarpPreview.vignette=" << (vignette?"true":"false") << ';';
 out << "\n</script>\n<script>\n" << models << "\n" << renderer << "\n</script>\n"
     << page.substr(insertAt + marker.size());
}
}
