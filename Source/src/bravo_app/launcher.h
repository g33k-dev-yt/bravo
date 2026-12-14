#pragma once
#include <string>

namespace bravo {

// LaunchBox-like library UI (PC + R36S). Returns the chosen .brv path or an
// empty string when the user quits.
std::string showLauncher();

// Launcher <-> game loop: menu, play, back to menu.
int runLauncherLoop();

} // namespace bravo
