#pragma once
#include "json.h"
#include "palette.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace bravo {

// B25: packages whose file or unpacked content exceeds 2 MiB (2048 KB) get a
// non-blocking warning naming the largest members. Documented in
// README.md / RELEASE_NOTES_v0.1.3-beta.md.
inline constexpr std::uintmax_t kPackageSizeWarnBytes = 2048ull * 1024ull;

// In-memory view of a validated .brv package (README.md / docs in repo root).
struct GamePackage {
  std::string id;
  std::string title;
  std::string entryPath;
  // B15: optional display metadata; absent fields stay empty and packages
  // without them behave exactly as before.
  std::string author;
  std::string description;
  std::string gameVersion;
  // E34: optional "min_bravo" manifest field ("0.1.3"): the oldest Bravo
  // runtime the package runs on. Empty = no requirement (old packages as-is).
  std::string minBravo;
  int formatVersion = 0;
  int apiVersion = 0;
  // Per-frame instruction budget the game declares it needs (manifest
  // "instr_limit"). Defaults to the VM's own 1M safety budget.
  int instrLimit = 1000000;
  Palette palette = kTestPalette;   // 256 entries; 16-color packages are padded
  std::string entrySource;                       // EasyScript text
  std::map<std::string, std::string> extraFiles; // path -> contents (text resources)
  std::map<std::string, std::vector<std::uint8_t>> binaryFiles; // raw bytes (png/wav)
  bool hasCover = false;                         // assets/cover.png present
  // B25: size notes collected by the loader (never blocks loading/running).
  std::vector<std::string> sizeWarnings;
};

// E34: compares dotted versions ("0.1.3", "v1.2", "0.2.0-beta"). Returns <0, 0,
// >0; a malformed string compares as 0.0.0 and sets *valid=false.
int compareVersionStrings(const std::string& a, const std::string& b, bool* valid = nullptr);
// True when "0.9.0" style version strings are syntactically valid (digits and
// dots, optional leading v and optional -suffix).
bool isValidVersionString(const std::string& s);

// Path safety: relative, no "..", no leading '/', no drive/absolute, no backslash tricks.
bool isSafePackagePath(const std::string& path);

// Validate manifest.json text (+ entry presence). Fills pkg metadata.
bool validateManifest(const std::string& manifestText, GamePackage& pkg, std::string& errorOut);

// Validate palette.json text. Accepts 2..256 colors "#RRGGBB" (array, or object
// with "colors"). Missing trailing entries keep the default palette, so a
// classic 16-color package still loads and simply cannot reach 16..255.
// When given, `colorCount` receives the number of colours the file listed.
bool loadPaletteJson(const std::string& text, Palette& out, std::string& errorOut,
                     size_t* colorCount = nullptr);

} // namespace bravo
