// Bravo - A Moron Bytes Game Studio Product
// Runtime + launcher of the Bravo Virtual Console.
//
// Usage:
//   bravo                                  -> launcher (library UI, last played games)
//   bravo game.brv                         -> run a .brv package directly (EasyScript)
//   bravo <project-folder>                 -> run a BravoGE project in development mode
//   bravo game.es                          -> run a script; inside a BravoGE project the
//                                             project's assets and dev saves are used
//   bravo --dev <folder|script>            -> the same, stated explicitly
//   bravo --check <brv|folder|script>      -> validate without opening a window;
//                                             a folder without bravo.project.json
//                                             is checked as a library of *.brv
//   bravo --format <script.es> [--write]   -> print the canonically formatted
//                                             script (--write updates the file)
//   bravo --shot out.ppm <game> [--steps=N] -> headless PPM frame capture
//   bravo --version                        -> print the runtime version
//
// In a game: F3 = debug overlay, F12 = screenshot to bravo_data/screenshots/.
// Set BRAVO_TIMING=1 to print startup timing; BRAVO_DEBUG=1 starts with the
// debug overlay on; BRAVO_MEMORY=1 prints cover-cache and memory numbers;
// BRAVO_SEED=N fixes the initial random seed; BRAVO_PROFILE=1 prints VM
// profile counters when the run ends.
//
// Fixed 60 Hz simulation step (dt = 1/60); rendering decoupled.
// Close with window X or Esc.
#include "atomic_write.h"
#include "format_es.h"
#include "framebuffer.h"
#include "game_loader.h"
#include "game_runner.h"
#include "input.h"
#include "launcher.h"
#include "palette.h"
#include "random_gen.h"
#include "screenshot.h"
#include "sdl_audio.h"
#include "startup_timer.h"
#include "vm.h"
#include <SDL.h>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {
// Windows: bravo.exe is a console program so --check / --version print and
// return an exit code straight to the shell. When a game or the launcher is
// opened by double-clicking, Windows gives it a console of its own; hide that
// window so the player only sees the game. A console shared with a shell is
// left alone.
void hideOwnConsole(bool cliMode) {
#ifdef _WIN32
  if (cliMode) return;
  if (const HWND console = GetConsoleWindow()) {
    DWORD pids[4];
    if (GetConsoleProcessList(pids, 4) == 1) ShowWindow(console, SW_HIDE);
  }
#else
  (void)cliMode;
#endif
}

bool wantProfile() {
  const char* p = std::getenv("BRAVO_PROFILE");
  return p && *p && !(p[0] == '0' && p[1] == '\0');
}

struct ShotHost : bravo::GameHost {
  // E12: shared RandomGen; --shot stays deterministic (seed 77 unless
  // BRAVO_SEED overrides it).
  bravo::RandomGen rng{bravo::seedFromEnvironment(bravo::RandomGen::kDefaultSeed)};
  std::string lang = "en";
  // Headless shots and checks never touch real player saves: keep them in
  // memory so a game-over screen still runs its save_set calls.
  std::map<std::string, bravo::Value> saveVals;
  double random01() override { return rng.next(); }
  // B13: --shot/--check follow random_seed() like the real runtime; the default
  // seed 77 plus a fixed step count makes the captured frame reproducible.
  bool randomSeed(double seed) override { return rng.seed(seed); }
  std::string language() const override { return lang; }
  // Headless snapshots have no audio device; a sound must not abort the run.
  bool playSound(const std::string& id) override { (void)id; return true; }
  bravo::Value saveGet(const std::string& key, const bravo::Value& fallback) override {
    auto it = saveVals.find(key);
    return it == saveVals.end() ? fallback : it->second;
  }
  bool saveSet(const std::string& key, const bravo::Value& v) override {
    saveVals[key] = v;
    return true;
  }
};

