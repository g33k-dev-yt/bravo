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
//   bravo --check --json <target>          -> the same result as JSON (B20);
//                                             --strict makes warnings fail too
//   bravo --self-test                      -> display/input/audio/save check (B21)
//   bravo --import <file.brv>              -> validate and copy a package into the library
//   bravo --import-scan [folder]           -> import every .brv found under folder (default .)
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
#include "game_library.h"
#include "package_loader.h"
#include "game_runner.h"
#include "input.h"
#include "launcher.h"
#include "launcher_log.h"
#include "palette.h"
#include "palette_check.h"
#include "platform_status.h"
#include "random_gen.h"
#include "save_store.h"
#include "screenshot.h"
#include "sdl_audio.h"
#include "sdl_window.h"
#include "startup_timer.h"
#include "vm.h"
#include <SDL.h>
#include <algorithm>
#include <cctype>
#include <chrono>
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
bool gOwnConsole = false; // Windows: started by double-click, we own a hidden console

void hideOwnConsole(bool cliMode) {
#ifdef _WIN32
  if (cliMode) return;
  if (const HWND console = GetConsoleWindow()) {
    DWORD pids[4];
    if (GetConsoleProcessList(pids, 4) == 1) {
      gOwnConsole = true;
      ShowWindow(console, SW_HIDE);
    }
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

// ---- B20: structured result of --check (shared by text and JSON output).
struct CheckIssue {
  std::string severity; // "note" | "warning" | "error"
  std::string message;
  std::string file;
  int line = 0;
  int column = 0;
};
struct CheckReport {
  std::string path;
  std::string title;
  int problems = 0;
  bool ok = true;
  bool loaded = true;
  std::vector<CheckIssue> issues;
  // E35: --check --verbose timings in milliseconds.
  double loadMs = 0.0, scriptMs = 0.0, totalMs = 0.0;
};
struct CheckOptions {
  bool json = false;
  bool strict = false;
  bool verbose = false;
};

std::string jsonEscape(const std::string& in) {
  std::string out;
  out.reserve(in.size() + 8);
  for (const unsigned char c : in) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (c < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof buf, "\\u%04x", c);
          out += buf;
        } else {
          out += static_cast<char>(c);
        }
    }
  }
  return out;
}

std::string jsonIssue(const CheckIssue& i) {
  std::string o = "{\"severity\":\"" + i.severity + "\",\"message\":\"" + jsonEscape(i.message) + "\"";
  if (!i.file.empty()) {
    o += ",\"file\":\"" + jsonEscape(i.file) + "\",\"line\":" + std::to_string(i.line) +
         ",\"column\":" + std::to_string(i.column);
  }
  o += "}";
  return o;
}

// B20: pulls "file:line:col" off the front of a located message so scripts can
// use positions without re-parsing the human text. Messages without a position
// (asset, sound, manifest errors) simply have no file/line/column fields.
void extractPosition(const std::string& msg, std::string& file, int& line, int& col) {
  file.clear();
  line = col = 0;
  const std::string sep = " \xE2\x80\x94 "; // " — "
  const size_t sepPos = msg.find(sep);
  const std::string head = sepPos == std::string::npos ? msg : msg.substr(0, sepPos);
  size_t c2 = head.rfind(':');
  if (c2 == std::string::npos || c2 + 1 >= head.size()) return;
  for (size_t i = c2 + 1; i < head.size(); ++i)
    if (!std::isdigit(static_cast<unsigned char>(head[i]))) return;
  size_t c1 = head.rfind(':', c2 - 1);
  if (c1 == std::string::npos || c1 + 1 >= c2) return;
  for (size_t i = c1 + 1; i < c2; ++i)
    if (!std::isdigit(static_cast<unsigned char>(head[i]))) return;
  std::string f = head.substr(0, c1);
  if (f.empty()) return;
  file = f;
  line = std::atoi(head.c_str() + c1 + 1);
  col = std::atoi(head.c_str() + c2 + 1);
}

