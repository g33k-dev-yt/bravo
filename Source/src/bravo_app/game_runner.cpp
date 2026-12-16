#include "game_runner.h"
#include "debug_overlay.h"
#include "framebuffer.h"
#include "game_loader.h"
#include "game_library.h"
#include "input.h"
#include "library.h"
#include "palette.h"
#include "random_gen.h"
#include "save_store.h"
#include "screenshot.h"
#include "sdl_audio.h"
#include "sdl_window.h"
#include "startup_timer.h"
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
bool wantProfileEnv() {
  const char* p = std::getenv("BRAVO_PROFILE");
  return p && *p && !(p[0] == '0' && p[1] == '\0');
}

struct AppHost : GameHost {
  // E12: BRAVO_SEED fixes the initial seed (same sequence every run), otherwise
  // a fresh random_device seed per launch. random_seed() reseeds either way.
  RandomGen rng{seedFromEnvironment(static_cast<std::uint32_t>(std::random_device{}()))};
  SdlAudio* audio = nullptr;
  SaveStore* saves = nullptr;
  std::string lang = "en";
  double random01() override { return rng.next(); }
  std::string language() const override { return lang; }
  bool randomSeed(double seed) override { return rng.seed(seed); }
  bool playSound(const std::string& id) override { return audio && audio->play(id); }
  std::vector<std::string> soundNames() const override {
    return audio ? audio->names() : std::vector<std::string>{};
  }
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
  StartupTimer startup;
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
  startup.mark("load");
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
  {
    // B3: a damaged saves.txt is recovered from saves.txt.bak; tell the player.
    std::string saveNote;
    saveStore->load(&saveNote);
    if (!saveNote.empty()) {
      std::cout << "Bravo: zapisy: " << saveNote << "\n";
      std::cout.flush();
    }
  }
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
  startup.mark("window");
  if (!pkg.title.empty()) {
    win.setTitle(pkg.title + (src.kind == GameKind::Package ? " \u2014 Bravo"
                                                            : " \u2014 Bravo (dev)"));
  }
  // Runtime hook: a game with on_escape() handles Esc itself as its pause/back
  // button (the engine delivers it as Start); other games keep Esc = close.
  win.setEscapeOpensMenu(vm->hasFunction("on_escape"));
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

  bool failed = false;
  bool quitRequested = false;
  auto callFn = [&](const char* name, Value arg) -> bool {
    Value out;
    std::string e;
    std::vector<Value> args;
    if (std::string(name) == "update") args.push_back(arg);
    if (!vm->hasFunction(name)) return true;
    if (!vm->callFunction(name, args, out, e)) {
      flushLogs();
      std::cerr << "Bravo: " << formatCallbackError(name, e) << "\n";
      failed = true;
      return false;
    }
    flushLogs();
    // Runtime hook: update() returning false asks for a clean exit back to the
    // launcher (used by in-game "save and quit" menus).
    if (quitRequested == false && std::string(name) == "update" &&
        out.type == Value::Bool && !out.boolean) {
      quitRequested = true;
      return false;
    }
    return true;
  };

  if (!callFn("init", Value::nil())) {
    win.shutdown();
    audio.shutdown();
    delete saveStore;
    delete vm;
    return 1;
  }

  startup.mark("init");

  // B1: in-game debug overlay. F3 toggles it; BRAVO_DEBUG=1 starts with it on.
  DebugOverlay overlay;
  if (const char* dbg = std::getenv("BRAVO_DEBUG")) {
    overlay.visible = *dbg && !(dbg[0] == '0' && dbg[1] == '\0');
  }
  // Keep the id printable-ASCII so the 3x5 font never shows garbage.
  std::string safeId;
  for (char c : pkg.id) safeId += (static_cast<unsigned char>(c) >= 32 && static_cast<unsigned char>(c) < 127) ? c : '?';
  if (safeId.size() > 24) safeId.resize(24);
  bool firstFrameReported = false;

  const double kDt = 1.0 / 60.0;
  auto last = std::chrono::steady_clock::now();
  double acc = 0.0;
  bool running = true;
  while (running) {
    running = win.pollEvents();
    if (win.takeDebugToggle()) overlay.toggle();
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - last).count();
    last = now;
    const double rawElapsed = elapsed;
    if (elapsed > 0.25) elapsed = 0.25;
    acc += elapsed;
    int steps = 0;
    while (acc >= kDt && steps < 5) {
      input.beginStep(win.buttons());
      win.consumePresses(); // the step saw the tap; do not replay it next step
      host.camX = 0; host.camY = 0;
      if (!callFn("update", Value::number(kDt))) { running = false; break; }
      if (quitRequested) { running = false; break; }
      acc -= kDt;
      steps++;
    }
    if (acc >= kDt) acc = 0;
    if (running) {
      overlay.frame(rawElapsed);
      if (!callFn("draw", Value::nil())) running = false;
    }
    if (running) {
      if (overlay.visible) overlay.draw(fb, "GAME " + safeId + "\nF3 HIDE  F12 SHOT");
      // B4: F12 saves the current frame (with the overlay, as seen on screen).
      if (win.takeScreenshotRequest()) {
        const std::string shotFile = nextScreenshotPath();
        if (writePpm(shotFile, fb, pkg.palette)) {
          std::cout << "Bravo: zrzut ekranu: " << shotFile << "\n";
          std::cout.flush();
        } else {
          std::cerr << "Bravo: nie moge zapisac zrzutu: " << shotFile << "\n";
        }
      }
      win.present(fb, pkg.palette);
      if (!firstFrameReported) {
        startup.mark("first-frame");
        printStartupTiming("game", startup);
        firstFrameReported = true;
      }
    }
    SDL_Delay(1);
  }

  const bool gameFailed = failed;
  callFn("shutdown", Value::nil());
  flushLogs();
  if (wantProfileEnv()) {
    std::cout << "Bravo: profile: " << vm->profileLine() << "\n";
    std::cout.flush();
  }
  win.shutdown();
  audio.shutdown();
  delete saveStore;
  delete vm;
  // B14: a script error is reported as a non-zero exit so the launcher can
  // show its message and keep running.
  return gameFailed ? 1 : 0;
}

} // namespace bravo
