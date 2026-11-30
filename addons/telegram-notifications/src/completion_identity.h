#pragma once
#include "telegram_core.h"
#include <array>
#include <deque>
#include <optional>

namespace telegram {
struct OperationIdentity {
 std::uintptr_t protocol=0,worker=0;
 std::array<int64_t,2> started{};
 bool operator==(const OperationIdentity& other)const{return protocol==other.protocol&&worker==other.worker&&started==other.started;}
};
// Native finish events are announcements, not unique operation identifiers.
// Helpers and the controller may announce the same completed execution.
// Keep a bounded history of actual start tokens, never wall-clock seconds.
class CompletionHistory {
 std::deque<OperationIdentity> seen;
public:
 bool accept(const std::optional<OperationIdentity>& identity) {
  // Unknown controllers keep the original behavior instead of losing jobs.
  if(!identity)return true;
  if(std::find(seen.begin(),seen.end(),*identity)!=seen.end())return false;
  seen.push_back(*identity);if(seen.size()>64)seen.pop_front();return true;
 }
};
// Verified only for the exact 2.2.01 hash. The timer is started in the worker's
// BeginExecution and remains readable after the public GetJobTime becomes -1.
// The reader is injected so regression tests require no host memory or Qt.
template<class Reader>
std::optional<OperationIdentity> completionIdentity(std::uintptr_t imageBase,std::string_view hash,Reader read) {
 if(!supportsCompletion(hash))return std::nullopt;
 std::uintptr_t protocol=0,vtable=0;
 if(!read(imageBase+0x1f74490,&protocol,sizeof(protocol))||!protocol||!read(protocol,&vtable,sizeof(vtable)))return std::nullopt;
 struct Layout {std::uintptr_t vtable;size_t worker,timer;};
 constexpr Layout layouts[]={{0x13481f8,0x68,0x210},{0x1345278,0x68,0x2e0},{0x133f918,0x258,0x90}};
 for(const auto& layout:layouts)if(vtable==imageBase+layout.vtable) {
  OperationIdentity identity;identity.protocol=protocol;
  if(!read(protocol+layout.worker,&identity.worker,sizeof(identity.worker))||!identity.worker)return std::nullopt;
  std::array<int64_t,2> verify{};
  if(!read(identity.worker+layout.timer,identity.started.data(),sizeof(identity.started))||
     !read(identity.worker+layout.timer,verify.data(),sizeof(verify))||identity.started!=verify||identity.started[0]<=0)return std::nullopt;
  return identity;
 }
 return std::nullopt;
}
}
