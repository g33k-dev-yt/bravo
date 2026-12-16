#include "startup_timer.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace bravo {

void StartupTimer::mark(const std::string& name) {
  marks.emplace_back(name, totalMs());
}

double StartupTimer::totalMs() const {
  return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

std::string StartupTimer::report() const {
  std::string out;
  char buf[64];
  for (const auto& [name, ms] : marks) {
    if (!out.empty()) out += " | ";
    out += name;
    std::snprintf(buf, sizeof(buf), " %.1f ms", ms);
    out += buf;
  }
  if (!out.empty()) out += " | ";
  std::snprintf(buf, sizeof(buf), "total %.1f ms", totalMs());
  out += buf;
  return out;
}

bool startupTimingEnabled() {
  const char* v = std::getenv("BRAVO_TIMING");
  if (!v || !*v) return false;
  return !(v[0] == '0' && v[1] == '\0');
}

void printStartupTiming(const std::string& scope, const StartupTimer& timer) {
  if (!startupTimingEnabled()) return;
  std::cout << "Bravo: start " << scope << ": " << timer.report() << "\n";
  std::cout.flush();
}

} // namespace bravo
