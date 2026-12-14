// Launcher tests: library state persistence + responsive layout math.
#include "json.h"
#include "launcher_layout.h"
#include "library.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main() {
  using namespace bravo;

  // --- Click policy: single click selects, double click launches ---
  assert(!isDoubleClickLaunch(-1, 0, 10));      // nothing armed yet
  assert(!isDoubleClickLaunch(1, 0, 10));       // armed on another tile
  assert(!isDoubleClickLaunch(0, 0, kDoubleClickMs + 1)); // too slow
  assert(isDoubleClickLaunch(0, 0, 0));
  assert(isDoubleClickLaunch(0, 0, kDoubleClickMs));
  assert(!isDoubleClickLaunch(0, 0, -1));       // clock went backwards

  // --- Full click sequence on the cover grid ---
  {
    // Click on a non-selected tile only selects it (never launches).
    assert(resolveTileClick(0, 3, -1, 0) == TileClick::Select);
    assert(resolveTileClick(0, 3, 0, 10) == TileClick::Select);
    // Click on the already-selected tile that was not armed: only arms it.
    assert(resolveTileClick(2, 2, -1, 0) == TileClick::Arm);
    assert(resolveTileClick(2, 2, 0, 10) == TileClick::Arm);   // armed on another tile
    // Second quick click on the same tile launches.
    assert(resolveTileClick(2, 2, 2, 0) == TileClick::Launch);
    assert(resolveTileClick(2, 2, 2, kDoubleClickMs) == TileClick::Launch);
    // ...but a slow second click just re-arms, so a stray click never launches.
    assert(resolveTileClick(2, 2, 2, kDoubleClickMs + 1) == TileClick::Arm);
    assert(resolveTileClick(2, 2, 2, 5000) == TileClick::Arm);
  }

  // --- LauncherState: round-trip persistence ---
  const char* kFile = "test_launcher_state.json";
  const char* kFile2 = "test_launcher_playtime.json";
  std::remove(kFile);
  std::remove(kFile2);
  {
    LauncherState s;
    std::string err;
    assert(s.load(kFile, err));            // missing file = first run
    assert(s.recent().empty());
    assert(s.language() == "en");          // English is the default UI language
    s.setLanguage("pl");
    s.markPlayed("alpha", "games/alpha.brv", "2026-01-01 10:00");
    s.markPlayed("beta", "games/beta.brv", "2026-01-02 11:30");
    s.markPlayed("alpha", "games/alpha.brv", "2026-01-03 09:15");
    const RecentEntry* a = s.find("alpha");
    assert(a && a->plays == 2);
    assert(a->last == "2026-01-03 09:15");
    assert(s.find("missing") == nullptr);
    assert(s.save(kFile));

    LauncherState r;
    assert(r.load(kFile, err));
    assert(r.recent().size() == 2);
    auto sorted = r.sortedRecent(2);
    assert(sorted.size() == 2);
    assert(sorted[0].id == "alpha");       // newest first
    assert(sorted[1].id == "beta");
    assert(r.sortedRecent(1).size() == 1);
    assert(r.sortedRecent(-1).size() == 2); // "all" when limit < 0
    assert(r.language() == "pl");           // language survives a restart
  }
  std::remove(kFile);
  {
    // Regression: Windows paths contain backslashes. Writing them raw produced
    // invalid JSON ("\U"), which silently wiped recents and the language.
    const std::string winPath = "C:\\Users\\rafal\\Desktop\\Bravo\\Windows\\games\\tiny_garden.brv";
    LauncherState s;
    std::string err;
    assert(s.load(kFile, err));
    s.setLanguage("pl");
    s.markPlayed("example.tiny-garden", winPath, "2026-12-13 20:18");
    s.markPlayed("quote\"id", "C:\\a\"b\\c.brv", "2026-12-13 20:19");
    assert(s.save(kFile));

    LauncherState r;
    assert(r.load(kFile, err));
    const RecentEntry* e = r.find("example.tiny-garden");
    assert(e && e->path == winPath);        // backslashes survive byte-for-byte
    const RecentEntry* q = r.find("quote\"id");
    assert(q && q->path == "C:\\a\"b\\c.brv");
    assert(r.language() == "pl");

    // The file on disk must be real JSON, not just reloadable by luck.
    std::ifstream in(kFile);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    JsonValue root;
    assert(parseJson(text, root, err));
    assert(text.find("\\\\Users\\\\") != std::string::npos);
  }
  std::remove(kFile);
  {
    // --- Playtime: accumulates across sessions and survives a restart ---
    LauncherState p;
    std::string perr;
    assert(p.load(kFile2, perr));
    p.setLanguage("en");
    p.markPlayed("gamma", "games/gamma.brv", "2026-02-01 09:00");
    assert(p.find("gamma")->seconds == 0);
    p.addPlaytime("gamma", 0);            // no-op, not a session
    p.addPlaytime("gamma", -5);           // junk input must be ignored
    assert(p.find("gamma")->seconds == 0);
    p.addPlaytime("gamma", 90);
    p.addPlaytime("gamma", 30);
    p.addPlaytimeByPath("games/gamma.brv", 3600);
    assert(p.find("gamma")->seconds == 3720);
    p.addPlaytimeByPath("games/unknown.brv", 10); // unknown path: ignored
    assert(p.totalSeconds() == 3720);
    assert(p.save(kFile2));

    LauncherState q;
    assert(q.load(kFile2, perr));
    assert(q.find("gamma")->seconds == 3720);
    assert(q.totalSeconds() == 3720);
    assert(q.find("gamma")->plays == 1);

    // Formatter: exact strings, because the panel is fixed-width.
    assert(formatPlaytime(0) == "0S");
    assert(formatPlaytime(1) == "1S");
    assert(formatPlaytime(59) == "59S");
    assert(formatPlaytime(60) == "1M 00S");
    assert(formatPlaytime(125) == "2M 05S");
    assert(formatPlaytime(3599) == "59M 59S");
    assert(formatPlaytime(3600) == "1H 00M");
    assert(formatPlaytime(3720) == "1H 02M");
    assert(formatPlaytime(45296) == "12H 34M");
    assert(formatPlaytime(-1) == "0S");
  }
  std::remove(kFile2);

  {
    // Corrupt file must report an error but not crash.
    std::FILE* f = std::fopen(kFile, "wb");
    std::fputs("{ not json", f);
    std::fclose(f);
    LauncherState bad;
    std::string err;
    assert(!bad.load(kFile, err));
    assert(!err.empty());
    std::remove(kFile);
  }
  assert(nowTimestamp().size() == 16); // "YYYY-MM-DD HH:MM"

  // --- Custom collections: create, membership, rename, delete, persistence ---
  {
    const char* kColl = "test_collections.json";
    std::remove(kColl);
    const std::string sport = "C:\\x\\sport.brv";

    LauncherState a;
    std::string cerr;
    assert(a.load(kColl, cerr));
    assert(a.collectionCount() == 0);

    // Names: the 3x5 font is uppercase ASCII, so names are normalized up front.
    assert(sanitizeCollectionName("my games") == "MY_GAMES");
    assert(sanitizeCollectionName("  Shooters!! ") == "SHOOTERS");
    assert(sanitizeCollectionName("a--b") == "A_B");
    assert(sanitizeCollectionName("zażółć") == "ZA");
    assert(sanitizeCollectionName("") == "");
    assert(sanitizeCollectionName("!!!") == "");
    assert(sanitizeCollectionName("ABCDEFGHIJKLMNOPQRSTUV") == "ABCDEFGHIJKLMNOP");

    // Empty/taken names are refused instead of creating junk shelves.
    assert(a.addCollection("") == nullptr);
    assert(a.addCollection("!") == nullptr);
    Collection* c = a.addCollection("RPG");
    assert(c && c->name == "RPG" && c->ids.empty());
    assert(a.addCollection("rpg") == nullptr);   // normalized duplicate
    assert(a.collectionCount() == 1);

    assert(a.findCollection("RPG") == c);
    assert(a.findCollection("nope") == nullptr);

    // Membership is idempotent and bounded.
    assert(a.addToCollection("RPG", "game.one"));
    assert(!a.addToCollection("RPG", "game.one"));  // already there
    assert(!a.addToCollection("RPG", ""));          // empty id
    assert(!a.addToCollection("MISSING", "game.one"));
    assert(a.addToCollection("RPG", "game.two"));
    assert(a.findCollection("RPG")->ids.size() == 2);
    assert(a.findCollection("RPG")->contains("game.two"));
    assert(a.removeFromCollection("RPG", "game.one"));
    assert(!a.removeFromCollection("RPG", "game.one"));
    assert(a.findCollection("RPG")->ids.size() == 1);

    // Rename keeps members, refuses collisions.
    Collection* c2 = a.addCollection("PUZZLE");
    assert(c2);
    assert(!a.renameCollection("PUZZLE", "RPG"));   // taken
    assert(!a.renameCollection("PUZZLE", ""));      // invalid
    assert(!a.renameCollection("NOPE", "OTHER"));   // missing
    assert(a.renameCollection("PUZZLE", "brain teasers"));
    assert(a.findCollection("BRAIN_TEASERS") != nullptr);
    assert(a.findCollection("PUZZLE") == nullptr);

    // Round-trip: names and members survive a restart.
    assert(a.save(kColl));
    LauncherState b;
    assert(b.load(kColl, cerr));
    assert(b.collectionCount() == 2);
    const Collection* rb = b.findCollection("RPG");
    assert(rb && rb->ids.size() == 1 && rb->ids[0] == "game.two");
    assert(b.findCollection("BRAIN_TEASERS") != nullptr);

    // Pruning drops games that are no longer installed but keeps the shelf.
    int pruned = b.pruneCollections({"game.two"});
    assert(pruned == 0);
    pruned = b.pruneCollections({});
    assert(pruned == 1);                       // game.two disappeared
    assert(b.findCollection("RPG")->ids.empty());
    assert(b.collectionCount() == 2);          // empty shelf is still the player's

    // Limits: no more than kMaxCollections, kMaxCollectionGames per shelf.
    LauncherState lim;
    assert(lim.load("test_collections_limits.json", cerr));
    for (int i = 0; i < kMaxCollections; ++i) {
      assert(lim.addCollection("S" + std::to_string(i)) != nullptr);
    }
    assert(lim.addCollection("OVERFLOW") == nullptr);
    for (int i = 0; i < kMaxCollectionGames; ++i)
      assert(lim.addToCollection("S0", "g" + std::to_string(i)));
    assert(!lim.addToCollection("S0", "one-too-many"));

    // Delete.
    assert(b.removeCollection("RPG"));
    assert(!b.removeCollection("RPG"));
    assert(b.collectionCount() == 1);
    std::remove(kColl);
    std::remove("test_collections_limits.json");
  }

  // Corrupt collections in a hand-edited file must not crash or fake a shelf.
  {
    const char* kBad = "test_collections_bad.json";
    std::FILE* f = std::fopen(kBad, "wb");
    std::fputs("{\"collections\":[{\"name\":\"!!\"},{\"name\":\"OK\",\"ids\":[\"a\",\"a\",\"\"]},"
               "{\"name\":\"ok\"}]}", f);
    std::fclose(f);
    LauncherState s;
    std::string err;
    assert(s.load(kBad, err));
    assert(s.collectionCount() == 1);   // "!!" and the duplicate are dropped
    const Collection* ok = s.findCollection("OK");
    assert(ok && ok->ids.size() == 1);  // deduped, empty id skipped
    std::remove(kBad);
  }

  // --- LauncherLayout: desktop 1280x720 (sidebar + grid + details) ---
  LauncherLayout d = LauncherLayout::compute(1280, 720);
  assert(!d.compact);
  assert(d.sidebar.w > 0);
  assert(d.grid.w > d.details.w / 2);
  assert(d.details.w > 0);
  assert(d.header.h > 0 && d.bottom.h > 0);
  assert(d.columns >= 2);
  assert(d.rows >= 1);
  assert(d.sidebar.x + d.sidebar.w <= d.grid.x);
  assert(d.grid.x + d.grid.w <= d.details.x);
  assert(d.grid.y >= d.header.h);
  assert(d.grid.y + d.grid.h <= d.bottom.y);
  // Tiles stay inside the grid and do not overlap horizontally.
  UiRect t0 = d.tileAt(0);
  UiRect t1 = d.tileAt(1);
  UiRect t2 = d.tileAt(2);
  assert(t0.w > 0 && t0.h > 0);
  assert(d.grid.contains(t0.x, t0.y));
  assert(t0.x + t0.w <= d.grid.x + d.grid.w);
  assert(t1.x >= t0.x + t0.w);
  if (2 < d.columns) assert(t2.x == t1.x + t1.w + d.gap); // same row, one gap apart
  else assert(t2.x == t0.x);                             // wrapped to next row
  assert(d.visibleTiles() == d.columns * d.rows);

  // --- LauncherLayout: R36S 640x480 (compact, no sidebar) ---
  LauncherLayout c = LauncherLayout::compute(640, 480);
  assert(c.compact);
  assert(c.sidebar.w == 0);
  assert(c.grid.x == 0);
  assert(c.columns >= 2);
  assert(c.tileAt(0).w > 0);
  assert(c.grid.contains(c.tileAt(0).x, c.tileAt(0).y));
  // Details are adjacent to the grid and reach the right edge exactly.
  assert(c.grid.x + c.grid.w == c.details.x);
  assert(c.details.x + c.details.w == 640);
  assert(c.details.y == c.grid.y && c.details.h == c.grid.h);

  // --- Scrolling: selection is always kept visible ---
  assert(LauncherLayout::scrollRow(0, 4, 3) == 0);
  assert(LauncherLayout::scrollRow(11, 4, 3) == 0);   // row 2 of 3
  assert(LauncherLayout::scrollRow(12, 4, 3) == 1);   // row 3 -> scroll by one
  assert(LauncherLayout::scrollRow(40, 4, 3) == 8);
  assert(LauncherLayout::scrollRow(5, 4, 0) == 0);    // degenerate guard

  std::cout << "library_test: PASS\n";
  return 0;
}
