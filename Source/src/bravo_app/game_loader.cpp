#include "game_loader.h"
#include "assets.h"
#include "package_loader.h"
#include "path_utf8.h"
#include "png_loader.h"

#include <filesystem>
#include <system_error>
#include <utility>

namespace bravo {
namespace {

bool endsWithNoCase(const std::string& s, const std::string& suffix) {
  if (s.size() < suffix.size()) return false;
  for (size_t i = 0; i < suffix.size(); ++i) {
    char a = s[s.size() - suffix.size() + i];
    char b = suffix[i];
    if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
    if (b >= 'A' && b <= 'Z') b = static_cast<char>(b - 'A' + 'a');
    if (a != b) return false;
  }
  return true;
}

} // namespace

bool loadGameSource(const std::string& path, GameSource& out, std::string& errorOut) {
  out = GameSource{};
  if (endsWithNoCase(path, ".brv")) {
    out.kind = GameKind::Package;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(pathFromUtf8(path), ec)) {
      errorOut = "nie ma takiego pliku: " + path;
      return false;
    }
    if (!loadBrvPackage(path, out.pkg, errorOut)) return false;
    // B25: size warning is informational, never a problem for --check.
    for (const auto& w : out.pkg.sizeWarnings) out.notes.push_back("uwaga: " + w);
    return true;
  }
  return loadDevGame(path, out, errorOut);
}

void attachGameAssets(const GamePackage& pkg, GameHost& host, SpriteSheet& sheet,
                      std::map<std::string, TileMap>& maps,
                      std::vector<std::string>& problems) {
  host.sprites = nullptr;
  host.maps = nullptr;

  const auto png = pkg.binaryFiles.find("assets/sprites.png");
  const auto json = pkg.extraFiles.find("assets/sprites.json");
  if (png != pkg.binaryFiles.end() && json != pkg.extraFiles.end()) {
    std::string perr;
    if (decodeIndexedPng(png->second, sheet, perr) && loadSpritesJson(json->second, sheet, perr)) {
      host.sprites = &sheet;
    } else {
      problems.push_back("zasoby sprite'ow: " + perr);
    }
  }

  for (const auto& [name, text] : pkg.extraFiles) {
    if (name.rfind("assets/maps/", 0) == 0 && endsWithNoCase(name, ".json")) {
      TileMap m;
      std::string merr;
      if (loadMapJson(text, m, merr)) {
        std::string id = name.substr(std::string("assets/maps/").size());
        id = id.substr(0, id.size() - 5);
        maps[id] = std::move(m);
      } else {
        problems.push_back(name + ": " + merr);
      }
    }
  }
  if (!maps.empty()) host.maps = &maps;
}

std::vector<std::string> registerGameSounds(const GamePackage& pkg, SdlAudio& audio) {
  std::vector<std::string> invalid;
  for (const auto& [name, bytes] : pkg.binaryFiles) {
    if (!endsWithNoCase(name, ".wav")) continue;
    const std::string id = name.substr(0, name.size() - 4);
    if (!audio.addSound(id, bytes)) invalid.push_back(name);
  }
  return invalid;
}

} // namespace bravo
