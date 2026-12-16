#include "dev_project.h"
#include "json.h"
#include "save_store.h"

#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include <utility>

namespace bravo {
namespace fs = std::filesystem;

namespace {

bool readTextFile(const fs::path& path, std::string& out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  std::ostringstream ss;
  ss << f.rdbuf();
  out = ss.str();
  return true;
}

bool readBytes(const fs::path& path, std::vector<std::uint8_t>& out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
  return true;
}

bool existsFile(const fs::path& path) {
  std::error_code ec;
  return fs::is_regular_file(path, ec);
}

bool existsDir(const fs::path& path) {
  std::error_code ec;
  return fs::is_directory(path, ec);
}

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

// "audio/bloom.wav" style path of `file` relative to `root` (forward slashes).
std::string relativeGeneric(const fs::path& root, const fs::path& file) {
  std::error_code ec;
  fs::path rel = fs::relative(file, root, ec);
  if (ec || rel.empty()) return file.filename().generic_string();
  return rel.generic_string();
}

} // namespace

std::string shortHash(const std::string& text) {
  // FNV-1a, 32 bit: stable across compilers and platforms.
  std::uint32_t h = 2166136261u;
  for (unsigned char c : text) {
    h ^= c;
    h *= 16777619u;
  }
  char buf[9];
  std::snprintf(buf, sizeof(buf), "%08x", static_cast<unsigned>(h));
  return std::string(buf);
}

std::string devSaveId(const std::string& slug, const std::string& looseScriptPath) {
  if (!slug.empty()) return "dev." + slug;
  const fs::path p(looseScriptPath);
  std::error_code ec;
  fs::path abs = fs::absolute(p, ec);
  const fs::path key = abs.empty() ? p.lexically_normal() : abs.lexically_normal();
  std::string stem = p.stem().string();
  if (stem.empty()) stem = "script";
  return "dev.loose-" + stem + "-" + shortHash(key.generic_string());
}

bool parseProjectManifest(const std::string& text, DevProject& out, std::string& errorOut) {
  out = DevProject{};
  out.entry = "src/main.es";
  out.palette = "assets/palette.json";
  out.spritesDir = "assets/sprites";

  JsonValue root;
  std::string perr;
  if (!parseJson(text, root, perr)) {
    errorOut = "bravo.project.json: " + perr;
    return false;
  }
  if (root.type != JsonValue::Object) {
    errorOut = "bravo.project.json: oczekiwano obiektu";
    return false;
  }

  const JsonValue* format = root.get("format");
  if (!format || !format->isString() || format->str != "bravoge-project") {
    errorOut = "bravo.project.json: oczekiwano format \"bravoge-project\"";
    return false;
  }
  const JsonValue* ver = root.get("format_version");
  if (!ver || !ver->isNumber()) {
    errorOut = "bravo.project.json: brak pola \"format_version\"";
    return false;
  }
  const int version = static_cast<int>(ver->number);
  if (version != 1) {
    errorOut = "bravo.project.json: nieobslugiwana format_version=" + std::to_string(version);
    return false;
  }
  const JsonValue* name = root.get("name");
  if (!name || !name->isString() || name->str.empty()) {
    errorOut = "bravo.project.json: brak pola \"name\"";
    return false;
  }
  out.name = name->str;

  out.slug = out.name;
  if (const JsonValue* slug = root.get("slug"); slug && slug->isString() && !slug->str.empty())
    out.slug = slug->str;

  if (const JsonValue* entry = root.get("entry")) {
    if (!entry->isString() || entry->str.empty() || !isSafePackagePath(entry->str)) {
      errorOut = "bravo.project.json: niebezpieczna sciezka entry";
      return false;
    }
    out.entry = entry->str;
  }
  if (const JsonValue* assets = root.get("assets")) {
    if (assets->type != JsonValue::Object) {
      errorOut = "bravo.project.json: pole \"assets\" musi byc obiektem";
      return false;
    }
    if (const JsonValue* palette = assets->get("palette")) {
      if (!palette->isString() || palette->str.empty() || !isSafePackagePath(palette->str)) {
        errorOut = "bravo.project.json: niebezpieczna sciezka palette";
        return false;
      }
      out.palette = palette->str;
    }
    if (const JsonValue* sprites = assets->get("sprites_dir")) {
      if (!sprites->isString() || sprites->str.empty() || !isSafePackagePath(sprites->str)) {
        errorOut = "bravo.project.json: niebezpieczna sciezka sprites_dir";
        return false;
      }
      out.spritesDir = sprites->str;
    }
  }
  return true;
}

std::string findProjectRoot(const std::string& scriptPath) {
  std::error_code ec;
  const fs::path abs = fs::absolute(fs::path(scriptPath), ec);
  if (ec) return "";
  fs::path dir = abs.parent_path();
  for (int depth = 0; depth < 8 && !dir.empty(); ++depth) {
    if (existsFile(dir / "bravo.project.json")) return dir.lexically_normal().string();
    const fs::path parent = dir.parent_path();
    if (parent == dir) break;
    dir = parent;
  }
  return "";
}


// E4: example/sample folders carry manifest.json (the .brv game format) but no
// bravo.project.json. They are loaded as dev games straight from that folder,
// so `bravo --check examples/<name>` and `bravo --shot out.ppm examples/<name>`
// work without packing a .brv first.
bool loadManifestFolderGame(const fs::path& dir, GameSource& out, std::string& errorOut) {
  std::string manifestText;
  if (!readTextFile(dir / "manifest.json", manifestText)) {
    errorOut = "nie udalo sie wczytac pliku: " + (dir / "manifest.json").string();
    return false;
  }
  GamePackage& pkg = out.pkg;
  if (!validateManifest(manifestText, pkg, errorOut)) return false;
  const fs::path scriptPath = (dir / fs::path(pkg.entryPath)).lexically_normal();
  if (!existsFile(scriptPath)) {
    errorOut = "manifest.json: brak pliku wejsciowego \"" + pkg.entryPath + "\" w " + dir.string();
    return false;
  }
  std::string source;
  if (!readTextFile(scriptPath, source) || source.empty()) {
    errorOut = "nie udalo sie wczytac pliku: " + scriptPath.string();
    return false;
  }
  pkg.entrySource = source;
  pkg.entryPath = scriptPath.string();
  out.kind = GameKind::DevProject;
  out.project.root = dir.string();
  out.project.name = pkg.title;
  out.project.entry = pkg.entryPath;
  out.notes.push_back("folder gry z manifest.json: \"" + pkg.title + "\" (" + dir.string() + ")");

  // Palette: assets/palette.json (the manifest's palette path).
  const fs::path palettePath = dir / "assets" / "palette.json";
  if (existsFile(palettePath)) {
    std::string paletteText;
    std::string perr;
    size_t colors = 0;
    if (!readTextFile(palettePath, paletteText)) {
      errorOut = "nie udalo sie wczytac pliku: " + palettePath.string();
      return false;
    }
    if (!loadPaletteJson(paletteText, pkg.palette, perr, &colors)) {
      errorOut = perr + " (" + palettePath.string() + ")";
      return false;
    }
    out.notes.push_back("paleta: " + std::to_string(colors) + " kolorow (assets/palette.json)");
  } else {
    out.warnings.push_back("brak pliku palety assets/palette.json - uzywam domyslnej palety");
  }

  // Sprites: same two member names a .brv package carries.
  const fs::path pngPath = dir / "assets" / "sprites.png";
  const fs::path jsonPath = dir / "assets" / "sprites.json";
  const bool hasPng = existsFile(pngPath);
  const bool hasJson = existsFile(jsonPath);
  if (hasPng && hasJson) {
    std::vector<std::uint8_t> pngBytes;
    std::string jsonText;
    if (readBytes(pngPath, pngBytes) && readTextFile(jsonPath, jsonText)) {
      pkg.binaryFiles["assets/sprites.png"] = std::move(pngBytes);
      pkg.extraFiles["assets/sprites.json"] = jsonText;
      out.notes.push_back("sprite'y: assets/sprites.png + assets/sprites.json");
    } else {
      out.warnings.push_back("nie udalo sie wczytac zasobow sprite'ow z assets/");
    }
  } else if (hasPng != hasJson) {
    out.warnings.push_back(std::string("zasoby sprite'ow: jest ") +
                           (hasPng ? "assets/sprites.png" : "assets/sprites.json") +
                           ", brakuje " +
                           (hasPng ? "assets/sprites.json" : "assets/sprites.png"));
  }

  // Maps: assets/maps/*.json -> "assets/maps/<name>.json".
  const fs::path mapsDir = dir / "assets" / "maps";
  int mapCount = 0;
  std::error_code ec;
  if (existsDir(mapsDir)) {
    fs::directory_iterator it(mapsDir, ec), end;
    while (!ec && it != end) {
      const fs::directory_entry& entry = *it;
      std::error_code fec;
      if (entry.is_regular_file(fec)) {
        const fs::path f = entry.path();
        const std::string fileName = f.filename().generic_string();
        if (endsWithNoCase(fileName, ".json")) {
          std::string text;
          if (readTextFile(f, text)) {
            pkg.extraFiles["assets/maps/" + fileName] = text;
            ++mapCount;
          } else {
            out.warnings.push_back("nie udalo sie wczytac mapy: " + fileName);
          }
        }
      }
      it.increment(ec);
    }
  }
  if (mapCount > 0) out.notes.push_back("mapy: " + std::to_string(mapCount));

  // Sounds: assets/audio/**/*.wav, member name = project-relative path.
  const fs::path audioDir = dir / "assets" / "audio";
  int soundCount = 0;
  if (existsDir(audioDir)) {
    fs::recursive_directory_iterator it(audioDir, fs::directory_options::skip_permission_denied,
                                        ec), end;
    while (!ec && it != end) {
      const fs::directory_entry& entry = *it;
      std::error_code fec;
      if (entry.is_regular_file(fec)) {
        const fs::path f = entry.path();
        const std::string fileName = f.filename().generic_string();
        if (endsWithNoCase(fileName, ".wav")) {
          std::vector<std::uint8_t> bytes;
          if (readBytes(f, bytes)) {
            pkg.binaryFiles[relativeGeneric(dir, f)] = std::move(bytes);
            ++soundCount;
          } else {
            out.warnings.push_back("nie udalo sie wczytac dzwieku: " + fileName);
          }
        }
      }
      it.increment(ec);
    }
  }
  if (soundCount > 0) out.notes.push_back("dzwieki: " + std::to_string(soundCount));

  out.notes.push_back("zapisy: " +
                      (fs::path("bravo_saves") / sanitizeSaveId(pkg.id) / "saves.txt")
                          .generic_string());
  return true;
}

bool loadDevGame(const std::string& path, GameSource& out, std::string& errorOut) {
  out = GameSource{};

  std::error_code ec;
  const fs::path given(path);
  const bool isDir = fs::is_directory(given, ec);
  const bool isFile = !isDir && fs::is_regular_file(given, ec);
  if (!isDir && !isFile) {
    errorOut = "nie ma takiego pliku ani katalogu: " + path;
    return false;
  }

  // A folder is a project when bravo.project.json is inside. A script file uses
  // the project around it, if any.
  std::string root;
  if (isDir) {
    const fs::path abs = fs::absolute(given, ec).lexically_normal();
    if (!existsFile(abs / "bravo.project.json")) {
      // A sample/example folder with a game manifest.json (E4) is loaded as a
      // folder game; anything else is not a project.
      if (existsFile(abs / "manifest.json")) {
        return loadManifestFolderGame(abs, out, errorOut);
      }
      errorOut = "katalog nie jest projektem BravoGE (brak bravo.project.json): " + path;
      return false;
    }
    root = abs.string();
  } else {
    root = findProjectRoot(path);
  }

  const bool hasProject = !root.empty();
  DevProject proj;
  if (hasProject) {
    const fs::path manifestPath = fs::path(root) / "bravo.project.json";
    std::string manifestText;
    if (!readTextFile(manifestPath, manifestText)) {
      errorOut = "nie udalo sie wczytac pliku: " + manifestPath.string();
      return false;
    }
    std::string perr;
    if (!parseProjectManifest(manifestText, proj, perr)) {
      errorOut = perr + " (" + manifestPath.string() + ")";
      return false;
    }
    proj.root = root;
  }

  // Where the script text comes from.
  fs::path scriptPath;
  if (isDir) {
    scriptPath = fs::path(root) / fs::path(proj.entry);
    if (!existsFile(scriptPath)) {
      errorOut = "bravo.project.json: brak pliku wejsciowego \"" + proj.entry + "\" w " + root;
      return false;
    }
    scriptPath = scriptPath.lexically_normal();
  } else {
    scriptPath = given;
  }

  std::string scriptSource;
  if (!readTextFile(scriptPath, scriptSource) || scriptSource.empty()) {
    errorOut = "nie udalo sie wczytac pliku: " + scriptPath.string();
    return false;
  }

  GamePackage& pkg = out.pkg;
  pkg.palette = kTestPalette;
  pkg.entrySource = scriptSource;
  pkg.entryPath = (isDir || hasProject) ? scriptPath.string() : path;

  if (hasProject) {
    out.kind = GameKind::DevProject;
    out.project = proj;
    pkg.title = proj.name;
    pkg.id = devSaveId(proj.slug, "");
    out.notes.push_back("tryb deweloperski: projekt \"" + proj.name + "\" (" + root + ")");

    const fs::path projectRoot(proj.root);

    // Palette: bravo.project.json -> assets.palette (default assets/palette.json).
    const fs::path palettePath = (projectRoot / fs::path(proj.palette)).lexically_normal();
    if (existsFile(palettePath)) {
      std::string paletteText;
      std::string perr;
      size_t colors = 0;
      if (!readTextFile(palettePath, paletteText)) {
        errorOut = "nie udalo sie wczytac pliku: " + palettePath.string();
        return false;
      }
      if (!loadPaletteJson(paletteText, pkg.palette, perr, &colors)) {
        errorOut = perr + " (" + palettePath.string() + ")";
        return false;
      }
      out.notes.push_back("paleta: " + std::to_string(colors) + " kolorow (" +
                          fs::path(proj.palette).generic_string() + ")");
    } else {
      out.warnings.push_back("brak pliku palety " + fs::path(proj.palette).generic_string() +
                             " - uzywam domyslnej palety");
    }

    // Sprites: the same two member names a .brv package carries.
    const fs::path pngPath = projectRoot / "assets" / "sprites.png";
    const fs::path jsonPath = projectRoot / "assets" / "sprites.json";
    const bool hasPng = existsFile(pngPath);
    const bool hasJson = existsFile(jsonPath);
    if (hasPng && hasJson) {
      std::vector<std::uint8_t> pngBytes;
      std::string jsonText;
      if (readBytes(pngPath, pngBytes) && readTextFile(jsonPath, jsonText)) {
        pkg.binaryFiles["assets/sprites.png"] = std::move(pngBytes);
        pkg.extraFiles["assets/sprites.json"] = jsonText;
        out.notes.push_back("sprite'y: assets/sprites.png + assets/sprites.json");
      } else {
        out.warnings.push_back("nie udalo sie wczytac zasobow sprite'ow z assets/");
      }
    } else if (hasPng != hasJson) {
      out.warnings.push_back(std::string("zasoby sprite'ow: jest ") +
                             (hasPng ? "assets/sprites.png" : "assets/sprites.json") +
                             ", brakuje " +
                             (hasPng ? "assets/sprites.json" : "assets/sprites.png"));
    }

    // Maps: assets/maps/*.json -> "assets/maps/<name>.json".
    const fs::path mapsDir = projectRoot / "assets" / "maps";
    int mapCount = 0;
    if (existsDir(mapsDir)) {
      fs::directory_iterator it(mapsDir, ec), end;
      while (!ec && it != end) {
        const fs::directory_entry& entry = *it;
        std::error_code fec;
        if (entry.is_regular_file(fec)) {
          const fs::path f = entry.path();
          const std::string fileName = f.filename().generic_string();
          if (endsWithNoCase(fileName, ".json")) {
            std::string text;
            if (readTextFile(f, text)) {
              pkg.extraFiles["assets/maps/" + fileName] = text;
              ++mapCount;
            } else {
              out.warnings.push_back("nie udalo sie wczytac mapy: " + fileName);
            }
          }
        }
        it.increment(ec);
      }
    }
    if (mapCount > 0) out.notes.push_back("mapy: " + std::to_string(mapCount));

    // Sounds: assets/audio/**/*.wav -> "assets/audio/<rel>.wav"; play() uses
    // the member name without ".wav", exactly like in a .brv package.
    const fs::path audioDir = projectRoot / "assets" / "audio";
    int soundCount = 0;
    if (existsDir(audioDir)) {
      fs::recursive_directory_iterator it(audioDir, fs::directory_options::skip_permission_denied,
                                          ec), end;
      while (!ec && it != end) {
        const fs::directory_entry& entry = *it;
        std::error_code fec;
        if (entry.is_regular_file(fec)) {
          const fs::path f = entry.path();
          const std::string fileName = f.filename().generic_string();
          if (endsWithNoCase(fileName, ".wav")) {
            std::vector<std::uint8_t> bytes;
            if (readBytes(f, bytes)) {
              // relativeGeneric already starts at the project root:
              // "assets/audio/<rel>.wav", the same member name a .brv uses.
              pkg.binaryFiles[relativeGeneric(projectRoot, f)] = std::move(bytes);
              ++soundCount;
            } else {
              out.warnings.push_back("nie udalo sie wczytac dzwieku: " + fileName);
            }
          }
        }
        it.increment(ec);
      }
    }
    if (soundCount > 0) out.notes.push_back("dzwieki: " + std::to_string(soundCount));
  } else {
    out.kind = GameKind::LooseScript;
    const std::string stem = scriptPath.stem().string();
    pkg.title = stem.empty() ? "script" : stem;
    pkg.id = devSaveId("", path);
  }

  // Saves always go to the Bravo data folder, never inside the project or the
  // package, and dev runs have their own slot (dev.<slug>).
  out.notes.push_back("zapisy: " +
                      (fs::path("bravo_saves") / sanitizeSaveId(pkg.id) / "saves.txt")
                          .generic_string());
  return true;
}

} // namespace bravo