void addIssue(CheckReport& rep, const std::string& severity, const std::string& msg,
              const std::string& explicitFile = {}, int explicitLine = 0, int explicitCol = 0) {
  CheckIssue i;
  i.severity = severity;
  i.message = msg;
  if (!explicitFile.empty()) {
    i.file = explicitFile;
    i.line = explicitLine;
    i.column = explicitCol;
  } else {
    extractPosition(msg, i.file, i.line, i.column);
  }
  rep.issues.push_back(std::move(i));
}

// Validates a game without opening a window: package or project structure,
// palette, sprites, maps, sounds and the EasyScript itself (lexer, parser and
// top-level code). Exit code 0 = ready to run, 1 = at least one problem.
int checkOne(const std::string& gamePath, CheckReport& rep, const CheckOptions& opt) {
  using Clock = std::chrono::steady_clock;
  const auto tStart = Clock::now();
  rep.path = gamePath;
  auto msSince = [](Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
  };
  auto out = [&](const std::string& line) { if (!opt.json) std::cout << line << "\n"; };
  auto err = [&](const std::string& line) { if (!opt.json) std::cerr << line << "\n"; };

  bravo::GameSource src;
  std::string e;
  if (!bravo::loadGameSource(gamePath, src, e)) {
    err("Bravo: " + e);
    if (!opt.json) std::cerr.flush();
    rep.loaded = false;
    rep.ok = false;
    rep.problems = 1;
    rep.title = std::filesystem::path(gamePath).filename().string();
    addIssue(rep, "error", e);
    rep.totalMs = msSince(tStart);
    return 1;
  }
  rep.loadMs = msSince(tStart);
  rep.title = src.pkg.title.empty() ? gamePath : src.pkg.title;
  for (const auto& note : src.notes) {
    out("Bravo: " + note);
    addIssue(rep, "note", note);
  }
  int problems = 0;
  for (const auto& warning : src.warnings) {
    err("Bravo: " + warning);
    addIssue(rep, "error", warning);
    ++problems;
  }

  // E34: min_bravo - the oldest runtime the package declares it needs.
  if (!src.pkg.minBravo.empty() &&
      bravo::compareVersionStrings(BRAVO_VERSION, src.pkg.minBravo) < 0) {
    const std::string msg = "manifest: min_bravo " + src.pkg.minBravo +
                            " wymaga Bravo >= " + src.pkg.minBravo + " (to jest " +
                            BRAVO_VERSION + ")";
    err("Bravo: " + msg);
    addIssue(rep, "error", msg);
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
    err("Bravo: " + problem);
    addIssue(rep, "error", problem);
    ++problems;
  }

  // Sound slots are parsed but never played, so no audio device is needed.
  bravo::SdlAudio audio;
  for (const auto& bad : bravo::registerGameSounds(src.pkg, audio)) {
    const std::string msg = "dzwiek \"" + bad + "\": nieprawidlowy plik WAV";
    err("Bravo: " + msg);
    addIssue(rep, "error", msg);
    ++problems;
  }

  // B24: palette indices must stay in 0..255. Only literal colour arguments
  // are checked statically; everything else is validated by colorIdx() at run
  // time. Palette-clean scripts produce no lines here.
  for (const auto& pi : bravo::checkScriptPalette(src.pkg.entrySource, src.pkg.entryPath, 256)) {
    err("Bravo: " + pi.file + ":" + std::to_string(pi.line) + ":" + std::to_string(pi.col) +
        " — " + pi.message);
    addIssue(rep, "error", pi.message, pi.file, pi.line, pi.col);
    ++problems;
  }

  // E33 / E39: deprecated built-in aliases are warnings; --strict promotes
  // them to failures (for CI that wants a clean bill).
  for (const auto& du : bravo::checkScriptDeprecated(src.pkg.entrySource, src.pkg.entryPath)) {
    const std::string where = du.file + ":" + std::to_string(du.line) + ":" + std::to_string(du.col);
    err("Bravo: uwaga: " + where + " — " + du.message);
    addIssue(rep, "warning", du.message, du.file, du.line, du.col);
    if (opt.strict) ++problems;
  }

  const auto tScript = Clock::now();
  auto ls = bravo::loadScript(src.pkg.entrySource, src.pkg.entryPath, host);
  rep.scriptMs = msSince(tScript);
  if (!ls.ok) {
    err("Bravo: " + ls.error);
    if (!opt.json) std::cerr.flush();
    delete ls.vm;
    addIssue(rep, "error", ls.error);
    rep.problems = problems + 1;
    rep.ok = false;
    rep.totalMs = msSince(tStart);
    return 1;
  }
  delete ls.vm;
  for (const auto& line : host.logs) {
    out("Bravo: log: " + line);
    addIssue(rep, "note", "log: " + line);
  }

  rep.problems = problems;
  rep.totalMs = msSince(tStart);
  rep.ok = problems == 0;
  if (opt.verbose) {
    char buf[160];
    std::snprintf(buf, sizeof buf, "Bravo: czas: wczytanie %.1f ms, skrypt %.1f ms, razem %.1f ms",
                  rep.loadMs, rep.scriptMs, rep.totalMs);
    out(buf);
  }
  if (problems > 0) {
    err("Bravo: sprawdzono \"" + rep.title + "\" - " + std::to_string(problems) + " problem(ow)");
    if (!opt.json) std::cerr.flush();
    return 1;
  }
  out("Bravo: sprawdzono \"" + rep.title + "\" - brak bledow, gra gotowa do uruchomienia");
  if (!opt.json) std::cout.flush();
  return 0;
}

