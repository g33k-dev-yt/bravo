// Bravo â€” A Moron Bytes Game Studio Product
// Runtime + launcher of the Bravo Virtual Console.
//
// Usage:
//   bravo                    -> launcher (library UI, last played games)
//   bravo game.brv           -> run a .brv package directly (EasyScript)
//   bravo game.es            -> run a loose EasyScript file (dev convenience)
//   bravo --shot out.ppm g.brv [--steps=N]  -> headless PPM frame capture
//
// Fixed 60 Hz simulation step (dt = 1/60); rendering decoupled.
// Close with window X or Esc.
#include "framebuffer.h"
#include "game_runner.h"
#include "input.h"
#include "launcher.h"
#include "package_loader.h"
#include "palette.h"
#include "png_loader.h"
#include "vm.h"
#include <SDL.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <vector>

namespace {
struct ShotHost : bravo::GameHost {
  std::mt19937 rng{77};
  std::uniform_real_distribution<double> dist{0.0, 1.0};
  std::string lang = "en";
  // Headless shots never touch real player saves: keep them in memory so a
  // game-over screen still runs its save_set calls.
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

bool endsWith(const std::string& s, const std::string& suf) {
  return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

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
  bravo::GamePackage p;
  std::string e;
  if (gamePath.empty() || !bravo::loadBrvPackage(gamePath, p, e)) {
    std::cerr << "Bravo: " << (gamePath.empty() ? "brak gry dla --shot" : e) << "\n";
    return 1;
  }
  bravo::Framebuffer fb;
  bravo::InputState in;
  ShotHost host;
  host.fb = &fb;
  host.input = &in;
  if (const char* lang = std::getenv("BRAVO_LANG")) host.lang = lang;

  // Assets must be live headlessly too, otherwise draw() has nothing to show.
  bravo::SpriteSheet sheet;
  std::map<std::string, bravo::TileMap> maps;
  {
    auto pit = p.binaryFiles.find("assets/sprites.png");
    auto jit = p.extraFiles.find("assets/sprites.json");
    if (pit != p.binaryFiles.end() && jit != p.extraFiles.end()) {
      std::string perr;
      if (bravo::decodeIndexedPng(pit->second, sheet, perr) &&
          bravo::loadSpritesJson(jit->second, sheet, perr)) {
        host.sprites = &sheet;
      }
    }
    for (auto& [name, text] : p.extraFiles) {
      if (name.rfind("assets/maps/", 0) == 0 && endsWith(name, ".json")) {
        bravo::TileMap m;
        std::string merr;
        if (bravo::loadMapJson(text, m, merr)) {
          std::string id = name.substr(std::string("assets/maps/").size());
          maps[id.substr(0, id.size() - 5)] = std::move(m);
        }
      }
    }
    if (!maps.empty()) host.maps = &maps;
  }

  auto ls = bravo::loadScript(p.entrySource, p.entryPath, host);
  if (!ls.ok) {
    std::cerr << "Bravo: " << ls.error << "\n";
    delete ls.vm;
    return 1;
  }
  // The game may declare a bigger per-frame budget than the 1M default.
  if (p.instrLimit > 0) ls.vm->setInstructionLimit(p.instrLimit);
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
  bool ok = writePpm(shotPath, fb, p.palette);
  for (const auto& line : host.logs) std::cout << line << "\n";
  delete ls.vm;
  if (!ok) {
    std::cerr << "Bravo: nie moge zapisac " << shotPath << "\n";
    return 1;
  }
  std::cout << "Bravo: zapisano " << shotPath << "\n";
  return 0;
}
} // namespace

int SDL_main(int argc, char** argv);
#if !defined(_WIN32)
int main(int argc, char** argv) { return SDL_main(argc, argv); }
#endif

int SDL_main(int argc, char** argv) {
  std::string shotPath, shotGame, runPath;
  int shotSteps = 30;
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--shot" && i + 1 < argc) shotPath = argv[++i];
    else if (a.rfind("--steps=", 0) == 0) shotSteps = std::atoi(a.c_str() + 8);
    else if (a == "--steps" && i + 1 < argc) shotSteps = std::atoi(argv[++i]);
    else if (!a.empty() && a[0] != '-') runPath = a;
  }
  if (!shotPath.empty()) return runShot(shotPath, runPath, shotSteps);
  if (!runPath.empty()) return bravo::runGame(runPath);
  return bravo::runLauncherLoop();
}
