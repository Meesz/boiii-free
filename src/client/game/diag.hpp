#pragma once

// TEMPORARY Wine startup diagnostics. Remove before upstreaming.
//
// Writes to %APPDATA%/boiii/wine-diag.log AND ./wine-diag.log (game dir).
// Uses stdio with an explicit flush per line so that a hard exit, a hang or a
// __fastfail cannot lose the tail of the log, and so that a failure to open
// one destination still leaves the other.

#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>

#include <game/game.hpp>

namespace diag {
inline void log(const std::string &msg) {
  static std::mutex mtx;
  const std::lock_guard<std::mutex> lock(mtx);

  static FILE *appdata_file = [] () -> FILE * {
    try {
      const auto path = (game::get_appdata_path() / "wine-diag.log").string();
      return fopen(path.c_str(), "a");
    } catch (...) {
      return nullptr;
    }
  }();

  static FILE *cwd_file = fopen("wine-diag.log", "a");

  for (FILE *f : {appdata_file, cwd_file}) {
    if (f) {
      fputs(msg.c_str(), f);
      fputc('\n', f);
      fflush(f);
    }
  }
}

/// Rate limiter for hot paths: true for the first `max` calls.
inline bool budget(std::atomic_int &counter, const int max) {
  return counter.fetch_add(1, std::memory_order_relaxed) < max;
}

inline std::string hex(const void *p) {
  char buf[32];
  snprintf(buf, sizeof(buf), "0x%llx",
           static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(p)));
  return buf;
}
} // namespace diag
