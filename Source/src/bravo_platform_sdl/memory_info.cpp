#include "memory_info.h"
#include <cstdio>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#else
#include <fstream>
#include <unistd.h>
#endif

namespace bravo {

std::size_t processMemoryBytes() {
#if defined(_WIN32)
  PROCESS_MEMORY_COUNTERS_EX pmc{};
  if (GetProcessMemoryInfo(GetCurrentProcess(),
                           reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc),
                           sizeof(pmc))) {
    return static_cast<std::size_t>(pmc.WorkingSetSize);
  }
  return 0;
#else
  std::ifstream f("/proc/self/statm");
  long long sizePages = 0, residentPages = 0;
  if (!(f >> sizePages >> residentPages)) return 0;
  (void)sizePages;
  const long pageSize = sysconf(_SC_PAGESIZE);
  if (pageSize <= 0) return 0;
  return static_cast<std::size_t>(residentPages) * static_cast<std::size_t>(pageSize);
#endif
}

std::string formatMemoryBytes(std::size_t bytes) {
  char buf[48];
  if (bytes >= 1024u * 1024u) {
    std::snprintf(buf, sizeof(buf), "%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
  } else if (bytes >= 1024u) {
    std::snprintf(buf, sizeof(buf), "%.1f KB", static_cast<double>(bytes) / 1024.0);
  } else {
    std::snprintf(buf, sizeof(buf), "%zu B", bytes);
  }
  return buf;
}

} // namespace bravo
