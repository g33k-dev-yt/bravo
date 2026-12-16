#include "game_library.h"
#include "package_loader.h"
#include "path_utf8.h"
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
  const fs::path dir = pathFromUtf8(folder);
  if (!fs::exists(dir, ec)) return true; // empty library is fine
  std::vector<fs::path> paths;
  std::vector<std::string> names;
  for (auto it = fs::directory_iterator(dir, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
    std::error_code fec;
    if (!it->is_regular_file(fec)) continue;
    std::string ext = pathToUtf8(it->path().extension());
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ext == ".brv") {
      paths.push_back(it->path());
      names.push_back(pathToUtf8(it->path().filename()));
    }
  }
  // B38: on FAT32 two names that differ only by case are the same file; warn
  // instead of silently mixing up saves/collections.
  for (const auto& collision : findCaseCollisions(names)) warnings.push_back(collision);

  std::sort(paths.begin(), paths.end(), [](const fs::path& a, const fs::path& b) {
    return pathToUtf8(a.filename()) < pathToUtf8(b.filename());
  });
  for (auto& p : paths) {
    const std::string utf8Path = pathToUtf8(p);
    const std::string fileName = pathToUtf8(p.filename());
    std::error_code sec;
    const auto sz = fs::file_size(p, sec);
    GamePackage pkg;
    std::string err;
    LibraryEntry e;
    e.path = utf8Path;
    e.bytes = sec ? 0 : static_cast<std::uintmax_t>(sz);
    // B18: light scan reads only manifest, optional palette and cover. A
    // broken package becomes a marked entry instead of disappearing or
    // aborting the scan.
    if (!inspectBrvPackage(utf8Path, pkg, err)) {
      e.title = asciiFold(truncateForDisplay(fileName, 28));
      e.broken = true;
      e.error = err;
      out.push_back(std::move(e));
      warnings.push_back(fileName + ": " + err);
      continue;
    }
    e.id = pkg.id;
    e.title = pkg.title;
    e.entryPath = pkg.entryPath;
    e.author = pkg.author;
    e.description = pkg.description;
    e.gameVersion = pkg.gameVersion;
    e.formatVersion = pkg.formatVersion;
    e.apiVersion = pkg.apiVersion;
    e.hasCover = pkg.hasCover;
    e.palette = pkg.palette;
    auto cit = pkg.binaryFiles.find("assets/cover.png");
    if (cit != pkg.binaryFiles.end()) e.coverPng = cit->second;
    for (const auto& note : pkg.sizeWarnings) warnings.push_back(fileName + ": uwaga: " + note);
    out.push_back(std::move(e));
  }
  std::sort(out.begin(), out.end(), [](const LibraryEntry& a, const LibraryEntry& b) {
    if (a.broken != b.broken) return !a.broken; // broken entries stay at the end
    std::string ta = asciiFold(a.title), tb = asciiFold(b.title);
    std::transform(ta.begin(), ta.end(), ta.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::transform(tb.begin(), tb.end(), tb.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ta != tb) return ta < tb;
    if (a.id != b.id) return a.id < b.id;
    return a.path < b.path;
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
  if (!base.empty() && fs::is_directory(pathFromUtf8(base + "games"), ec)) return base + "games";
  if (fs::is_directory(pathFromUtf8("games"), ec)) return "games";
  if (!base.empty()) return base;
  return ".";
}

std::string defaultLauncherStatePath() {
  std::error_code ec;
  fs::create_directories(pathFromUtf8("bravo_data"), ec);
  return "bravo_data/launcher_state.json";
}

std::string defaultInputMapPath() {
  return "bravo_data/input.json";
}

} // namespace bravo
