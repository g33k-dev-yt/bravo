#pragma once
#include <string>

namespace bravo {

// LaunchBox-like library UI (PC + R36S). Returns the chosen .brv path or an
// empty string when the user quits. `startupToast` (optional) is shown as the
// transient message, e.g. "game stopped with error code N" after a crash (B14).
std::string showLauncher(const std::string& startupToast = {});

// Launcher <-> game loop: menu, play, back to menu.
int runLauncherLoop();

} // namespace bravo
