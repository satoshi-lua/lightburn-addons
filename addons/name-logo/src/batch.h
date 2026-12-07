#pragma once
#include <cstddef>
#include <stdexcept>
#include "name_logo.h"

namespace name_logo {
inline bool contains(Bounds area,Bounds item) {
 constexpr double tolerance=.001;
 return item.x>=area.x-tolerance&&item.y>=area.y-tolerance&&
  item.x+item.width<=area.x+area.width+tolerance&&item.y+item.height<=area.y+area.height+tolerance;
}

// Index of the next regular record is independent of a requested reprint.
// Every completion is consumed once, and only after a record has been armed.
class BatchSequence {
 std::size_t total_, begin_, next_, current_;
 bool armed_=false, repeating_=false;
public:
 enum class State {Preparing,Ready,Running,Finished};
private:
 State state_=State::Preparing;
public:
 explicit BatchSequence(std::size_t total,std::size_t first=0):total_(total),begin_(first),next_(first),current_(first) {
  if(first>=total)throw std::invalid_argument("Select a record in the name list.");
 }
 State state() const {return state_;}
 std::size_t current() const {return current_;}
 std::size_t completed() const {return next_-begin_;}
 std::size_t total() const {return total_;}
 bool repeating() const {return repeating_;}
 bool canRepeat() const {return !repeating_&&next_>begin_&&(state_==State::Ready||state_==State::Finished);}
 void ready() {
  if(state_!=State::Preparing)return;
  state_=State::Ready;
  armed_=true;
 }
 void started() {if(state_==State::Ready)state_=State::Running;}
 bool stopped() {
  if(state_!=State::Running)return false;
  state_=State::Preparing;
  armed_=false;
  return true;
 }
 bool finished() {
  if(!armed_||(state_!=State::Running&&state_!=State::Ready))return false;
  armed_=false;
  if(!repeating_)++next_;
  repeating_=false;
  if(next_==total_)state_=State::Finished;
  else {current_=next_;state_=State::Preparing;}
  return true;
 }
 bool repeatLast() {
  if(!canRepeat())return false;
  current_=next_-1;
  repeating_=true;
  armed_=false;
  state_=State::Preparing;
  return true;
 }
};
}
