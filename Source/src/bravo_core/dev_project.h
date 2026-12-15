#pragma once
#include "package.h"
#include <string>
#include <vector>

namespace bravo {

// Development mode: running a BravoGE project folder directly, without
// exporting a .brv package first (docs/06_PLAN_ROZWOJU.md, Etap 5).
//
// BravoGE writes bravo.project.json (format "bravoge-project", version 1).
// Bravo reads the same manifest and keeps the rest of the runtime unchanged:
// a dev project is turned into the same in-memory GamePackage that a .brv
// package would produce, so the script, the GameAPI and the screen do not know
// where the game came from.
struct DevProject {
  std::string root;        // project folder (absolute, normalised)
  std::string name;        // display name ("name")
  std::string slug;        // save-slot id ("slug", falls back to name)
  std::string entry;       // EasyScript file ("entry", default src/main.es)
  std::string palette;     // "assets.palette", default assets/palette.json
  std::string spritesDir;  // "assets.sprites_dir", default assets/sprites
};

enum class GameKind {
  Package,     // a .brv package
  DevProject,  // a BravoGE project folder (or a script inside one)
  LooseScript, // a plain .es file with no project around it
};

// What the runtime needs to start a game, whatever its source.
struct GameSource {
  GameKind kind = GameKind::LooseScript;
  GamePackage pkg;    // id, title, entryPath, entrySource, palette, assets, instrLimit
  DevProject project; // filled when kind == DevProject
  std::vector<std::string> notes;    // info lines for stdout (no "Bravo: " prefix)
  std::vector<std::string> warnings; // non-fatal problems for stderr (no prefix)
};

// Validates bravo.project.json text. Rejects another "format", a future
// "format_version", a missing "name" and any entry / palette / sprite path
// that could leave the project folder.
bool parseProjectManifest(const std::string& text, DevProject& out, std::string& errorOut);

// Walks up from a script file (its folder, then the parent folders) to the
// nearest folder that holds bravo.project.json. Returns an empty string when
// there is none. This is what makes `bravo <project>/src/main.es` pick up the
// project palette, assets and save slot without any extra flag.
std::string findProjectRoot(const std::string& scriptPath);

// Loads whatever `path` points at:
//   <folder>      a BravoGE project folder (needs bravo.project.json inside)
//   <script.es>   a script inside a project (project assets and dev saves are
//                 used) or a loose script (default palette, its own save slot)
// Fills `out` and returns true, or returns false and sets errorOut.
bool loadDevGame(const std::string& path, GameSource& out, std::string& errorOut);

// Stable 32-bit FNV-1a hash, 8 lowercase hex digits. Gives each loose script
// its own save slot without depending on the compiler's std::hash.
std::string shortHash(const std::string& text);

// Save slot id for a dev project ("dev.<slug>") or a loose script
// ("dev.loose-<stem>-<hash>"). Saved under bravo_saves/<id>/saves.txt, so a
// development run never touches the saves of an exported .brv game.
std::string devSaveId(const std::string& slugOrEmpty, const std::string& looseScriptPath);

} // namespace bravo