bool isBrvFile(const std::filesystem::path& p) {
  std::string ext = p.extension().string();
  for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return ext == ".brv";
}

void printReportJson(const CheckReport& rep, int exitCode) {
  std::string j = "{\"ok\":" + std::string(rep.ok ? "true" : "false") +
                  ",\"exitCode\":" + std::to_string(exitCode) +
                  ",\"path\":\"" + jsonEscape(rep.path) + "\",\"title\":\"" +
                  jsonEscape(rep.title) + "\",\"kind\":\"game\",\"loaded\":" +
                  (rep.loaded ? "true" : "false") +
                  ",\"problems\":" + std::to_string(rep.problems) + ",\"notes\":[";
  bool first = true;
  for (const auto& i : rep.issues) {
    if (i.severity != "note") continue;
    if (!first) j += ",";
    first = false;
    j += "\"" + jsonEscape(i.message) + "\"";
  }
  j += "],\"warnings\":[";
  first = true;
  for (const auto& i : rep.issues) {
    if (i.severity != "warning") continue;
    if (!first) j += ",";
    first = false;
    j += jsonIssue(i);
  }
  j += "],\"errors\":[";
  first = true;
  for (const auto& i : rep.issues) {
    if (i.severity != "error") continue;
    if (!first) j += ",";
    first = false;
    j += jsonIssue(i);
  }
  j += "]";
  if (rep.loaded) {
    char buf[128];
    std::snprintf(buf, sizeof buf, ",\"timings\":{\"loadMs\":%.2f,\"scriptMs\":%.2f,\"totalMs\":%.2f}",
                  rep.loadMs, rep.scriptMs, rep.totalMs);
    j += buf;
  }
  j += "}";
  std::cout << j << "\n";
  std::cout.flush();
}