// Debug/test helper for --shot: BRAVO_SHOT_SCRIPT="20:a;15:right.a;60:" holds
// the listed buttons for that many frames (segments end with ';', buttons in a
// segment are separated by '.' or '+'). Missing frames are idle, so a script
// can be shorter than --steps.
std::vector<bravo::Buttons> parseShotScript(const char* text, int steps) {
  std::vector<bravo::Buttons> out(static_cast<size_t>(steps));
  if (!text) return out;
  int frame = 0;
  std::string s(text);
  size_t pos = 0;
  while (pos <= s.size() && frame < steps) {
    size_t end = s.find(';', pos);
    if (end == std::string::npos) end = s.size();
    const std::string seg = s.substr(pos, end - pos);
    pos = end + 1;
    const size_t colon = seg.find(':');
    const int n = std::atoi(seg.substr(0, colon).c_str());
    bravo::Buttons b;
    if (colon != std::string::npos) {
      std::string names = seg.substr(colon + 1);
      for (char& c : names) if (c == '.') c = ' ';
      std::istringstream ns(names);
      std::string name;
      while (ns >> name) {
        bravo::Button btn;
        if (bravo::buttonFromName(name, btn)) b.set(btn, true);
      }
    }
    for (int i = 0; i < n && frame < steps; ++i) out[static_cast<size_t>(frame++)] = b;
    if (end == s.size()) break;
  }
  return out;
}

int runShot(const std::string& shotPath, const std::string& gamePath, int steps) {
  if (gamePath.empty()) {
    std::cerr << "Bravo: brak gry dla --shot\n";
    return 1;
  }
  bravo::GameSource src;
  std::string e;
  if (!bravo::loadGameSource(gamePath, src, e)) {
    std::cerr << "Bravo: " << e << "\n";
    return 1;
  }
  for (const auto& note : src.notes) std::cout << "Bravo: " << note << "\n";
  for (const auto& warning : src.warnings) std::cerr << "Bravo: " << warning << "\n";

  bravo::Framebuffer fb;
  bravo::InputState in;
  ShotHost host;
  host.fb = &fb;
  host.input = &in;
  if (const char* lang = std::getenv("BRAVO_LANG")) host.lang = lang;

  // Assets must be live headlessly too, otherwise draw() has nothing to show.
  bravo::SpriteSheet sheet;
  std::map<std::string, bravo::TileMap> maps;
  std::vector<std::string> assetProblems;
  bravo::attachGameAssets(src.pkg, host, sheet, maps, assetProblems);
  for (const auto& problem : assetProblems) std::cerr << "Bravo: " << problem << "\n";

  auto ls = bravo::loadScript(src.pkg.entrySource, src.pkg.entryPath, host);
  if (!ls.ok) {
    std::cerr << "Bravo: " << ls.error << "\n";
    delete ls.vm;
    return 1;
  }
  // The game may declare a bigger per-frame budget than the manifest.
  if (src.pkg.instrLimit > 0) ls.vm->setInstructionLimit(src.pkg.instrLimit);
  // Test/debug knob wins over the manifest: engine benchmarks need more than
  // one frame's budget.
  if (const char* lim = std::getenv("BRAVO_INSTR_LIMIT")) {
    long long v = std::atoll(lim);
    if (v > 0) ls.vm->setInstructionLimit(v);
  }
  auto reportProfile = [&] {
    if (wantProfile()) std::cout << "Bravo: profile: " << ls.vm->profileLine() << "\n";
  };
  bravo::Value out;
  std::string e2;
  if (ls.vm->hasFunction("init") &&
      !ls.vm->callFunction("init", {}, out, e2)) {
    std::cerr << "Bravo: " << bravo::formatCallbackError("init", e2) << "\n";
    reportProfile();
    delete ls.vm;
    return 1;
  }
  const std::vector<bravo::Buttons> shotScript =
      parseShotScript(std::getenv("BRAVO_SHOT_SCRIPT"), steps);
  for (int s = 0; s < steps; ++s) {
    in.beginStep(shotScript[static_cast<size_t>(s)]);
    host.camX = 0;
    host.camY = 0;
    if (ls.vm->hasFunction("update") &&
        !ls.vm->callFunction("update", {bravo::Value::number(1.0 / 60.0)}, out, e2)) {
      std::cerr << "Bravo: " << bravo::formatCallbackError("update", e2) << "\n";
      reportProfile();
      delete ls.vm;
      return 1;
    }
  }
  if (ls.vm->hasFunction("draw") && !ls.vm->callFunction("draw", {}, out, e2)) {
    std::cerr << "Bravo: " << bravo::formatCallbackError("draw", e2) << "\n";
    reportProfile();
    delete ls.vm;
    return 1;
  }
  bool ok = bravo::writePpm(shotPath, fb, src.pkg.palette);
  for (const auto& line : host.logs) std::cout << "Bravo: log: " << line << "\n";
  reportProfile();
  delete ls.vm;
  if (!ok) {
    std::cerr << "Bravo: nie moge zapisac " << shotPath << "\n";
    return 1;
  }
  std::cout << "Bravo: zapisano " << shotPath << "\n";
  return 0;
}

