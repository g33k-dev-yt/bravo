#pragma once
#include <chrono>
#include <string>
#include <vector>

namespace bravo {

// Startup timing (B6). Milestones are recorded relative to construction and a
// single report line is printed when BRAVO_TIMING is set (any value except
// "" and "0"). Nothing is printed or stored otherwise.
struct StartupTimer {
  using Clock = std::chrono::steady_clock;
  Clock::time_point start = Clock::now();
  std::vector<std::pair<std::string, double>> marks;

  // Records "name @ total ms".
  void mark(const std::string& name);
  double totalMs() const;
  // "name 1.2 ms | name2 4.5 ms | total 4.5 ms"
  std::string report() const;
};

bool startupTimingEnabled();
// Prints "Bravo: start <scope>: <report>" to stdout when timing is enabled.
void printStartupTiming(const std::string& scope, const StartupTimer& timer);

} // namespace bravo
