#include "game_library.h"
#include "package_loader.h"
#include <SDL.h>
#include <algorithm>
#include <cctype>
#include <filesystem>

namespace bravo {
namespace fs = std::filesystem;

bool scanGameFolder(const std::string& folder, std::vector<LibraryEntry>& out,
                    std::vector<std::string>& warnings) {
  out.clear();
  std::error_code ec;
  if (!fs::exists(folder, ec)) return true; // empty library is fine
  std::vector<fs::path> paths;
  for (auto it = fs::directory_iterator(folder, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
    if (!it->is_regular_file()) continue;
    std::string ext = it->path().extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ext == ".brv") paths.push_back(it->path());
  }
  std::sort(paths.begin(), paths.end());
  for (auto& p : paths) {
    GamePackage pkg;
    std::string err;
    if (!loadBrvPackage(p.string(), pkg, err)) {
      warnings.push_back(p.filename().string() + ": " + err);
      continue;
    }
    LibraryEntry e;
    e.path = p.string();
    e.id = pkg.id;
    e.title = pkg.title;
    e.entryPath = pkg.entryPath;
    e.formatVersion = pkg.formatVersion;
    e.apiVersion = pkg.apiVersion;
    e.hasCover = pkg.hasCover;
    e.palette = pkg.palette;
    auto cit = pkg.binaryFiles.find("assets/cover.png");
    if (cit != pkg.binaryFiles.end()) e.coverPng = cit->second;
    out.push_back(std::move(e));
  }
  std::sort(out.begin(), out.end(), [](const LibraryEntry& a, const LibraryEntry& b) {
    std::string ta = a.title, tb = b.title;
    std::transform(ta.begin(), ta.end(), ta.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::transform(tb.begin(), tb.end(), tb.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ta < tb;
  });
  return true;
}

std::string appBasePath() {
  char* p = SDL_GetBasePath();
  if (!p) return {};
  std::string dir(p);
  SDL_free(p);
  return dir;
}

std::string defaultGamesFolder() {
  std::error_code ec;
  const std::string base = appBasePath();
  if (!base.empty() && fs::is_directory(base + "games", ec)) return base + "games";
  if (fs::is_directory("games", ec)) return "games";
  if (!base.empty()) return base;
  return ".";
}

std::string defaultLauncherStatePath() {
  std::error_code ec;
  fs::create_directories("bravo_data", ec);
  return "bravo_data/launcher_state.json";
}

std::string defaultInputMapPath() {
  return "bravo_data/input.json";
}

} // namespace bravo