// E6: canonical formatter CLI. Without --write prints the formatted script to
// stdout; with --write replaces the file atomically.
int runFormat(const std::string& path, bool write) {
  if (path.empty()) {
    std::cerr << "Bravo: --format wymaga sciezki do pliku .es\n";
    return 1;
  }
  std::string source;
  {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
      std::cerr << "Bravo: nie udalo sie wczytac pliku: " << path << "\n";
      return 1;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    source = ss.str();
  } // close the input before replacing the file (Windows locks open files)
  const std::string formatted = bravo::formatEasyScript(source);
  if (write) {
    std::string err;
    if (!bravo::writeFileAtomic(path, formatted, &err)) {
      std::cerr << "Bravo: nie udalo sie zapisac pliku: " << path
                << (err.empty() ? "" : " (" + err + ")") << "\n";
      return 1;
    }
    std::cout << "Bravo: zapisano " << path << "\n";
    return 0;
  }
  std::cout << formatted;
  std::cout.flush();
  return 0;
}

// Validates a game without opening a window: package or project structure,
// palette, sprites, maps, sounds and the EasyScript itself (lexer, parser and
// top-level code). Exit code 0 = ready to run, 1 = at least one problem.
int checkOne(const std::string& gamePath) {
  bravo::GameSource src;
  std::string e;
  if (!bravo::loadGameSource(gamePath, src, e)) {
    std::cerr << "Bravo: " << e << "\n";
    std::cerr.flush();
    return 1;
  }
  for (const auto& note : src.notes) std::cout << "Bravo: " << note << "\n";
  int problems = 0;
  for (const auto& warning : src.warnings) {
    std::cerr << "Bravo: " << warning << "\n";
    ++problems;
  }

  bravo::Framebuffer fb;
  bravo::InputState in;
  ShotHost host;
  host.fb = &fb;
  host.input = &in;
  if (const char* lang = std::getenv("BRAVO_LANG")) host.lang = lang;

  bravo::SpriteSheet sheet;
  std::map<std::string, bravo::TileMap> maps;
  std::vector<std::string> assetProblems;
  bravo::attachGameAssets(src.pkg, host, sheet, maps, assetProblems);
  for (const auto& problem : assetProblems) {
    std::cerr << "Bravo: " << problem << "\n";
    ++problems;
  }

  // Sound slots are parsed but never played, so no audio device is needed.
  bravo::SdlAudio audio;
  for (const auto& bad : bravo::registerGameSounds(src.pkg, audio)) {
    std::cerr << "Bravo: dzwiek \"" << bad << "\": nieprawidlowy plik WAV\n";
    ++problems;
  }

  auto ls = bravo::loadScript(src.pkg.entrySource, src.pkg.entryPath, host);
  if (!ls.ok) {
    std::cerr << "Bravo: " << ls.error << "\n";
    std::cerr.flush();
    delete ls.vm;
    return 1;
  }
  delete ls.vm;
  for (const auto& line : host.logs) std::cout << "Bravo: log: " << line << "\n";

  const std::string title = src.pkg.title.empty() ? gamePath : src.pkg.title;
  if (problems > 0) {
    std::cerr << "Bravo: sprawdzono \"" << title << "\" - " << problems << " problem(ow)\n";
    std::cerr.flush();
    return 1;
  }
  std::cout << "Bravo: sprawdzono \"" << title << "\" - brak bledow, gra gotowa do uruchomienia\n";
  std::cout.flush();
  return 0;
}

bool isBrvFile(const std::filesystem::path& p) {
  std::string ext = p.extension().string();
  for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return ext == ".brv";
}

