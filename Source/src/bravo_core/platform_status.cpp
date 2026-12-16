#include "platform_status.h"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <filesystem>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace bravo {

bool readBatteryCapacityFile(const std::string& path, int& percentOut) {
  std::ifstream f(std::filesystem::u8path(path));
  if (!f) return false;
  int v = -1;
  if (!(f >> v)) return false;
  if (v < 0 || v > 100) return false;
  percentOut = v;
  return true;
}

DeviceStatus readDeviceStatus(const std::string& batteryRoot) {
  DeviceStatus st;
  // Clock: always system-provided.
  {
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
#if defined(_WIN32)
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    st.clock = buf;
    st.hasClock = true;
  }
#if defined(_WIN32)
  (void)batteryRoot;
  SYSTEM_POWER_STATUS ps{};
  if (GetSystemPowerStatus(&ps)) {
    // 128 = no system battery; 255 = unknown.
    if (ps.BatteryFlag != 128 && ps.BatteryFlag != 255 && ps.BatteryLifePercent <= 100) {
      st.hasBattery = true;
      st.batteryPercent = static_cast<int>(ps.BatteryLifePercent);
    }
  }
#else
  const char* names[] = {"BAT0", "BAT1", "battery", "BAT2"};
  for (const char* name : names) {
    int pct = -1;
    if (readBatteryCapacityFile(batteryRoot + "/" + name + "/capacity", pct)) {
      st.hasBattery = true;
      st.batteryPercent = pct;
      break;
    }
  }
#endif
  return st;
}

std::string formatBatteryLabel(const DeviceStatus& st) {
  if (!st.hasBattery) return {};
  char buf[16];
  if (st.batteryPercent >= 0 && st.batteryPercent <= 100)
    std::snprintf(buf, sizeof(buf), "BAT %d%%", st.batteryPercent);
  else
    std::snprintf(buf, sizeof(buf), "BAT --");
  return buf;
}

} // namespace bravo