// B2: --check on a folder of .brv packages (a folder with bravo.project.json is
// a BravoGE project and goes through checkOne instead). Every package is
// checked; a failure in one does not stop the rest.
int checkBrvFolder(const std::string& folder, const CheckOptions& opt) {
  namespace fs = std::filesystem;
  std::error_code ec;
  std::vector<fs::path> files;
  for (auto it = fs::directory_iterator(folder, ec);
       !ec && it != fs::directory_iterator(); it.increment(ec)) {
    if (it->is_regular_file() && isBrvFile(it->path())) files.push_back(it->path());
  }
  std::sort(files.begin(), files.end());
  if (files.empty()) {
    const std::string msg = "brak plikow .brv w folderze \"" + folder +
                            "\" (ani bravo.project.json / manifest.json)";
    if (opt.json) {
      std::cout << "{\"ok\":false,\"exitCode\":1,\"path\":\"" << jsonEscape(folder)
                << "\",\"kind\":\"folder\",\"notes\":[],\"warnings\":[],\"errors\":[{\"severity\":\"error\",\"message\":\""
                << jsonEscape(msg) << "\"}],\"games\":[],\"summary\":{\"total\":0,\"ok\":0,\"failed\":0}}\n";
      std::cout.flush();
    } else {
      std::cerr << "Bravo: " << msg << "\n";
      std::cerr.flush();
    }
    return 1;
  }
  int ok = 0, bad = 0;
  const int n = static_cast<int>(files.size());
  std::vector<CheckReport> reps;
  reps.reserve(files.size());
  for (int i = 0; i < n; ++i) {
    if (!opt.json) {
      std::cout << "Bravo: [" << (i + 1) << "/" << n << "] "
                << files[static_cast<size_t>(i)].filename().string() << "\n";
      std::cout.flush();
    }
    CheckReport rep;
    const int rc = checkOne(files[static_cast<size_t>(i)].string(), rep, opt);
    if (rc == 0) ++ok; else ++bad;
    reps.push_back(std::move(rep));
  }
  if (opt.json) {
    std::cout << "{\"ok\":" << (bad == 0 ? "true" : "false") << ",\"exitCode\":" << (bad == 0 ? 0 : 1)
              << ",\"path\":\"" << jsonEscape(folder) << "\",\"kind\":\"folder\",\"games\":[";
    for (size_t i = 0; i < reps.size(); ++i) {
      if (i) std::cout << ",";
      const CheckReport& r = reps[i];
      std::string j = "{\"path\":\"" + jsonEscape(r.path) + "\",\"title\":\"" + jsonEscape(r.title) +
                      "\",\"ok\":" + (r.ok ? "true" : "false") + ",\"problems\":" +
                      std::to_string(r.problems) + ",\"notes\":[";
      bool first = true;
      for (const auto& is : r.issues) {
        if (is.severity != "note") continue;
        if (!first) j += ",";
        first = false;
        j += "\"" + jsonEscape(is.message) + "\"";
      }
      j += "],\"warnings\":[";
      first = true;
      for (const auto& is : r.issues) {
        if (is.severity != "warning") continue;
        if (!first) j += ",";
        first = false;
        j += jsonIssue(is);
      }
      j += "],\"errors\":[";
      first = true;
      for (const auto& is : r.issues) {
        if (is.severity != "error") continue;
        if (!first) j += ",";
        first = false;
        j += jsonIssue(is);
      }
      j += "]}";
      std::cout << j;
    }
    std::cout << "],\"summary\":{\"total\":" << n << ",\"ok\":" << ok << ",\"failed\":" << bad << "}}\n";
    std::cout.flush();
    return bad == 0 ? 0 : 1;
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

int runCheck(const std::string& gamePath, const CheckOptions& opt) {
  namespace fs = std::filesystem;
  std::error_code ec;
  // A dev project (BravoGE bravo.project.json or the older manifest.json) is
  // checked as one game; any other folder is treated as a library of *.brv.
  const fs::path dir(gamePath);
  if (fs::is_directory(dir, ec) && !fs::exists(dir / "bravo.project.json", ec) &&
      !fs::exists(dir / "manifest.json", ec)) {
    return checkBrvFolder(gamePath, opt);
  }
  CheckReport rep;
  const int rc = checkOne(gamePath, rep, opt);
  if (opt.json) printReportJson(rep, rc);
  return rc;
}

// B21: `--self-test` checks the basics on the device without opening a game:
// display/frame, input, audio and saves. Each section prints one PASS/FAIL line
// and the exit code is 0 only when all four pass. Used by the installer and
// handy on the R36S where there is no terminal log to scroll back.
int runSelfTest() {
  std::cout << "Bravo: self-test\n";
  int passed = 0;
  const int total = 4;

  // 1) Framebuffer + display: clear/pixel math and a real SDL window present.
  bool frameOk = true;
  {
    bravo::Framebuffer fb;
    fb.clear(3);
    fb.setPixel(10, 20, 7);
    frameOk = fb.getPixel(10, 20) == 7 && fb.getPixel(0, 0) == 3 && fb.getPixel(159, 119) == 3;
    if (frameOk) fb.setPixel(999, 999, 9); // must be ignored, not crash
  }
  bool displayOk = false;
  std::string displayDetail;
  {
    bravo::SdlWindow win;
    std::string e;
    if (win.init(e)) {
      bravo::Framebuffer fb;
      fb.clear(0);
      fb.setPixel(80, 60, 15);
      bravo::Palette pal;
      for (int i = 0; i < bravo::kPaletteSize; ++i)
        pal[static_cast<size_t>(i)] = {static_cast<std::uint8_t>(i), static_cast<std::uint8_t>(i),
                                       static_cast<std::uint8_t>(i)};
      displayOk = win.present(fb, pal);
      win.shutdown();
      displayDetail = "okno SDL i klatka 160x120";
    } else {
      displayDetail = e.empty() ? "brak okna SDL" : e;
    }
  }
  if (frameOk && displayOk) {
    ++passed;
    std::cout << "Bravo: ekran: PASS - " << displayDetail << ", klatka 160x120\n";
  } else {
    std::cout << "Bravo: ekran: FAIL - " << (frameOk ? displayDetail : "blad bufora klatki") << "\n";
  }

  // 2) Input: the input subsystem initialises and reports connected devices.
  {
    bool initOk = SDL_InitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) == 0;
    int pads = 0;
    if (initOk) {
      pads = SDL_NumJoysticks();
      if (pads < 0) { pads = 0; initOk = false; }
    }
    if (initOk) {
      ++passed;
      std::cout << "Bravo: wejscie: PASS - kontrolerow: " << pads << ", klawiatura gotowa\n";
    } else {
      std::cout << "Bravo: wejscie: FAIL - " << SDL_GetError() << "\n";
    }
  }

  // 3) Audio: open the default output device.
  {
    bravo::SdlAudio audio;
    std::string e;
    if (audio.init(e)) {
      ++passed;
      std::cout << "Bravo: dzwiek: PASS - urzadzenie audio otwarte\n";
      audio.shutdown();
    } else {
      std::cout << "Bravo: dzwiek: FAIL - " << (e.empty() ? "brak urzadzenia audio" : e) << "\n";
    }
  }

  // 4) Saves: write/read/cleanup roundtrip in a throwaway slot.
  {
    namespace fs = std::filesystem;
    const fs::path base = fs::path("bravo_data") / "selftest";
    std::error_code ec;
    fs::remove_all(base, ec);
    bool ok = false;
    std::string detail;
    {
      bravo::SaveStore st(base.string(), "selftest");
      std::string note;
      st.load(&note);
      st.set("probe", bravo::Value::number(42));
      const bool saved = st.save();
      bravo::SaveStore st2(base.string(), "selftest");
      st2.load(&note);
      const bravo::Value v = st2.get("probe", bravo::Value::number(0));
      ok = saved && v.type == bravo::Value::Number && v.num == 42;
      detail = ok ? "zapis i odczyt OK" : "zapis lub odczyt nie powiodl sie";
    }
    fs::remove_all(base, ec);
    const fs::path root = "bravo_data";
    if (fs::exists(root, ec) && fs::is_empty(root, ec)) fs::remove(root, ec);
    if (ok) {
      ++passed;
      std::cout << "Bravo: zapis: PASS - " << detail << "\n";
    } else {
      std::cout << "Bravo: zapis: FAIL - " << detail << "\n";
    }
  }
  const bool all = passed == total;
  std::cout << "Bravo: self-test: " << (all ? "PASS" : "FAIL") << " (" << passed << "/" << total << ")\n";
  std::cout.flush();
  return all ? 0 : 1;
}
// `.brv` import: used by the Windows file association (double-click) and by
// `bravo --import <file.brv>` / `--import-scan <folder>` (R36S: Bravo.sh calls
// it on the ports folder at start). A GUI double-click has no console, so on
// Windows the result is also shown in a message box.
void showImportMessage(const std::string& text) {
#ifdef _WIN32
  if (gOwnConsole) MessageBoxA(nullptr, text.c_str(), "Bravo", MB_OK | MB_ICONINFORMATION);
#else
  (void)text;
#endif
}

int runImport(const std::string& src) {
  std::string out, err;
  if (!bravo::importBrvFile(src, out, err)) {
    const std::string msg = "Bravo: nie zaimportowano: " + err + (src.empty() ? "" : " (" + src + ")");
    std::cerr << msg << "\n";
    showImportMessage(msg);
    return 1;
  }
  bravo::GamePackage pkg;
  std::string perr;
  std::string title = "gra";
  if (bravo::inspectBrvPackage(out, pkg, perr) && !pkg.title.empty()) title = pkg.title;
  const std::string msg = "Bravo: zaimportowano \"" + title + "\" do biblioteki (" + out + ")";
  std::cout << msg << "\n";
  showImportMessage("Zaimportowano do biblioteki Bravo: " + title + "\n\n" + out);
  return 0;
}

int runImportScan(const std::string& root) {
  std::vector<std::string> imported, skipped;
  const int n = bravo::importBrvFromFolder(root, imported, skipped);
  std::cout << "Bravo: import z \"" << root << "\": " << n << " nowych gier\n";
  for (const auto& p : imported) std::cout << "Bravo:   + " << p << "\n";
  for (const auto& s : skipped) std::cerr << "Bravo:   pominieto " << s << "\n";
  std::cout.flush();
  return 0;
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
  bool format = false, formatWrite = false, selfTest = false;
  std::string importPath, importScanPath;
  CheckOptions checkOpt;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a == "--shot" && i + 1 < argc) shotPath = argv[++i];
    else if (a.rfind("--steps=", 0) == 0) shotSteps = std::atoi(a.c_str() + 8);
    else if (a == "--steps" && i + 1 < argc) shotSteps = std::atoi(argv[++i]);
    else if (a == "--check") check = true;
    else if (a == "--json") checkOpt.json = true;
    else if (a == "--strict") checkOpt.strict = true;
    else if (a == "--verbose") checkOpt.verbose = true;
    else if (a == "--self-test") selfTest = true;
    else if (a == "--import" && i + 1 < argc) importPath = argv[++i];
    else if (a == "--import-scan") {
      if (i + 1 < argc && argv[i + 1][0] != '-') importScanPath = argv[++i];
      else importScanPath = ".";
    }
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
  hideOwnConsole(version || devMissingPath || check || format || selfTest || !shotPath.empty() || checkOpt.json);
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
  if (!importPath.empty()) {
    const int rc = runImport(importPath);
    startup.mark("import");
    bravo::printStartupTiming("import", startup);
    // Double-clicking a .brv in Explorer (hidden own console) opens the
    // launcher afterwards so the player sees the imported game in the library;
    // a script or shell running --import just gets the exit code.
    if (rc == 0 && gOwnConsole) return bravo::runLauncherLoop();
    return rc;
  }
  if (!importScanPath.empty()) {
    const int rc = runImportScan(importScanPath);
    startup.mark("import");
    bravo::printStartupTiming("import", startup);
    return rc;
  }
  if (version) {
    std::cout << "Bravo " << BRAVO_VERSION << " - A Moron Bytes Game Studio Product\n";
    std::cout.flush();
    bravo::printStartupTiming("cli", startup);
    return 0;
  }
  if (selfTest) {
    const int rc = runSelfTest();
    startup.mark("self_test");
    bravo::printStartupTiming("self_test", startup);
    return rc;
  }
  if (checkOpt.json && !check) {
    std::cerr << "Bravo: --json dziala tylko z --check\n";
    return 1;
  }
  if (checkOpt.strict && !check) {
    // --strict alone has no effect on other commands; ignore silently.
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
      if (checkOpt.json) {
        std::cout << "{\"ok\":false,\"exitCode\":1,\"kind\":\"game\",\"notes\":[],\"warnings\":[],\"errors\":[{\"severity\":\"error\",\"message\":\"--check wymaga sciezki do gry (.brv, katalog gier, katalog projektu lub skrypt .es)\"}]}\n";
        std::cout.flush();
      } else {
        std::cerr << "Bravo: --check wymaga sciezki do gry (.brv, katalog gier, katalog projektu lub skrypt .es)\n";
      }
      return 1;
    }
    const int rc = runCheck(runPath, checkOpt);
    startup.mark("check");
    bravo::printStartupTiming("check", startup);
    return rc;
  }
  if (!runPath.empty()) return bravo::runGame(runPath);
  return bravo::runLauncherLoop();
}
