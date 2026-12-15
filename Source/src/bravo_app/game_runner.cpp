#include "game_runner.h"
#include "framebuffer.h"
#include "game_loader.h"
#include "game_library.h"
#include "input.h"
#include "library.h"
#include "palette.h"
#include "save_store.h"
#include "sdl_audio.h"
#include "sdl_window.h"
#include "vm.h"
#include <SDL.h>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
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
} // namespace

int runGame(const std::string& path) {
  Framebuffer fb;
  InputState input;
  AppHost host;
  host.fb = &fb;
  host.input = &input;

  SdlAudio audio;
  SpriteSheet sheet;
  std::map<std::string, TileMap> tileMaps;
  SaveStore* saveStore = nullptr;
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

  // A .brv package, a BravoGE project folder or a loose script: all three end
  // up as the same GamePackage, so the rest of the runtime is shared
  // (docs/05_ARCHITEKTURA.md: one runtime for standalone games and the
  // development preview).
  GameSource src;
  if (!loadGameSource(path, src, err)) {
    std::cerr << "Bravo: " << err << "\n";
    return 1;
  }
  const GamePackage& pkg = src.pkg;
  for (const auto& note : src.notes) std::cout << "Bravo: " << note << "\n";
  for (const auto& warning : src.warnings) std::cerr << "Bravo: " << warning << "\n";
  fb.clear(kDefaultBg);

  // Sounds are registered even when no audio device opens: play() then finds
  // the sound (and stays silent) instead of calling it unknown on a PC without
  // a sound card.
  std::string audioErr;
  if (!audio.init(audioErr)) {
    std::cout << "Bravo: dzwiek niedostepny (" << audioErr << ") - gra bez dzwieku\n";
  }
  host.audio = &audio;
  for (const auto& bad : registerGameSounds(pkg, audio)) {
    std::cerr << "Bravo: dzwiek \"" << bad << "\": nieprawidlowy plik WAV\n";
  }

  std::vector<std::string> assetProblems;
  attachGameAssets(pkg, host, sheet, tileMaps, assetProblems);
  for (const auto& problem : assetProblems) std::cerr << "Bravo: " << problem << "\n";

  // Saves live in bravo_saves/<id>/saves.txt. A development run uses its own
  // slot (dev.<slug>), so it never touches the saves of the exported game.
  saveStore = new SaveStore("bravo_saves", pkg.id);
  saveStore->load();
  host.saves = saveStore;

  // Errors carry the script path the user ran, so BravoGE can jump to the
  // line whether the game came from a package or a project folder.
  auto ls = loadScript(pkg.entrySource, pkg.entryPath, host);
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
  if (!pkg.title.empty()) {
    win.setTitle(pkg.title + (src.kind == GameKind::Package ? " \u2014 Bravo"
                                                            : " \u2014 Bravo (dev)"));
  }
  std::cout << "Bravo: gra \"" << (pkg.title.empty() ? path : pkg.title) << "\"\n";

  // log() is the developer's own output: show it on stdout (and so in
  // BravoGE's Log panel) as soon as it is written.
  size_t logsShown = 0;
  auto flushLogs = [&] {
    bool any = false;
    for (; logsShown < host.logs.size(); ++logsShown) {
      std::cout << "Bravo: log: " << host.logs[logsShown] << "\n";
      any = true;
    }
    if (any) std::cout.flush();
  };

  auto callFn = [&](const char* name, Value arg) -> bool {
    Value out;
    std::string e;
    std::vector<Value> args;
    if (std::string(name) == "update") args.push_back(arg);
    if (!vm->hasFunction(name)) return true;
    if (!vm->callFunction(name, args, out, e)) {
      flushLogs();
      std::cerr << "Bravo: blad wykonania w " << name << "(): " << e << "\n";
      return false;
    }
    flushLogs();
    return true;
  };

  if (!callFn("init", Value::nil())) {
    win.shutdown();
    audio.shutdown();
    delete saveStore;
    delete vm;
    return 1;
  }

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
  flushLogs();
  win.shutdown();
  audio.shutdown();
  delete saveStore;
  delete vm;
  return 0;
}

} // namespace bravo
