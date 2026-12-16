// Sidequest tests for Bravo 0.1.1-beta: B3 save recovery, B5 input mapping,
// B6 startup timer, B7 atomic writes + remembered view (B9), B8 playtime,
// B11 lazy cover cache + memory numbers, B1 debug overlay, B4 PPM screenshots,
// B13/B14 crash barrier.
#include "atomic_write.h"
#include "cover_cache.h"
#include "crash_guard.h"
#include "debug_overlay.h"
#include "input_map.h"
#include "library.h"
#include "memory_info.h"
#include "save_store.h"
#include "screenshot.h"
#include "startup_timer.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
std::string readAll(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}
void writeAll(const std::string& path, const std::string& text) {
  std::ofstream f(path, std::ios::binary | std::ios::trunc);
  f.write(text.data(), static_cast<std::streamsize>(text.size()));
}
} // namespace

int main() {
  using namespace bravo;
  namespace fs = std::filesystem;
  const std::string dir = "test_sidequests_tmp";
  fs::remove_all(dir);
  fs::create_directories(dir);

  // --- B7: atomic write replaces the file and leaves no .tmp behind ----------
  {
    const std::string p = dir + "/atomic.txt";
    assert(writeFileAtomic(p, "first"));
    assert(readAll(p) == "first");
    assert(writeFileAtomic(p, "second"));
    assert(readAll(p) == "second");
    assert(!fs::exists(p + ".tmp"));
    std::string err;
    assert(!writeFileAtomic(dir + "/no_such_dir/x.txt", "x", &err));
    assert(!err.empty());
  }

  // --- B3: damaged saves.txt recovers from .bak, then from good lines --------
  {
    const std::string sdir = dir + "/saves";
    SaveStore st(sdir, "game.one");
    assert(st.load());
    st.set("score", Value::number(1));
    assert(st.save());
    st.set("score", Value::number(2));
    assert(st.save()); // keeps score=1 in saves.txt.bak
    assert(fs::exists(st.path() + ".bak"));
    writeAll(st.path(), "score\t2\ngarbage line without tab\n");
    SaveStore healed(sdir, "game.one");
    std::string note;
    assert(healed.load(&note));
    assert(healed.recovered());
    assert(healed.get("score", Value::nil()).num == 1); // backup restored
    assert(!note.empty());
    assert(fs::exists(st.path() + ".corrupt"));
    assert(!fs::exists(st.path() + ".tmp"));
    // Main file was rewritten clean, so a fresh load needs no recovery.
    SaveStore fresh(sdir, "game.one");
    std::string note2;
    assert(fresh.load(&note2));
    assert(!fresh.recovered());
    assert(fresh.get("score", Value::nil()).num == 1);
  }
  {
    // No backup: keep the good lines instead of losing the whole save.
    const std::string sdir = dir + "/saves2";
    fs::create_directories(sdir + "/game.two");
    const std::string path = sdir + "/game.two/saves.txt";
    writeAll(path, "gold\t70\nbroken\nlevel\t3\n");
    SaveStore st(sdir, "game.two");
    std::string note;
    assert(st.load(&note));
    assert(st.recovered());
    assert(st.get("gold", Value::nil()).num == 70);
    assert(st.get("level", Value::nil()).num == 3);
    assert(!note.empty());
  }

  // --- B8/B9: launcher state: playtime milliseconds, view fields, sorting ----
  {
    LauncherState s;
    s.markPlayed("game.a", "games/a.brv", "2026-12-16 10:00");
    s.markPlayed("game.b", "games/b.brv", "2026-12-16 11:00");
    // Three 400 ms sessions = 1.2 s: no more truncating every short run to 0.
    s.addPlaytimeMs("", "games/a.brv", 400);
    s.addPlaytimeMs("game.a", "", 400);
    s.addPlaytimeMs("", "games/a.brv", 400);
    const RecentEntry* a = s.find("game.a");
    assert(a && a->seconds == 1 && a->ms == 200);
    // Unknown path is ignored (as before), known path adds exactly.
    s.addPlaytimeByPath("games/b.brv", 3);
    assert(s.find("game.b")->seconds == 3);
    // Legacy seconds API still carries milliseconds.
    LauncherState s2;
    s2.markPlayed("game.c", "games/c.brv", "2026-12-16 12:00");
    s2.addPlaytime("game.c", 5);
    assert(s2.find("game.c")->seconds == 5 && s2.find("game.c")->ms == 0);

    // View fields persisted in launcher_state.json (B9).
    s.setLanguage("pl");
    s.setQuery("TINY");
    s.setSortMode(2);
    s.setShelf("FAVOURITES");
    const std::string file = dir + "/launcher_state.json";
    assert(s.save(file));
    assert(!fs::exists(file + ".tmp"));
    LauncherState loaded;
    std::string err;
    assert(loaded.load(file, err));
    assert(loaded.language() == "pl");
    assert(loaded.query() == "TINY");
    assert(loaded.sortMode() == 2);
    assert(loaded.shelf() == "FAVOURITES");
    assert(loaded.find("game.a")->ms == 200);
    assert(loaded.totalSeconds() == 4);
    // Invalid sort modes fall back to 0 instead of corrupting the grid.
    loaded.setSortMode(99);
    assert(loaded.sortMode() == 0);
    // load() clears old view fields instead of keeping stale ones.
    loaded.setQuery("stale");
    LauncherState reload;
    assert(reload.load(file, err));
    assert(reload.query() == "TINY");
  }
  {
    // Sort orders: A-Z, Z-A and last played (with title fallback).
    LauncherState s;
    s.markPlayed("z", "z.brv", "2026-12-16 09:00");
    s.markPlayed("a", "a.brv", "2026-12-16 12:00");
    LibraryEntry ea; ea.id = "a"; ea.title = "Alpha";
    LibraryEntry ez; ez.id = "z"; ez.title = "Zeta";
    LibraryEntry em; em.id = "m"; em.title = "Mid";
    assert(compareLibraryEntries(ea, ez, LibrarySort::TitleAZ, s) < 0);
    assert(compareLibraryEntries(ea, ez, LibrarySort::TitleZA, s) > 0);
    assert(compareLibraryEntries(ea, ez, LibrarySort::LastPlayed, s) < 0); // a played later
    assert(compareLibraryEntries(em, ez, LibrarySort::LastPlayed, s) > 0); // never played goes after played
    assert(compareLibraryEntries(em, ea, LibrarySort::LastPlayed, s) > 0);
    assert(nextLibrarySort(LibrarySort::TitleAZ) == LibrarySort::TitleZA);
    assert(nextLibrarySort(LibrarySort::TitleZA) == LibrarySort::LastPlayed);
    assert(nextLibrarySort(LibrarySort::LastPlayed) == LibrarySort::TitleAZ);
  }

  // --- B5: input mapping config ---------------------------------------------
  {
    const InputMap d = InputMap::defaults();
    assert(d.keys[static_cast<int>(Button::A)].size() == 3);
    assert(isKnownKeyName("space"));
    assert(isKnownKeyName("f12"));
    assert(!isKnownKeyName("hyper"));
    InputMap m;
    std::string err;
    assert(parseInputMap(R"({"a": ["q", "Q", "space"], "start": ["p"]})", m, err));
    // Listed actions replaced, the rest keep defaults.
    assert(m.keys[static_cast<int>(Button::A)].size() == 2); // duplicate Q collapsed
    assert(m.keys[static_cast<int>(Button::Start)].size() == 1);
    assert(m.keys[static_cast<int>(Button::Start)][0] == "p");
    assert(m.keys[static_cast<int>(Button::B)].size() == 2); // still default
    // lshift is an alias of shift.
    assert(parseInputMap(R"({"select": ["lshift"]})", m, err));
    assert(m.keys[static_cast<int>(Button::Select)][0] == "shift");
    // Error paths keep the message readable.
    assert(!parseInputMap("{not json", m, err) && !err.empty());
    assert(!parseInputMap(R"({"jump": ["a"]})", m, err) && err.find("unknown action") != std::string::npos);
    assert(!parseInputMap(R"({"a": ["hyper"]})", m, err) && err.find("unknown key") != std::string::npos);
    assert(!parseInputMap(R"({"a": []})", m, err) && err.find("no keys") != std::string::npos);
    assert(!parseInputMap(R"({"a": "x"})", m, err) && err.find("list") != std::string::npos);
    assert(!parseInputMap(R"(["a"])", m, err));
  }

  // --- B11: lazy bounded cover cache + memory numbers ------------------------
  {
    CoverCache cache(2);
    int decodeCalls = 0, fallbackCalls = 0;
    cache.setDecode([&](const std::vector<std::uint8_t>& png, SpriteSheet& out, std::string&) {
      ++decodeCalls;
      if (png.size() < 2) return false;
      out.width = 24; out.height = 24;
      out.pixels.assign(24 * 24, 7);
      return true;
    });
    cache.setFallback([&](int index) {
      ++fallbackCalls;
      SpriteSheet s; s.width = 24; s.height = 24; s.pixels.assign(24 * 24, static_cast<std::uint8_t>(index));
      return s;
    });
    cache.add({1, 2, 3});      // game 0: PNG (lazy, not decoded yet)
    cache.add({});             // game 1: no cover -> fallback
    cache.add({4, 5});         // game 2: PNG
    assert(cache.stats().total == 3);
    assert(cache.stats().withPng == 2);
    assert(cache.stats().pngBytes == 5);
    assert(cache.stats().decodeCalls == 0); // nothing decoded just by scanning
    assert(!cache.isDecoded(0));
    const SpriteSheet& s0 = cache.sheet(0);
    assert(s0.width == 24 && cache.isDecoded(0));
    assert(cache.stats().decodeCalls == 1 && decodeCalls == 1);
    cache.sheet(0); // second draw is a cache hit
    assert(cache.stats().decodeCalls == 1);
    assert(cache.stats().decodedCount == 1);
    assert(cache.stats().decodedBytes == 24 * 24);
    const SpriteSheet& s1 = cache.sheet(1);
    assert(s1.pixels[0] == 1 && fallbackCalls == 1);
    assert(cache.stats().fallbacks == 1);
    // Capacity 2: slots 0 and 1 fit. Decoding a third evicts the least recently
    // used decoded sheet (0); the reference returned by sheet() stays valid.
    const SpriteSheet& s2 = cache.sheet(2);
    assert(s2.pixels[0] == 7);
    assert(cache.stats().decodedCount == 2);
    assert(cache.stats().evictions == 1);
    assert(!cache.isDecoded(0));
    assert(cache.isDecoded(1) && cache.isDecoded(2));
    cache.sheet(1); // touch 1 so 2 becomes the oldest
    cache.sheet(0); // re-decodes 0 and evicts 2
    assert(!cache.isDecoded(2));
    assert(cache.isDecoded(0) && cache.isDecoded(1));
    assert(cache.stats().evictions == 2);
    assert(cache.stats().decodedCount == 2);
    assert(cache.stats().decodeCalls == 3);
    assert(cache.stats().decodedBytes == 2u * 24u * 24u);
    // A bad PNG falls back instead of failing.
    CoverCache c2(4);
    c2.setDecode([&](const std::vector<std::uint8_t>&, SpriteSheet&, std::string&) { return false; });
    c2.setFallback([&](int) { SpriteSheet s; s.width = 8; s.height = 8; s.pixels.assign(64, 1); return s; });
    c2.add({9, 9});
    assert(c2.sheet(0).width == 8 && c2.stats().fallbacks == 1);
    c2.reset();
    assert(c2.stats().total == 0 && !c2.isDecoded(0));
    // Memory formatting + real process memory number (B11 report).
    assert(formatMemoryBytes(512) == "512 B");
    assert(formatMemoryBytes(2048) == "2.0 KB");
    assert(formatMemoryBytes(3u * 1024u * 1024u) == "3.0 MB");
    assert(processMemoryBytes() > 0);
  }

  // --- B1: debug overlay FPS math and drawing -------------------------------
  {
    DebugOverlay o;
    assert(!o.visible);
    o.toggle();
    assert(o.visible);
    for (int i = 0; i < 31; ++i) o.frame(1.0 / 60.0); // 0.5167 s window rolls over
    assert(o.fps() > 59.0 && o.fps() < 61.0);
    assert(o.frameMs() > 16.0 && o.frameMs() < 17.0);
    assert(o.frames() == 0); // window rolled over
    assert(o.worstMs() > 16.0 && o.worstMs() < 17.0);
    for (int i = 0; i < 5; ++i) o.frame(0.1); // 5 x 100 ms
    assert(o.frameMs() > 50.0 && o.frameMs() < 101.0);
    o.reset();
    assert(o.fps() == 0.0 && o.frames() == 0);
    std::string line = DebugOverlay::statusLine(60.0, 16.7, 20.0);
    assert(line.find("FPS 60.0") != std::string::npos);
    assert(line.find("FRAME 16.7 MS") != std::string::npos);
    Framebuffer fb;
    fb.clear(3);
    o.visible = true;
    o.draw(fb, "GAME test.id\nF3 HIDE");
    assert(fb.getPixel(0, 0) == 15);  // 1px border
    assert(fb.getPixel(1, 1) == 0);   // dark box inside the border
    // Some text pixel inside the box is drawn in colour 15.
    bool found = false;
    for (int y = 2; y < 12 && !found; ++y)
      for (int x = 2; x < 120 && !found; ++x)
        if (fb.getPixel(x, y) == 15) found = true;
    assert(found);
  }

  // --- B4/B13: PPM screenshots + unique names --------------------------------
  {
    Framebuffer fb;
    fb.clear(0);
    fb.setPixel(0, 0, 1);
    fb.setPixel(1, 0, 2);
    Palette pal = kTestPalette;
    const std::string p = dir + "/shot.ppm";
    assert(writePpm(p, fb, pal));
    const std::string bytes = readAll(p);
    const std::string header = "P6\n160 120\n255\n";
    assert(bytes.size() == header.size() + 160u * 120u * 3u);
    assert(bytes.compare(0, header.size(), header) == 0);
    const Color c1 = pal[1];
    assert(static_cast<unsigned char>(bytes[header.size() + 0]) == c1.r);
    assert(static_cast<unsigned char>(bytes[header.size() + 3]) == pal[2].r);
    assert(!writePpm(dir + "/no_dir/shot.ppm", fb, pal));
    const std::string sdir = dir + "/shots";
    const std::string first = nextScreenshotPath(sdir);
    assert(first == sdir + "/shot_0001.ppm");
    writeAll(first, "x");
    assert(nextScreenshotPath(sdir) == sdir + "/shot_0002.ppm");
  }

  // --- B6: startup timer -----------------------------------------------------
  {
    StartupTimer timer;
    timer.mark("window");
    timer.mark("library");
    const std::string report = timer.report();
    assert(report.find("window") != std::string::npos);
    assert(report.find("library") != std::string::npos);
    assert(report.find("total") != std::string::npos);
    assert(timer.totalMs() >= 0.0);
  }

  // --- B14: crash barrier keeps the process alive ----------------------------
  {
    int code = 123;
    bool ok = runGuarded([] {}, code);
    assert(ok && code == 0);
    // A real null-pointer write: access violation on Windows, SIGSEGV on POSIX.
    int crash = 0;
    ok = runGuarded([] {
      volatile int* p = nullptr;
      *p = 42;
    }, crash);
    assert(!ok && crash > 0);
    // A thrown exception is also contained.
    int thrown = 0;
    ok = runGuarded([] { throw 7; }, thrown);
    assert(!ok && thrown == 70);
    // The barrier is reusable after a crash.
    int again = 5;
    ok = runGuarded([] {}, again);
    assert(ok && again == 0);
  }

  fs::remove_all(dir);
  std::cout << "sidequests_test: PASS\n";
  return 0;
}
