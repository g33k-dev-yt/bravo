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
//   bravo --check <brv|folder|script>      -> validate without opening a window
//   bravo --shot out.ppm <game> [--steps=N] -> headless PPM frame capture
//   bravo --version                        -> print the runtime version
//
// Fixed 60 Hz simulation step (dt = 1/60); rendering decoupled.
// Close with window X or Esc.
#include "framebuffer.h"
#include "game_loader.h"
#include "game_runner.h"
#include "input.h"
#include "launcher.h"
#include "palette.h"
#include "sdl_audio.h"
#include "vm.h"
#include <SDL.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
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

struct ShotHost : bravo::GameHost {
  std::mt19937 rng{77};
  std::uniform_real_distribution<double> dist{0.0, 1.0};
  std::string lang = "en";
  // Headless shots and checks never touch real player saves: keep them in
  // memory so a game-over screen still runs its save_set calls.
  std::map<std::string, bravo::Value> saveVals;
  double random01() override { return dist(rng); }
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

// Headless snapshot: run N fixed steps then write a PPM of the frame.
bool writePpm(const std::string& path, const bravo::Framebuffer& fb,
              const bravo::Palette& pal) {
  std::ofstream f(path, std::ios::binary);
  if (!f) return false;
  f << "P6\n" << bravo::Framebuffer::kWidth << " " << bravo::Framebuffer::kHeight << "\n255\n";
  for (auto idx : fb.pixels) {
    auto c = pal[idx];
    char rgb[3] = {static_cast<char>(c.r), static_cast<char>(c.g), static_cast<char>(c.b)};
    f.write(rgb, 3);
  }
  return static_cast<bool>(f);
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
  bravo::Value out;
  std::string e2;
  if (ls.vm->hasFunction("init") &&
      !ls.vm->callFunction("init", {}, out, e2)) {
    std::cerr << "Bravo: init: " << e2 << "\n";
    delete ls.vm;
    return 1;
  }
  for (int s = 0; s < steps; ++s) {
    in.beginStep(bravo::Buttons{});
    host.camX = 0;
    host.camY = 0;
    if (ls.vm->hasFunction("update") &&
        !ls.vm->callFunction("update", {bravo::Value::number(1.0 / 60.0)}, out, e2)) {
      std::cerr << "Bravo: update: " << e2 << "\n";
      delete ls.vm;
      return 1;
    }
  }
  if (ls.vm->hasFunction("draw") && !ls.vm->callFunction("draw", {}, out, e2)) {
    std::cerr << "Bravo: draw: " << e2 << "\n";
    delete ls.vm;
    return 1;
  }
  bool ok = writePpm(shotPath, fb, src.pkg.palette);
  for (const auto& line : host.logs) std::cout << "Bravo: log: " << line << "\n";
  delete ls.vm;
  if (!ok) {
    std::cerr << "Bravo: nie moge zapisac " << shotPath << "\n";
    return 1;
  }
  std::cout << "Bravo: zapisano " << shotPath << "\n";
  return 0;
}

// Validates a game without opening a window: package or project structure,
// palette, sprites, maps, sounds and the EasyScript itself (lexer, parser and
// top-level code). Exit code 0 = ready to run, 1 = at least one problem.
int runCheck(const std::string& gamePath) {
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
} // namespace

int SDL_main(int argc, char** argv);
#if !defined(_WIN32)
int main(int argc, char** argv) { return SDL_main(argc, argv); }
#endif

int SDL_main(int argc, char** argv) {
  std::string shotPath, runPath;
  int shotSteps = 30;
  bool check = false, version = false, devMissingPath = false;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a == "--shot" && i + 1 < argc) shotPath = argv[++i];
    else if (a.rfind("--steps=", 0) == 0) shotSteps = std::atoi(a.c_str() + 8);
    else if (a == "--steps" && i + 1 < argc) shotSteps = std::atoi(argv[++i]);
    else if (a == "--check") check = true;
    else if (a == "--version" || a == "-v") version = true;
    else if (a == "--dev") {
      // Development mode is also what a project folder or a script inside a
      // project gets automatically; --dev just states it explicitly.
      if (i + 1 < argc) runPath = argv[++i];
      else devMissingPath = true;
    } else if (!a.empty() && a[0] != '-') runPath = a;
  }
  hideOwnConsole(version || devMissingPath || check || !shotPath.empty());
  if (version) {
    std::cout << "Bravo " << BRAVO_VERSION << " - A Moron Bytes Game Studio Product\n";
    std::cout.flush();
    return 0;
  }
  if (devMissingPath) {
    std::cerr << "Bravo: --dev wymaga sciezki do projektu lub skryptu\n";
    return 1;
  }
  if (!shotPath.empty()) return runShot(shotPath, runPath, shotSteps);
  if (check) {
    if (runPath.empty()) {
      std::cerr << "Bravo: --check wymaga sciezki do gry (.brv, katalog projektu lub skrypt .es)\n";
      return 1;
    }
    return runCheck(runPath);
  }
  if (!runPath.empty()) return bravo::runGame(runPath);
  return bravo::runLauncherLoop();
}
