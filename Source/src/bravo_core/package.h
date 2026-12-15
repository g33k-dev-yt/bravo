#pragma once
#include "json.h"
#include "palette.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace bravo {

// In-memory view of a validated .brv package (docs/04_FORMAT_GRY_BRV.md).
struct GamePackage {
  std::string id;
  std::string title;
  std::string entryPath;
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
};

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
