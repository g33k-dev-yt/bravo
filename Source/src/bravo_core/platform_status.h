#pragma once
#include <string>

namespace bravo {

// B28: truthful device status for the launcher header.
//   battery: only when the system actually reports a battery (R36S sysfs
//            capacity file, Windows battery API). Desktops leave it -1 and
//            hasBattery false - no invented percentages.
//   clock:   wall-clock time from the operating system ("HH:MM").
struct DeviceStatus {
  bool hasBattery = false;
  int batteryPercent = -1;
  bool hasClock = false;
  std::string clock;
};

// Reads a sysfs-style capacity file ("87\n"). True only when the file exists
// and contains an integer 0..100. Used directly by tests.
bool readBatteryCapacityFile(const std::string& path, int& percentOut);

// Probes the device. batteryRoot defaults to /sys/class/power_supply on Linux;
// on Windows the system power status API is used. Never throws.
DeviceStatus readDeviceStatus(const std::string& batteryRoot = "/sys/class/power_supply");

// "BAT 87%" or "BAT --" when no percentage is available.
std::string formatBatteryLabel(const DeviceStatus& st);

} // namespace bravo
