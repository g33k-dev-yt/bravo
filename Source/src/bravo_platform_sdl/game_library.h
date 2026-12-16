#pragma once
#include "library.h"
#include <string>
#include <vector>

namespace bravo {

// Scan a folder for *.brv packages, validate each manifest and collect
// cover art (assets/cover.png). Enumeration order: by title, case-insensitive.
// Broken packages are reported in warnings but do not stop the scan.
bool scanGameFolder(const std::string& folder, std::vector<LibraryEntry>& out,
                    std::vector<std::string>& warnings);

// Default library folder: "<exe>/games", else "games" in cwd, else cwd.
std::string defaultGamesFolder();

// Directory of the executable with a trailing separator ("" if unknown).
std::string appBasePath();

// Launcher state file: <dataDir>/launcher_state.json
std::string defaultLauncherStatePath();

// Optional keyboard mapping file (B5): bravo_data/input.json. Missing file =
// the built-in defaults; a malformed file is reported and defaults are used.
std::string defaultInputMapPath();

} // namespace bravo
