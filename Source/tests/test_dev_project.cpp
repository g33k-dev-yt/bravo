// Development-mode tests: BravoGE project manifest, project discovery around
// a script, turning a project folder into the same GamePackage a .brv uses,
// and the separate dev save slots.
#include "dev_project.h"
#include "save_store.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace bravo;

namespace {
void writeText(const fs::path& path, const std::string& text) {
  fs::create_directories(path.parent_path());
  std::ofstream f(path, std::ios::binary);
  f << text;
}
void writeBytes(const fs::path& path, const std::string& bytes) {
  writeText(path, bytes);
}
std::string readText(const fs::path& path) {
  std::ifstream f(path, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
bool hasNote(const GameSource& src, const std::string& part) {
  for (const auto& n : src.notes)
    if (n.find(part) != std::string::npos) return true;
  return false;
}
bool hasWarning(const GameSource& src, const std::string& part) {
  for (const auto& w : src.warnings)
    if (w.find(part) != std::string::npos) return true;
  return false;
}
const std::string kPalette =
    "{\"colors\": [\"#171A21\",\"#101010\",\"#B7F34C\",\"#FF5C8D\",\"#000000\",\"#111111\","
    "\"#222222\",\"#333333\",\"#444444\",\"#555555\",\"#666666\",\"#777777\",\"#888888\","
    "\"#999999\",\"#AAAAAA\",\"#BBBBBB\"]}";
const std::string kManifest =
    "{\"format\": \"bravoge-project\", \"format_version\": 1, \"name\": \"Dev Test\","
    " \"slug\": \"dev-test\", \"entry\": \"src/main.es\","
    " \"assets\": {\"palette\": \"assets/palette.json\", \"sprites_dir\": \"assets/sprites\"}}";
const std::string kScript = "let x = 1\nfunction init() { x = 2 }\nfunction draw() { clear(0) }\n";
} // namespace

int main() {
  // ---- shortHash: stable FNV-1a 32-bit hex (not std::hash, which differs by compiler).
  assert(shortHash("") == "811c9dc5");
  assert(shortHash("a") == "e40c292c");
  assert(shortHash("foobar") == "bf9cf968");
  assert(shortHash("bravo").size() == 8);

  // ---- dev save slots stay apart from the exported game's saves.
  assert(devSaveId("tiny-garden", "") == "dev.tiny-garden");
  assert(sanitizeSaveId(devSaveId("tiny-garden", "")) == "dev.tiny-garden");
  {
    const std::string a = devSaveId("", "/games/one/loose.es");
    const std::string b = devSaveId("", "/games/two/loose.es");
    const std::string a2 = devSaveId("", "/games/one/loose.es");
    assert(a != b);
    assert(a == a2);
    assert(a.rfind("dev.loose-loose-", 0) == 0);
    assert(a.size() == std::string("dev.loose-loose-").size() + 8);
    // a dev slot never equals a plain package id
    assert(devSaveId("dev-test", "") != "dev-test");
  }

  // ---- parseProjectManifest
  {
    DevProject p;
    std::string err;
    assert(parseProjectManifest(kManifest, p, err));
    assert(p.name == "Dev Test");
    assert(p.slug == "dev-test");
    assert(p.entry == "src/main.es");
    assert(p.palette == "assets/palette.json");
    assert(p.spritesDir == "assets/sprites");

    // Optional fields fall back to the BravoGE defaults; slug falls back to name.
    assert(parseProjectManifest(
        R"({"format":"bravoge-project","format_version":1,"name":"Only Name"})", p, err));
    assert(p.name == "Only Name");
    assert(p.slug == "Only Name");
    assert(p.entry == "src/main.es");
    assert(p.palette == "assets/palette.json");
    assert(p.spritesDir == "assets/sprites");

    // Rejections: wrong format, bad/missing/future version, missing name,
    // unsafe paths, wrong types, broken JSON.
    assert(!parseProjectManifest(R"({"format":"other","format_version":1,"name":"X"})", p, err));
    assert(!parseProjectManifest(R"({"format_version":1,"name":"X"})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","name":"X"})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","format_version":2,"name":"X"})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","format_version":1})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","format_version":1,"name":""})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","format_version":1,"name":"X","entry":"../evil.es"})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","format_version":1,"name":"X","entry":"C:/evil.es"})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","format_version":1,"name":"X","assets":{"palette":"/abs.json"}})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","format_version":1,"name":"X","assets":{"sprites_dir":"../out"}})", p, err));
    assert(!parseProjectManifest(R"({"format":"bravoge-project","format_version":1,"name":"X","assets":"nope"})", p, err));
    assert(!parseProjectManifest("not json", p, err));
    assert(err.find("bravo.project.json") != std::string::npos);
  }

  // ---- fixture tree on disk
  const fs::path base = fs::temp_directory_path() / "bravo_dev_project_test";
  std::error_code ec;
  fs::remove_all(base, ec);
  const fs::path proj = base / "myproj";
  writeText(proj / "bravo.project.json", kManifest);
  writeText(proj / "assets" / "palette.json", kPalette);
  writeBytes(proj / "assets" / "sprites.png", "PNGDATA");
  writeText(proj / "assets" / "sprites.json", R"({"tile": 8, "sprites": {}})");
  writeText(proj / "assets" / "maps" / "level1.json", R"({"width": 2, "height": 2, "tiles": [0,0,0,0]})");
  writeText(proj / "assets" / "maps" / "notes.txt", "ignored");
  writeBytes(proj / "assets" / "audio" / "win.wav", "RIFFWIN");
  writeBytes(proj / "assets" / "audio" / "music" / "theme.wav", "RIFFTHEME");
  writeBytes(proj / "assets" / "audio" / "music" / "cover.png", "ignored");
  writeText(proj / "src" / "main.es", kScript);
  writeText(proj / "src" / "alt.es", "let alt = 1\n");
  writeText(proj / "src" / "nested" / "deep.es", "let deep = 1\n");
  writeText(base / "loose.es", "let loose = 1\nfunction draw() { clear(0) }\n");
  fs::create_directories(base / "not_a_project");

  // ---- findProjectRoot walks up from the script, stops at the project.
  {
    assert(findProjectRoot((proj / "src" / "main.es").string()) == proj.lexically_normal().string());
    assert(findProjectRoot((proj / "src" / "nested" / "deep.es").string()) == proj.lexically_normal().string());
    assert(findProjectRoot((base / "loose.es").string()).empty());
    assert(findProjectRoot((base / "no_such_dir" / "x.es").string()).empty());
  }

  // ---- loadDevGame: project folder -> GamePackage with the project's assets.
  {
    GameSource src;
    std::string err;
    assert(loadDevGame(proj.string(), src, err));
    assert(src.kind == GameKind::DevProject);
    assert(src.pkg.title == "Dev Test");
    assert(src.pkg.id == "dev.dev-test");
    assert(src.pkg.entrySource == kScript);
    assert(src.pkg.palette[0].r == 0x17 && src.pkg.palette[0].g == 0x1A && src.pkg.palette[0].b == 0x21);
    assert(src.pkg.palette[2].r == 0xB7 && src.pkg.palette[2].g == 0xF3 && src.pkg.palette[2].b == 0x4C);
    assert(src.pkg.palette[3].r == 0xFF && src.pkg.palette[3].g == 0x5C && src.pkg.palette[3].b == 0x8D);
    // palette has 16 entries, the rest stays the default ramp
    assert(src.pkg.palette[16].r == kTestPalette[16].r);
    assert(src.pkg.binaryFiles.count("assets/sprites.png") == 1);
    const std::vector<std::uint8_t> pngBytes{'P', 'N', 'G', 'D', 'A', 'T', 'A'};
    assert(src.pkg.binaryFiles["assets/sprites.png"] == pngBytes);
    assert(src.pkg.extraFiles.count("assets/sprites.json") == 1);
    // maps: direct *.json only, keyed by member name
    assert(src.pkg.extraFiles.count("assets/maps/level1.json") == 1);
    assert(src.pkg.extraFiles.count("assets/maps/notes.txt") == 0);
    // sounds: recursive, member name keeps the project-relative path (no doubled "assets/")
    assert(src.pkg.binaryFiles.count("assets/audio/win.wav") == 1);
    assert(src.pkg.binaryFiles.count("assets/audio/music/theme.wav") == 1);
    assert(src.pkg.binaryFiles.count("assets/audio/music/cover.png") == 0);
    assert(src.pkg.binaryFiles.size() == 3); // sprites.png + 2 wavs
    assert(src.pkg.extraFiles.size() == 2);  // sprites.json + 1 map
    assert(src.warnings.empty());
    assert(hasNote(src, "tryb deweloperski: projekt \"Dev Test\""));
    assert(hasNote(src, "paleta: 16 kolorow (assets/palette.json)"));
    assert(hasNote(src, "sprite'y: assets/sprites.png + assets/sprites.json"));
    assert(hasNote(src, "mapy: 1"));
    assert(hasNote(src, "dzwieki: 2"));
    assert(hasNote(src, "zapisy: bravo_saves/dev.dev-test/saves.txt"));
  }

  // ---- a script inside the project gets the same project, palette and save slot.
  {
    GameSource src;
    std::string err;
    assert(loadDevGame((proj / "src" / "alt.es").string(), src, err));
    assert(src.kind == GameKind::DevProject);
    assert(src.pkg.title == "Dev Test");
    assert(src.pkg.id == "dev.dev-test");
    assert(src.pkg.entrySource == "let alt = 1\n");
    assert(src.pkg.palette[2].r == 0xB7);
    assert(src.pkg.binaryFiles.count("assets/audio/win.wav") == 1);
    assert(hasNote(src, "tryb deweloperski"));
    // errors carry the script the user ran (BravoGE jumps to that file)
    assert(src.pkg.entryPath.find("alt.es") != std::string::npos);
  }

  // ---- a loose script gets the default palette and its own save slot.
  {
    GameSource src;
    std::string err;
    assert(loadDevGame((base / "loose.es").string(), src, err));
    assert(src.kind == GameKind::LooseScript);
    assert(src.pkg.title == "loose");
    assert(src.pkg.id.rfind("dev.loose-loose-", 0) == 0);
    assert(src.pkg.palette[2].r == kTestPalette[2].r);
    assert(src.pkg.binaryFiles.empty() && src.pkg.extraFiles.empty());
    assert(hasNote(src, "zapisy: bravo_saves/dev.loose-loose-"));
    assert(!hasNote(src, "tryb deweloperski"));
  }

  // ---- errors and warnings
  {
    GameSource src;
    std::string err;
    // not a project folder
    assert(!loadDevGame((base / "not_a_project").string(), src, err));
    assert(err.find("bravo.project.json") != std::string::npos);
    // does not exist at all
    assert(!loadDevGame((base / "nothing_here").string(), src, err));
    assert(err.find("nie ma takiego pliku") != std::string::npos);
    // manifest with an unreadable palette is located
    const fs::path badpal = base / "badpal";
    writeText(badpal / "bravo.project.json", kManifest);
    writeText(badpal / "assets" / "palette.json", R"(["#171A21","oops"])");
    writeText(badpal / "src" / "main.es", kScript);
    assert(!loadDevGame(badpal.string(), src, err));
    assert(err.find("palette") != std::string::npos);
    assert(err.find("palette.json") != std::string::npos);
    // manifest without its entry file
    const fs::path noentry = base / "noentry";
    writeText(noentry / "bravo.project.json", kManifest);
    assert(!loadDevGame(noentry.string(), src, err));
    assert(err.find("bravo.project.json") != std::string::npos);
    // manifest pointing at another entry and palette path
    const fs::path custom = base / "custom";
    writeText(custom / "bravo.project.json",
              R"({"format":"bravoge-project","format_version":1,"name":"Custom","entry":"game/start.es","assets":{"palette":"art/pal.json"}})");
    writeText(custom / "art" / "pal.json", kPalette);
    writeText(custom / "game" / "start.es", "let c = 1\n");
    assert(loadDevGame(custom.string(), src, err));
    assert(src.pkg.entrySource == "let c = 1\n");
    assert(src.pkg.id == "dev.Custom");
    assert(src.pkg.palette[2].g == 0xF3);
    // missing palette -> default palette with a warning, still runnable
    const fs::path nopal = base / "nopal";
    writeText(nopal / "bravo.project.json", kManifest);
    writeText(nopal / "src" / "main.es", kScript);
    assert(loadDevGame(nopal.string(), src, err));
    assert(src.pkg.palette[2].r == kTestPalette[2].r);
    assert(hasWarning(src, "brak pliku palety"));
    // a half sprite pair -> warning, nothing half-loaded
    const fs::path halfspr = base / "halfspr";
    writeText(halfspr / "bravo.project.json", kManifest);
    writeText(halfspr / "assets" / "palette.json", kPalette);
    writeBytes(halfspr / "assets" / "sprites.png", "PNGDATA");
    writeText(halfspr / "src" / "main.es", kScript);
    assert(loadDevGame(halfspr.string(), src, err));
    assert(hasWarning(src, "brakuje assets/sprites.json"));
    assert(src.pkg.binaryFiles.count("assets/sprites.png") == 0);
    // broken manifest inside a project found from its script
    const fs::path badman = base / "badman";
    writeText(badman / "bravo.project.json", "{ not json");
    writeText(badman / "src" / "main.es", kScript);
    assert(!loadDevGame((badman / "src" / "main.es").string(), src, err));
    assert(err.find("bravo.project.json") != std::string::npos);
  }

  fs::remove_all(base, ec);
  std::cout << "dev_project_test: PASS\n";
  return 0;
}
