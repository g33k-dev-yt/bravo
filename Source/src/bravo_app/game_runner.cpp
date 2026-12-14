#include "game_runner.h"
#include "framebuffer.h"
#include "game_library.h"
#include "input.h"
#include "library.h"
#include "package_loader.h"
#include "palette.h"
#include "png_loader.h"
#include "save_store.h"
#include "sdl_audio.h"
#include "sdl_window.h"
#include "vm.h"
#include <SDL.h>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace bravo {
namespace {
struct AppHost : GameHost {
  std::mt19937 rng{std::random_device{}()};
  std::uniform_real_distribution<double> dist{0.0, 1.0};
  SdlAudio* audio = nullptr;
  SaveStore* saves = nullptr;
  std::string lang = "en";
  double random01() override { return dist(rng); }
  std::string language() const override { return lang; }
  bool randomSeed(double seed) override {
    rng.seed(static_cast<std::mt19937::result_type>(seed));
    return true;
  }
  bool playSound(const std::string& id) override { return audio && audio->play(id); }
  void stopAudio() override { if (audio) audio->stop(); }
  Value saveGet(const std::string& key, const Value& fb) override {
    return saves ? saves->get(key, fb) : fb;
  }
  bool saveSet(const std::string& key, const Value& v) override {
    if (!saves) return false;
    saves->set(key, v);
    return saves->save();
  }
};

bool endsWith(const std::string& s, const std::string& suf) {
  return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}
std::string readFile(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  std::ostringstream ss;
  ss << f.rdbuf();
  return ss.str();
}
} // namespace

int runGame(const std::string& path) {
  Framebuffer fb;
  InputState input;
  AppHost host;
  host.fb = &fb;
  host.input = &input;

  GamePackage pkg;
  SdlAudio audio;
  SpriteSheet sheet;
  std::map<std::string, TileMap> tileMaps;
  SaveStore* saveStore = nullptr;
  std::string scriptSource, scriptName = "src/main.es";
  std::string err;

  // Same language as the launcher, so bundled games can speak EN or PL.
  {
    LauncherState state;
    std::string stateErr;
    if (state.load(defaultLauncherStatePath(), stateErr)) host.lang = state.language();
    if (const char* env = std::getenv("BRAVO_LANG")) {
      if (*env) host.lang = env; // testing / manual override
    }
  }

  if (endsWith(path, ".brv")) {
    if (!loadBrvPackage(path, pkg, err)) {
      std::cerr << "Bravo: " << err << "\n";
      return 1;
    }
    scriptSource = pkg.entrySource;
    scriptName = pkg.entryPath;
    fb.clear(kDefaultBg);

    std::string audioErr;
    if (audio.init(audioErr)) {
      host.audio = &audio;
      for (auto& [name, bytes] : pkg.binaryFiles) {
        if (endsWith(name, ".wav")) audio.addSound(name.substr(0, name.size() - 4), bytes);
      }
    }
    auto pit = pkg.binaryFiles.find("assets/sprites.png");
    auto jit = pkg.extraFiles.find("assets/sprites.json");
    if (pit != pkg.binaryFiles.end() && jit != pkg.extraFiles.end()) {
      std::string perr;
      if (decodeIndexedPng(pit->second, sheet, perr) &&
          loadSpritesJson(jit->second, sheet, perr)) {
        host.sprites = &sheet;
      } else {
        std::cerr << "Bravo: zasoby sprite'ow: " << perr << "\n";
      }
    }
    for (auto& [name, text] : pkg.extraFiles) {
      if (name.rfind("assets/maps/", 0) == 0 && endsWith(name, ".json")) {
        TileMap m;
        std::string merr;
        if (loadMapJson(text, m, merr)) {
          std::string id = name.substr(std::string("assets/maps/").size());
          tileMaps[id.substr(0, id.size() - 5)] = std::move(m);
        } else {
          std::cerr << "Bravo: " << merr << "\n";
        }
      }
    }
    if (!tileMaps.empty()) host.maps = &tileMaps;

    saveStore = new SaveStore("bravo_saves", pkg.id);
    saveStore->load();
    host.saves = saveStore;
  } else {
    scriptSource = readFile(path);
    if (scriptSource.empty()) {
      std::cerr << "Bravo: nie udalo sie wczytac pliku: " << path << "\n";
      return 1;
    }
    scriptName = path;
  }

  auto ls = loadScript(scriptSource, scriptName, host);
  if (!ls.ok) {
    std::cerr << "Bravo: " << ls.error << "\n";
    delete ls.vm;
    delete saveStore;
    return 1;
  }
  VM* vm = ls.vm;
  // The game may declare a bigger per-frame budget than the 1M default.
  if (pkg.instrLimit > 0) vm->setInstructionLimit(pkg.instrLimit);
  if (const char* lim = std::getenv("BRAVO_INSTR_LIMIT")) {
    long long v = std::atoll(lim);
    if (v > 0) vm->setInstructionLimit(v);
  }

  SdlWindow win;
  if (!win.init(err)) {
    std::cerr << "Bravo: SDL init failed: " << err << "\n";
    delete vm;
    delete saveStore;
    return 1;
  }
  if (!pkg.title.empty()) win.setTitle(pkg.title + " \u2014 Bravo");
  std::cout << "Bravo: gra \"" << (pkg.title.empty() ? path : pkg.title) << "\"\n";

  auto callFn = [&](const char* name, Value arg) -> bool {
    Value out;
    std::string e;
    std::vector<Value> args;
    if (std::string(name) == "update") args.push_back(arg);
    if (!vm->hasFunction(name)) return true;
    if (!vm->callFunction(name, args, out, e)) {
      std::cerr << "Bravo: blad wykonania w " << name << "(): " << e << "\n";
      return false;
    }
    return true;
  };

  if (!callFn("init", Value::nil())) { win.shutdown(); delete vm; delete saveStore; return 1; }

  const double kDt = 1.0 / 60.0;
  auto last = std::chrono::steady_clock::now();
  double acc = 0.0;
  bool running = true;
  while (running) {
    running = win.pollEvents();
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - last).count();
    last = now;
    if (elapsed > 0.25) elapsed = 0.25;
    acc += elapsed;
    int steps = 0;
    while (acc >= kDt && steps < 5) {
      input.beginStep(win.buttons());
      win.consumePresses(); // the step saw the tap; do not replay it next step
      host.camX = 0; host.camY = 0;
      if (!callFn("update", Value::number(kDt))) { running = false; break; }
      acc -= kDt;
      steps++;
    }
    if (acc >= kDt) acc = 0;
    if (running) {
      if (!callFn("draw", Value::nil())) running = false;
      win.present(fb, pkg.palette);
    }
    SDL_Delay(1);
  }

  callFn("shutdown", Value::nil());
  win.shutdown();
  audio.shutdown();
  delete saveStore;
  delete vm;
  return 0;
}

} // namespace bravo
