#include "game_library.h"
#include "package_loader.h"
#include "path_utf8.h"
#include <SDL.h>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>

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

namespace {
std::string lowerExt(const fs::path& p) {
  std::string ext = pathToUtf8(p.extension());
  std::transform(ext.begin(), ext.end(), ext.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return ext;
}

bool isWritableFolder(const std::string& dir) {
  std::error_code ec;
  const fs::path d = pathFromUtf8(dir);
  if (!fs::is_directory(d, ec)) return false;
  const fs::path probe = d / ".bravo_write_test";
  std::ofstream f(probe, std::ios::binary | std::ios::app);
  if (!f) return false;
  f.close();
  fs::remove(probe, ec);
  return true;
}

bool sameBytes(const fs::path& a, const fs::path& b) {
  std::error_code ec;
  const auto sa = fs::file_size(a, ec);
  if (ec) return false;
  const auto sb = fs::file_size(b, ec);
  if (ec || sa != sb) return false;
  std::ifstream fa(a, std::ios::binary), fb(b, std::ios::binary);
  if (!fa || !fb) return false;
  char ba[4096], bb[4096];
  while (fa && fb) {
    fa.read(ba, sizeof(ba));
    fb.read(bb, sizeof(bb));
    const std::streamsize na = fa.gcount(), nb = fb.gcount();
    if (na != nb) return false;
    if (na == 0) break;
    if (std::memcmp(ba, bb, static_cast<size_t>(na)) != 0) return false;
  }
  return true;
}
} // namespace

std::string userGamesFolder() {
  std::error_code ec;
#ifdef _WIN32
  if (const char* lad = std::getenv("LOCALAPPDATA"); lad && *lad) {
    const std::string dir = std::string(lad) + "\\Bravo\\games";
    fs::create_directories(pathFromUtf8(dir), ec);
    if (fs::is_directory(pathFromUtf8(dir), ec)) return dir;
  }
#endif
  fs::create_directories(pathFromUtf8("bravo_data/games"), ec);
  return "bravo_data/games";
}

std::string importGamesFolder() {
  std::error_code ec;
  const std::string base = appBasePath();
  if (!base.empty()) {
    // Portable layout: games next to the exe (created on demand).
    const std::string dir = base + "games";
    if (isWritableFolder(dir)) return dir;
    if (fs::create_directories(pathFromUtf8(dir), ec) || fs::is_directory(pathFromUtf8(dir), ec)) {
      if (isWritableFolder(dir)) return dir;
    }
    // Installed under Program Files: exe folder is read-only, use the user folder.
    return userGamesFolder();
  }
  if (isWritableFolder("games")) return "games";
  return userGamesFolder();
}

bool importBrvFileTo(const std::string& srcPath, const std::string& folder, std::string& outPath,
                     std::string& err) {
  std::error_code ec;
  const fs::path src = pathFromUtf8(srcPath);
  if (srcPath.empty() || !fs::is_regular_file(src, ec)) {
    err = "nie znaleziono pliku .brv";
    return false;
  }
  if (lowerExt(src) != ".brv") {
    err = "to nie jest plik .brv";
    return false;
  }
  GamePackage pkg;
  std::string perr;
  if (!inspectBrvPackage(srcPath, pkg, perr)) {
    err = perr.empty() ? "uszkodzona paczka .brv" : perr;
    return false;
  }
  if (folder.empty()) {
    err = "brak folderu biblioteki";
    return false;
  }
  fs::create_directories(pathFromUtf8(folder), ec);
  std::string name = pathToUtf8(src.filename());
  fs::path dst = pathFromUtf8(folder) / src.filename();
  if (fs::exists(dst, ec) && fs::equivalent(src, dst, ec)) {
    outPath = pathToUtf8(dst);
    return true; // already in the library
  }
  if (fs::exists(dst, ec) && sameBytes(src, dst)) {
    outPath = pathToUtf8(dst);
    return true; // same package already imported
  }
  // Replace atomically: copy to a temp file next to the target, then rename.
  fs::path tmp = pathFromUtf8(folder) / (name + ".import");
  fs::copy_file(src, tmp, fs::copy_options::overwrite_existing, ec);
  if (ec) {
    err = "nie mozna skopiowac paczki do biblioteki: " + ec.message();
    return false;
  }
  fs::rename(tmp, dst, ec);
  if (ec) {
    fs::remove(tmp, ec);
    err = "nie mozna zapisac paczki w bibliotece: " + ec.message();
    return false;
  }
  outPath = pathToUtf8(dst);
  return true;
}

bool importBrvFile(const std::string& srcPath, std::string& outPath, std::string& err) {
  return importBrvFileTo(srcPath, importGamesFolder(), outPath, err);
}

int findBrvCandidates(const std::string& root, std::vector<std::string>& out, int maxDepth) {
  std::error_code ec;
  const fs::path start = pathFromUtf8(root);
  if (root.empty() || !fs::is_directory(start, ec)) return 0;
  const std::string libs[3] = {
      fs::weakly_canonical(pathFromUtf8(importGamesFolder()), ec).string(),
      fs::weakly_canonical(pathFromUtf8(defaultGamesFolder()), ec).string(),
      fs::weakly_canonical(pathFromUtf8(userGamesFolder()), ec).string()};
  const size_t before = out.size();
  fs::recursive_directory_iterator it(start, fs::directory_options::skip_permission_denied, ec), end;
  for (; !ec && it != end; it.increment(ec)) {
    const fs::path p = it->path();
    if (it->is_directory(ec)) {
      const std::string c = fs::weakly_canonical(p, ec).string();
      const std::string nm = pathToUtf8(p.filename());
      if (c == libs[0] || c == libs[1] || c == libs[2] || nm == "bravo_saves" ||
          nm == "bravo_data" || nm == ".bravo-install" || nm == "node_modules" ||
          nm == ".git" || it.depth() + 1 >= maxDepth) {
        it.disable_recursion_pending();
      }
      continue;
    }
    if (!it->is_regular_file(ec) || lowerExt(p) != ".brv") continue;
    const std::string sp = pathToUtf8(p);
    std::string canon = fs::weakly_canonical(p, ec).string();
    bool inLib = false;
    for (const std::string& l : libs) {
      if (!l.empty() && canon.rfind(l, 0) == 0) { inLib = true; break; }
    }
    if (inLib) continue;
    GamePackage pkg;
    std::string perr;
    if (!inspectBrvPackage(sp, pkg, perr)) continue;
    bool dup = false;
    for (size_t i = before; i < out.size(); ++i)
      if (out[i] == sp) { dup = true; break; }
    if (!dup) out.push_back(sp);
  }
  return static_cast<int>(out.size() - before);
}

int importBrvFromFolder(const std::string& root, std::vector<std::string>& imported,
                        std::vector<std::string>& skipped, int maxDepth) {
  std::error_code ec;
  const fs::path start = pathFromUtf8(root);
  if (!fs::is_directory(start, ec)) return 0;
  const std::string lib = fs::weakly_canonical(pathFromUtf8(importGamesFolder()), ec).string();
  const std::string lib2 = fs::weakly_canonical(pathFromUtf8(defaultGamesFolder()), ec).string();
  const std::string lib3 = fs::weakly_canonical(pathFromUtf8(userGamesFolder()), ec).string();
  std::vector<fs::path> found;
  fs::recursive_directory_iterator it(start, fs::directory_options::skip_permission_denied, ec), end;
  for (; !ec && it != end; it.increment(ec)) {
    const int depth = it.depth();
    const fs::path p = it->path();
    if (it->is_directory(ec)) {
      const std::string c = fs::weakly_canonical(p, ec).string();
      if (c == lib || c == lib2 || c == lib3 || p.filename() == "bravo_saves" ||
          p.filename() == "bravo_data" || p.filename() == ".bravo-install") {
        it.disable_recursion_pending();
      } else if (depth + 1 >= maxDepth) {
        it.disable_recursion_pending();
      }
      continue;
    }
    if (it->is_regular_file(ec) && lowerExt(p) == ".brv") found.push_back(p);
  }
  std::sort(found.begin(), found.end());
  int n = 0;
  for (const fs::path& p : found) {
    std::string out, err;
    const std::string sp = pathToUtf8(p);
    if (importBrvFile(sp, out, err)) {
      ++n;
      imported.push_back(out);
    } else {
      skipped.push_back(sp + ": " + err);
    }
  }
  return n;
}

} // namespace bravo
