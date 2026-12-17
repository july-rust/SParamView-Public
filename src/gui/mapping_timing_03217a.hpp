#pragma once
// Opt-in, GUI-thread-only diagnostic. Buffer timestamps outside timed-region I/O.
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <map>
#include <string>
namespace mapping03217a {
inline std::int64_t now() {
  return std::chrono::duration_cast<std::chrono::nanoseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count();
}
struct Entry { const char *name; std::int64_t begin, end; };
struct Trace {
  std::size_t used=0, dropped=0;
  std::array<Entry,16384> entries{};
};
inline thread_local std::unique_ptr<Trace> trace;
inline thread_local std::map<std::string,std::size_t> lastCounts;
inline thread_local std::size_t lastDropped=0;
inline std::size_t lastCount(const char *name) {
  const auto it=lastCounts.find(name);
  return it==lastCounts.end()?0:it->second;
}
inline void begin() { trace=std::make_unique<Trace>(); }
inline void record(const char *name,std::int64_t start,std::int64_t end) {
  if (!trace) return;
  if (trace->used<trace->entries.size()) trace->entries[trace->used++]={name,start,end};
  else ++trace->dropped;
}
struct Scope {
  const char *name;
  std::int64_t start;
  explicit Scope(const char *label):name(label),start(trace?now():0) {}
  Scope(const Scope&)=delete;
  Scope& operator=(const Scope&)=delete;
  void finish() { if(start) { record(name,start,now()); start=0; } }
  ~Scope() { finish(); }
};
inline void end(const std::string &stage) {
  if (!trace) return;
  lastCounts.clear();
  lastDropped=trace->dropped;
  std::cerr<<"032_17A_TRACE stage="<<stage<<" entries="<<trace->used<<" dropped="<<trace->dropped<<'\n';
  for(std::size_t i=0;i<trace->used;++i) {
    const auto &e=trace->entries[i];
    ++lastCounts[e.name];
    std::cerr<<"032_17A_SPAN stage="<<stage<<" name="<<e.name
      <<" begin_ns="<<e.begin<<" end_ns="<<e.end<<" duration_ms="<<(e.end-e.begin)/1e6<<'\n';
  }
  trace.reset();
}
} // namespace mapping03217a
