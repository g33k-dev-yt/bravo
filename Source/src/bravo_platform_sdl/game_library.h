#pragma once
#include "library.h"
#include <string>
#include <vector>

namespace bravo {

// Scan a folder for *.brv packages, lightly validate each manifest and collect
// cover art (assets/cover.png). Enumeration order: by title, case-insensitive,
// broken packages last. Broken packages stay in the list with broken=true and
// the reason in error (B18); they are also reported in warnings. File names are
// UTF-8 (B37); case-only collisions are reported in warnings (B38).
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

// Import: user-writable library folder. On Windows %LOCALAPPDATA%\\Bravo\\games
// (the installer puts bravo.exe under Program Files, where games cannot be
// copied without admin rights), elsewhere bravo_data/games. Created on demand.
std::string userGamesFolder();

// Folder that receives imported .brv files: <exe>/games or ./games when that
// folder exists and is writable, otherwise userGamesFolder().
std::string importGamesFolder();

// Validates a .brv package lightly (B18 inspect) and copies it into the
// library. An existing file with the same name is replaced only when it is a
// different package (same bytes = already imported, reported as ok). Saves are
// stored by manifest id, so replacing a package keeps them. On failure err
// explains why and outPath is untouched.
bool importBrvFile(const std::string& srcPath, std::string& outPath, std::string& err);

// Lists *.brv files under root (up to maxDepth folder levels) that are not in
// the library folders and are valid packages - what the launcher's import key
// offers to copy. Returns the number of candidates.
int findBrvCandidates(const std::string& root, std::vector<std::string>& out, int maxDepth = 3);

// Same as importBrvFile but copies into an explicit folder (used by tests and
// by callers that want to pick the target library).
bool importBrvFileTo(const std::string& srcPath, const std::string& folder,
                     std::string& outPath, std::string& err);

// Searches root (up to maxDepth folder levels) for *.brv files outside the
// library folders and imports every valid one. Returns how many were copied;
// imported receives their target paths, skipped the files that were already
// in the library or failed validation (with a reason).
int importBrvFromFolder(const std::string& root, std::vector<std::string>& imported,
                        std::vector<std::string>& skipped, int maxDepth = 4);

} // namespace bravo