// B2: --check on a folder of .brv packages (a folder with bravo.project.json is
// a BravoGE project and goes through checkOne instead). Every package is
// checked; a failure in one does not stop the rest.
int checkBrvFolder(const std::string& folder) {
  namespace fs = std::filesystem;
  std::error_code ec;
  std::vector<fs::path> files;
  for (auto it = fs::directory_iterator(folder, ec);
       !ec && it != fs::directory_iterator(); it.increment(ec)) {
    if (it->is_regular_file() && isBrvFile(it->path())) files.push_back(it->path());
  }
  std::sort(files.begin(), files.end());
  if (files.empty()) {
    std::cerr << "Bravo: brak plikow .brv w folderze \"" << folder
              << "\" (ani bravo.project.json / manifest.json)\n";
    std::cerr.flush();
    return 1;
  }
  int ok = 0, bad = 0;
  const int n = static_cast<int>(files.size());
  for (int i = 0; i < n; ++i) {
    std::cout << "Bravo: [" << (i + 1) << "/" << n << "] " << files[static_cast<size_t>(i)].filename().string() << "\n";
    std::cout.flush();
    if (checkOne(files[static_cast<size_t>(i)].string()) == 0) ++ok;
    else ++bad;
  }
  if (bad > 0) {
    std::cerr << "Bravo: sprawdzono folder \"" << folder << "\" - " << n << " gier: "
              << ok << " ok, " << bad << " z bledami\n";
    std::cerr.flush();
    return 1;
  }
  std::cout << "Bravo: sprawdzono folder \"" << folder << "\" - " << n << " gier: "
            << ok << " ok, 0 z bledami\n";
  std::cout.flush();
  return 0;
}

int runCheck(const std::string& gamePath) {
  namespace fs = std::filesystem;
  std::error_code ec;
  // A dev project (BravoGE bravo.project.json or the older manifest.json) is
  // checked as one game; any other folder is treated as a library of *.brv.
  const fs::path dir(gamePath);
  if (fs::is_directory(dir, ec) && !fs::exists(dir / "bravo.project.json", ec) &&
      !fs::exists(dir / "manifest.json", ec)) {
    return checkBrvFolder(gamePath);
  }
  return checkOne(gamePath);
}
} // namespace

int SDL_main(int argc, char** argv);
#if !defined(_WIN32)
int main(int argc, char** argv) { return SDL_main(argc, argv); }
#endif

int SDL_main(int argc, char** argv) {
  bravo::StartupTimer startup;
  std::string shotPath, runPath;
  int shotSteps = 30;
  bool check = false, version = false, devMissingPath = false;
  bool format = false, formatWrite = false;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a == "--shot" && i + 1 < argc) shotPath = argv[++i];
    else if (a.rfind("--steps=", 0) == 0) shotSteps = std::atoi(a.c_str() + 8);
    else if (a == "--steps" && i + 1 < argc) shotSteps = std::atoi(argv[++i]);
    else if (a == "--check") check = true;
    else if (a == "--format") format = true;
    else if (a == "--write") formatWrite = true;
    else if (a == "--version" || a == "-v") version = true;
    else if (a == "--dev") {
      // Development mode is also what a project folder or a script inside a
      // project gets automatically; --dev just states it explicitly.
      if (i + 1 < argc) runPath = argv[++i];
      else devMissingPath = true;
    } else if (!a.empty() && a[0] != '-') runPath = a;
  }
  startup.mark("args");
  hideOwnConsole(version || devMissingPath || check || format || !shotPath.empty());
  if (formatWrite && !format) {
    std::cerr << "Bravo: --write dziala tylko z --format\n";
    return 1;
  }
  if (format) {
    const int rc = runFormat(runPath, formatWrite);
    startup.mark("format");
    bravo::printStartupTiming("format", startup);
    return rc;
  }
  if (version) {
    std::cout << "Bravo " << BRAVO_VERSION << " - A Moron Bytes Game Studio Product\n";
    std::cout.flush();
    bravo::printStartupTiming("cli", startup);
    return 0;
  }
  if (devMissingPath) {
    std::cerr << "Bravo: --dev wymaga sciezki do projektu lub skryptu\n";
    return 1;
  }
  if (!shotPath.empty()) {
    const int rc = runShot(shotPath, runPath, shotSteps);
    startup.mark("shot");
    bravo::printStartupTiming("shot", startup);
    return rc;
  }
  if (check) {
    if (runPath.empty()) {
      std::cerr << "Bravo: --check wymaga sciezki do gry (.brv, katalog gier, katalog projektu lub skrypt .es)\n";
      return 1;
    }
    const int rc = runCheck(runPath);
    startup.mark("check");
    bravo::printStartupTiming("check", startup);
    return rc;
  }
  if (!runPath.empty()) return bravo::runGame(runPath);
  return bravo::runLauncherLoop();
}
