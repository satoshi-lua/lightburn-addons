#pragma once
#include <cstdint>
#include <optional>

namespace rotary_settle {

inline constexpr int defaultDelayMs=500;
inline constexpr int maxDelayMs=5000;

enum class Decision { Advance, Hold, AcknowledgePause, Abort };

class Wait {
 int delayMs=0;
 bool cancelled=false;
 std::optional<uint64_t> idleSince;
public:
 bool tracking() const {return delayMs>0;}
 void moved(int delay) {
  delayMs=delay;
  cancelled=false;
  idleSince.reset();
 }
 Decision beforeMark(uint64_t now,bool valid,bool stop,bool idle,bool pauseRequested,bool paused) {
  if(!tracking())return Decision::Advance;
  if(!valid||cancelled) {
   cancelled=true;
   return Decision::Abort;
  }
  if(stop) {
   moved(0);
   return Decision::Advance;
  }
  if(!idle||paused||pauseRequested) {
   idleSince.reset();
   return pauseRequested?Decision::AcknowledgePause:Decision::Hold;
  }
  if(!idleSince)idleSince=now;
  if(now-*idleSince<static_cast<uint64_t>(delayMs))return Decision::Hold;
  moved(0);
  return Decision::Advance;
 }
};

}
