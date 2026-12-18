// Bravo launcher â€” 8-bit style library UI:
//   header | sidebar (search + categories + game list) | cover grid | details.
// Drawn entirely with UiCanvas primitives (chunky bevels, 1-bit dither, hard
// shadows, inverse selection bars). No anti-aliasing, no gradients.
// Responsive down to the R36S 640x480 panel (compact: no sidebar).
#include "launcher.h"
#include "cover_cache.h"
#include "crash_guard.h"
#include "game_library.h"
#include "game_runner.h"
#include "launcher_layout.h"
#include "localization.h"
#include "memory_info.h"
#include "palette.h"
#include "path_utf8.h"
#include "png_loader.h"
#include "startup_timer.h"
#include "ui_canvas.h"
#include <SDL.h>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
namespace bravo {
namespace {

namespace fs = std::filesystem;
using RGB = Color;

// Deliberately tiny palette: brand colours plus two shadow tones. Every panel
// is a flat fill or a dither pattern, never a gradient.
constexpr RGB kBg{0x0E, 0x11, 0x17};
constexpr RGB kInk{0x07, 0x09, 0x0D};
constexpr RGB kPanel{0x1A, 0x20, 0x30};
constexpr RGB kPanelAlt{0x24, 0x2C, 0x40};
constexpr RGB kEdge{0x39, 0x44, 0x5F};
constexpr RGB kEdgeDark{0x0A, 0x0D, 0x14};
constexpr RGB kCream{0xF1, 0xEB, 0xDD};
constexpr RGB kLime{0xB7, 0xF3, 0x4C};
constexpr RGB kLimeLight{0xDC, 0xFF, 0x93};
constexpr RGB kLimeDark{0x5E, 0x8A, 0x1E};
constexpr RGB kPink{0xFF, 0x5C, 0x8D};
constexpr RGB kMuted{0x88, 0x91, 0xA6};
constexpr RGB kDim{0x4A, 0x54, 0x68};

std::uint32_t hashId(const std::string& s) {
  std::uint32_t h = 2166136261u;
  for (unsigned char c : s) { h ^= c; h *= 16777619u; }
  return h;
}

std::string upper(std::string s) {
  for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return s;
}

std::string baseName(const std::string& path) {
  const size_t slash = path.find_last_of("/\\");
  return slash == std::string::npos ? path : path.substr(slash + 1);
}

// Procedural cover for games without assets/cover.png (deterministic per id).
SpriteSheet makeFallbackCover(const LibraryEntry& e) {
  SpriteSheet s;
  s.width = 24; s.height = 24;
  s.transparentIndex = -1;
  s.pixels.assign(24 * 24, 13);
  std::uint32_t h = hashId(e.id);
  const std::uint8_t accents[] = {2, 3, 4, 5, 6, 7, 9, 10, 11, 14};
  std::uint8_t a = accents[h % 10];
  std::uint8_t b = accents[(h >> 8) % 10];
  auto put = [&](int x, int y, std::uint8_t c) {
    if (x < 0 || y < 0 || x >= 24 || y >= 24) return;
    s.pixels[static_cast<size_t>(y * 24 + x)] = c;
  };
  for (int x = 0; x < 24; ++x) for (int y = 14; y < 24; ++y) put(x, y, 6);
  int sunX = 5 + static_cast<int>(h % 12), sunY = 4 + static_cast<int>((h >> 4) % 5);
  for (int y = -3; y <= 3; ++y) for (int x = -3; x <= 3; ++x)
    if (x * x + y * y <= 9) put(sunX + x, sunY + y, 10);
  for (int i = 0; i < 10; ++i)
    for (int y = 0; y < 8; ++y) put(((h >> i) % 20) + y / 2, 24 - 1 - y, a);
  for (int i = 0; i < 6; ++i) put(2 + ((h >> (i + 3)) % 20), 12 + (i % 3), b);
  for (int x = 0; x < 24; ++x) { put(x, 0, 12); put(x, 23, 12); }
  for (int y = 0; y < 24; ++y) { put(0, y, 12); put(23, y, 12); }
  return s;
}

// B11: entries carry only metadata + palette; covers live in CoverCache and are
// decoded on first draw.
struct Entry {
  LibraryEntry game;
  Palette pal = kTestPalette;
  int coverKey = 0;
};

struct UiModel {
  std::vector<Entry> entries;
  CoverCache covers;
  std::string gamesFolder;   // real folder scanned, shown when the library is empty (B10)
  std::vector<std::string> warnings;
  LauncherState state;
  Language lang = Language::English;
  int category = 0;          // 0 = all, 1 = recent, 2+ = collection (category-2)
  int sortMode = 0;          // LibrarySort, remembered between runs (B9)
  int selected = 0;
  int firstRow = 0;
  int hover = -1;
  std::string query;
  bool searchFocus = false;
  int clickTileFlat = -1;    // last mouse click target, for double-click detection
  std::chrono::steady_clock::time_point clickTileTime{};
  int frame = 0;             // for blinking pixel cursors
  bool hasLogo = false;
  int logoW = 0, logoH = 0;
  std::vector<std::uint8_t> logo;

  // Collections UI state.
  int collFirst = 0;         // first collection row shown in the sidebar
  int overlay = 0;           // 0 = none, 1 = name entry, 2 = delete confirm
  std::string nameInput;
  bool nameIsRename = false;
  std::string nameError;     // shown inside the dialog; never a silent failure
  int pendingDelete = -1;    // collection index awaiting confirmation
  std::string toast;
  int toastFrames = 0;
  std::vector<std::string> importFound; // overlay 3: candidates awaiting confirm

  const UiStrings& t() const { return uiStrings(lang); }

  int collectionCount() const { return static_cast<int>(state.collections().size()); }
  // Collection index the current category points at, or -1.
  int openCollection() const {
    if (category < 2) return -1;
    const int i = category - 2;
    return i < collectionCount() ? i : -1;
  }
  void notify(std::string msg) { toast = std::move(msg); toastFrames = 150; }
};

bool matchesQuery(const LibraryEntry& g, const std::string& q) {
  if (q.empty()) return true;
  return upper(g.title).find(q) != std::string::npos ||
         upper(g.id).find(q) != std::string::npos ||
         upper(baseName(g.path)).find(q) != std::string::npos;
}

std::vector<int> filtered(const UiModel& m) {
  std::vector<int> idx;
  const std::string q = upper(m.query);
  auto matches = [&](int i) {
    return matchesQuery(m.entries[static_cast<size_t>(i)].game, q);
  };
  const LibrarySort sort = static_cast<LibrarySort>(m.sortMode);
  auto cmp = [&](int a, int b) {
    return compareLibraryEntries(m.entries[static_cast<size_t>(a)].game,
                                 m.entries[static_cast<size_t>(b)].game, sort, m.state) < 0;
  };
  if (m.category == 1) {
    for (auto& r : m.state.sortedRecent(32))
      for (size_t i = 0; i < m.entries.size(); ++i) {
        const Entry& e = m.entries[i];
        if (e.game.id == r.id && matches(static_cast<int>(i))) {
          idx.push_back(static_cast<int>(i));
          break;
        }
      }
  } else if (m.openCollection() >= 0) {
    // A shelf is a curation view, not a closed list: members come first, then
    // the rest of the library. Without the non-members there would be no way
    // to add anything to a shelf you had just created.
    const Collection& c = m.state.collections()[static_cast<size_t>(m.openCollection())];
    std::vector<int> members, rest;
    for (size_t i = 0; i < m.entries.size(); ++i) {
      if (!matches(static_cast<int>(i))) continue;
      if (c.contains(m.entries[i].game.id)) members.push_back(static_cast<int>(i));
      else rest.push_back(static_cast<int>(i));
    }
    std::stable_sort(members.begin(), members.end(), cmp);
    std::stable_sort(rest.begin(), rest.end(), cmp);
    idx = std::move(members);
    idx.insert(idx.end(), rest.begin(), rest.end());
  } else {
    for (size_t i = 0; i < m.entries.size(); ++i)
      if (matches(static_cast<int>(i))) idx.push_back(static_cast<int>(i));
    // B9: A-Z / Z-A / last played, remembered in launcher_state.json.
    std::stable_sort(idx.begin(), idx.end(), cmp);
  }
  return idx;
}

// A removed shelf (or a hand-edited state file) must never leave the UI on a
// category that no longer exists.
void clampCategory(UiModel& m) {
  if (m.category < 2) return;
  if (m.openCollection() < 0) {
    m.category = 0;
    m.selected = 0;
    m.firstRow = 0;
  }
}

UiRect tileRect(const LauncherLayout& L, int index, int firstRow) {
  int col = index % L.columns;
  int row = index / L.columns - firstRow;
  int x = L.grid.x + L.gap + col * (L.tileW + L.gap);
  int y = L.gridTop + L.gap + row * (L.tileH + L.gap);
  return {x, y, L.tileW, L.tileH - 13 * L.scale};
}

// Language key in the header (also a click target).
UiRect languageChip(const LauncherLayout& L) {
  const int s = L.scale;
  int h = std::min(L.header.h - 6 * s, 15 * s);
  if (h < 9 * s) h = L.header.h - 2 * s;
  const int w = 21 * s;
  return {L.header.w - w - 7 * s, (L.header.h - h) / 2, w, h};
}

// Category rows are click targets too.
UiRect categoryRow(const LauncherLayout& L, int index) {
  const int s = L.scale;
  const int pad = 9 * s;
  const int searchH = 16 * s;
  const int y = L.sidebar.y + pad + searchH + 9 * s + index * (14 * s + 2 * s);
  return {L.sidebar.x + pad, y, L.sidebar.w - 2 * pad, 14 * s};
}

UiRect searchBoxRect(const LauncherLayout& L) {
  const int s = L.scale;
  const int pad = 9 * s;
  return {L.sidebar.x + pad, L.sidebar.y + pad, L.sidebar.w - 2 * pad, 16 * s};
}

// Sidebar rows are dense: game list, a collections block and its "+ NEW" row.
// One function computes every y so drawing, hit-testing and clicking agree.
struct SidebarGeom {
  int collHeadingY = 0;
  int collY = 0;        // first collection row
  int collShown = 0;    // rows visible (computed from height)
  int collFirst = 0;    // index of the first visible collection
  int newY = 0;         // "+ NEW COLLECTION" row
  int gamesHeadingY = 0;
  int gameY = 0;        // first game row
  int gameRows = 0;
  int rowH = 20;        // scaled
  int collTotal = 0;    // total shelves, for the "^/v" overflow markers
};
inline constexpr int kMaxCollRows = 10; // hard cap even on very tall windows

SidebarGeom sidebarGeom(const LauncherLayout& L, const UiModel& m) {
  SidebarGeom g;
  const int s = L.scale;
  const int pad = 9 * s;
  g.rowH = 10 * s;
  const int bottom = L.sidebar.y + L.sidebar.h - pad;

  g.collHeadingY = categoryRow(L, 1).y + 14 * s + 9 * s;
  g.collY = g.collHeadingY + 10 * s;

  const int total = m.collectionCount();
  g.collTotal = total;
  // Use the free height instead of a fixed 5 rows: desktop sidebars are tall
  // enough for ~10 shelves, which keeps the list stable and clickable.
  const int maxRows = std::min(kMaxCollRows, std::clamp((bottom - g.collY) / g.rowH - 9, 3, 10));
  g.collShown = std::min(total, maxRows);
  // Keep the open shelf visible when the list is longer than the window.
  int first = m.collFirst;
  int sel = m.openCollection();
  if (sel >= 0) {
    if (sel < first) first = sel;
    if (sel >= first + g.collShown) first = sel - g.collShown + 1;
  }
  const int maxFirst = std::max(0, total - g.collShown);
  g.collFirst = std::clamp(first, 0, maxFirst);

  // An empty shelf list needs a hint row, otherwise the hint and the
  // "+ NEW COLLECTION" action would be drawn on top of each other.
  g.newY = g.collY + std::max(1, g.collShown) * g.rowH;
  g.gamesHeadingY = g.newY + g.rowH + 7 * s;
  g.gameY = g.gamesHeadingY + 10 * s;
  g.gameRows = std::max(1, (bottom - g.gameY) / g.rowH);
  return g;
}

// Click targets that only exist when the sidebar does.
UiRect collectionRowRect(const LauncherLayout& L, const SidebarGeom& g, int shownIndex) {
  const int s = L.scale;
  const int pad = 9 * s;
  return {L.sidebar.x + pad, g.collY + shownIndex * g.rowH, L.sidebar.w - 2 * pad, g.rowH - s};
}

UiRect newCollectionRect(const LauncherLayout& L, const SidebarGeom& g) {
  const int s = L.scale;
  const int pad = 9 * s;
  return {L.sidebar.x + pad, g.newY, L.sidebar.w - 2 * pad, g.rowH - s};
}

void dashedFrame(UiCanvas& c, UiRect r, Color col, int s) {
  const int dash = 3 * s, gap = 2 * s;
  for (int x = r.x; x < r.x + r.w; x += dash + gap) {
    const int w = std::min(dash, r.x + r.w - x);
    c.fill(UiRect{x, r.y, w, s}, col);
    c.fill(UiRect{x, r.y + r.h - s, w, s}, col);
  }
  for (int y = r.y; y < r.y + r.h; y += dash + gap) {
    const int h = std::min(dash, r.y + r.h - y);
    c.fill(UiRect{r.x, y, s, h}, col);
    c.fill(UiRect{r.x + r.w - s, y, s, h}, col);
  }
}

void drawHeader(UiCanvas& c, const LauncherLayout& L, const UiModel& m) {
  const UiStrings& t = m.t();
  const int s = L.scale;
  c.fill(L.header, kInk);
  c.fill(UiRect{L.header.x, L.header.h - 3 * s, L.header.w, s}, kEdgeDark);
  c.fill(UiRect{L.header.x, L.header.h - 2 * s, L.header.w, 2 * s}, kLime);

  const int pad = 9 * s;
  const int textY = (L.header.h - 5 * s) / 2;
  int logoRight = pad;
  if (m.hasLogo && m.logoW > 0 && m.logoH > 0) {
    int h = L.header.h - 8 * s;
    int w = static_cast<int>(static_cast<float>(m.logoW) / m.logoH * h);
    const int maxW = L.header.w * 42 / 100;
    if (w > maxW) { w = maxW; h = static_cast<int>(static_cast<float>(m.logoH) / m.logoW * w); }
    if (w > 0 && h > 0) {
      c.drawRgbaFit(9001, m.logoW, m.logoH, m.logo, UiRect{pad, (L.header.h - h) / 2, w, h});
      logoRight = pad + w + 10 * s;
    }
  } else {
    c.text(pad, textY, "BRAVO", kLime, s * 2);
    logoRight = pad + c.textWidth("BRAVO", s * 2) + 8 * s;
  }

  const UiRect chip = languageChip(L);
  const int chipShadow = 2 * s;
  c.fill(UiRect{chip.x + chipShadow, chip.y + chipShadow, chip.w, chip.h}, kInk);
  c.bevel(chip, kPanelAlt, kEdge, kEdgeDark, s);
  const std::string code = upper(languageCode(m.lang));
  c.text(chip.x + (chip.w - c.textWidth(code, s)) / 2, chip.y + (chip.h - 5 * s) / 2, code,
         kLime, s, chip.x + chip.w - 2 * s);

  const int labelW = c.textWidth(t.languageLabel, s);
  const int labelX = chip.x - labelW - 8 * s;
  if (!L.compact && labelX > logoRight + 20 * s)
    c.text(labelX, textY, t.languageLabel, kMuted, s, chip.x - 4 * s);

  const char* cat = L.compact ? (m.category == 0 ? t.categoryShortAll : t.categoryShortRecent)
                              : (m.category == 0 ? t.libraryAll : t.libraryRecent);
  const int catRight = L.compact ? chip.x - 10 * s : labelX - 10 * s;
  if (catRight - c.textWidth(cat, s) > logoRight)
    c.text(catRight - c.textWidth(cat, s), textY, cat, L.compact ? kMuted : kCream, s, catRight);
}

void drawSidebar(UiCanvas& c, const LauncherLayout& L, const UiModel& m,
                 const std::vector<int>& idx) {
  if (L.sidebar.w <= 0) return;
  const UiStrings& t = m.t();
  const int s = L.scale;
  c.fill(L.sidebar, kPanel);
  c.fill(UiRect{L.sidebar.x + L.sidebar.w - 2 * s, L.sidebar.y, 2 * s, L.sidebar.h}, kEdgeDark);
  c.fill(UiRect{L.sidebar.x + L.sidebar.w - 3 * s, L.sidebar.y, s, L.sidebar.h}, kDim);

  const int pad = 9 * s;
  const int x = L.sidebar.x + pad;
  const int w = L.sidebar.w - 2 * pad;

  // Search field: inset bevel (dark top/left, light bottom/right).
  const UiRect box = searchBoxRect(L);
  c.bevel(box, kInk, m.searchFocus ? kLime : kEdgeDark, m.searchFocus ? kLimeDark : kEdge, s);
  const int ty = box.y + (box.h - 5 * s) / 2;
  const int tx = box.x + 5 * s;
  if (m.query.empty() && !m.searchFocus) {
    c.text(tx, ty, t.search, kDim, s, box.x + box.w - 5 * s);
  } else if (!m.query.empty()) {
    c.text(tx, ty, m.query, kCream, s, box.x + box.w - 6 * s);
  }
  if (m.searchFocus && (m.frame / 18) % 2 == 0) {
    const int cx = tx + c.textWidth(m.query, s) + (m.query.empty() ? 0 : s);
    c.fill(UiRect{cx, ty, s, 5 * s}, kLime);
  }

  // Categories as inverse lime bars (classic menu selection).
  const char* cats[2] = {t.categoryAll, t.categoryRecent};
  for (int i = 0; i < 2; ++i) {
    const UiRect row = categoryRow(L, i);
    const bool sel = m.category == i;
    if (sel) {
      c.fill(row, kLime);
      c.text(row.x + 4 * s, row.y + (row.h - 5 * s) / 2, std::string("> ") + cats[i], kInk, s,
             row.x + row.w - 2 * s);
    } else {
      c.text(row.x + 4 * s, row.y + (row.h - 5 * s) / 2, std::string("  ") + cats[i], kMuted, s,
             row.x + row.w - 2 * s);
    }
  }

  const SidebarGeom g = sidebarGeom(L, m);

  // ---- collections block ----
  c.text(x, g.collHeadingY, t.collections, kMuted, s, x + w);
  // Only very long shelf lists overflow now; signal it on the heading instead
  // of drawing a marker over a selected lime row.
  if (g.collTotal > g.collShown) {
    std::string more;
    if (g.collFirst > 0) more += "^";
    if (g.collFirst + g.collShown < g.collTotal) {
      if (!more.empty()) more += " ";
      more += "v";
    }
    more += " MORE";
    c.text(x + w - c.textWidth(more, s), g.collHeadingY, more, kDim, s, x + w);
  }
  if (m.collectionCount() == 0) {
    c.text(x + 2 * s, g.collY + s / 2, t.noCollections, kDim, s, x + w);
  }
  for (int k = 0; k < g.collShown; ++k) {
    const int ci = g.collFirst + k;
    if (ci >= m.collectionCount()) break;
    const Collection& col = m.state.collections()[static_cast<size_t>(ci)];
    const bool sel = m.openCollection() == ci;
    const UiRect row = collectionRowRect(L, g, k);
    char label[64];
    std::snprintf(label, sizeof(label), "%s (%d)", col.name.c_str(),
                  static_cast<int>(col.ids.size()));
    if (sel) {
      c.fill(row, kLime);
      c.text(row.x + 4 * s, row.y + (row.h - 5 * s) / 2, std::string("> ") + label, kInk, s,
             row.x + row.w - 2 * s);
    } else {
      c.text(row.x + 4 * s, row.y + (row.h - 5 * s) / 2, std::string("  ") + label, kMuted, s,
             row.x + row.w - 2 * s);
    }
  }
  if (g.collFirst > 0) c.text(x + 2 * s, g.collY - 4 * s, "^", kDim, s, x + w);

  {
    const UiRect row = newCollectionRect(L, g);
    // "+ NEW COLLECTION" is a subtle outline row: it is an action, not a list
    // entry, so it must not look selected the way shelves do.
    c.text(row.x + 4 * s, row.y + (row.h - 5 * s) / 2, t.newCollection, kLimeDark, s,
           row.x + row.w - 2 * s);
  }

  // ---- game list ----
  c.dither(UiRect{x, g.gamesHeadingY - 3 * s, w, s}, kDim, kPanel, s);
  c.fill(UiRect{x, g.gamesHeadingY + s, 3 * s, 3 * s}, kLime);
  c.text(x + 5 * s, g.gamesHeadingY, t.games, kMuted, s);

  const int n = static_cast<int>(idx.size());
  int firstRow = std::max(0, m.selected - g.gameRows + 1);
  int lastRow = 0;
  for (int k = firstRow, shown = 0; k < n && shown < g.gameRows; ++k, ++shown, lastRow = k) {
    const Entry& e = m.entries[static_cast<size_t>(idx[static_cast<size_t>(k)])];
    const bool sel = k == m.selected;
    const UiRect row{x, g.gameY + shown * g.rowH, w, g.rowH - s};
    const bool inColl = m.state.collections().size() > 0 && m.openCollection() >= 0 &&
                        m.state.collections()[static_cast<size_t>(m.openCollection())]
                            .contains(e.game.id);
    std::string name = (sel ? "> " : "  ") + e.game.title;
    if (inColl) name += " *";
    if (sel) {
      c.fill(row, kLime);
      c.text(row.x + 2 * s, row.y + 2 * s, name, kInk, s, row.x + row.w - 2 * s);
    } else {
      c.text(row.x + 2 * s, row.y + 2 * s, name, kMuted, s, row.x + row.w - 2 * s);
    }
  }
  if (firstRow + g.gameRows < n) {
    c.text(x + 2 * s, g.gameY + g.gameRows * g.rowH + s, "...", kDim, s, x + w);
  }
}

void drawGrid(UiCanvas& c, const LauncherLayout& L, UiModel& m,
              const std::vector<int>& idx) {
  const UiStrings& t = m.t();
  const int s = L.scale;
  c.fill(L.grid, kBg);

  // Label bar with a chunky lime bullet and the game counter.
  const int labelH = L.gridTop - L.grid.y;
  c.fill(UiRect{L.grid.x, L.grid.y, L.grid.w, labelH}, kInk);
  const int lx = L.grid.x + L.gap;
  c.fill(UiRect{lx, L.grid.y + (labelH - 4 * s) / 2, 4 * s, 4 * s}, kLime);
  std::string platform = t.platform;
  if (m.openCollection() >= 0) {
    platform =
        std::string(t.collectionPrefix) +
        m.state.collections()[static_cast<size_t>(m.openCollection())].name;
  }
  char cnt[64];
  if (m.openCollection() >= 0) {
    const Collection& shelf =
        m.state.collections()[static_cast<size_t>(m.openCollection())];
    std::snprintf(cnt, sizeof(cnt), t.countShelf, static_cast<int>(shelf.ids.size()),
                  static_cast<int>(idx.size()));
  } else {
    std::snprintf(cnt, sizeof(cnt), t.countGames, static_cast<int>(idx.size()));
  }
  const int cntW = c.textWidth(cnt, s);
  const int cntX = L.grid.x + L.grid.w - cntW - L.gap;
  // The shelf name and the counter share one row: clip the name so a long
  // collection cannot run under the count.
  c.text(lx + 7 * s, L.grid.y + (labelH - 5 * s) / 2, platform, kCream, s,
         cntX - 4 * s);
  c.text(cntX, L.grid.y + (labelH - 5 * s) / 2, cnt, kLime, s);
  c.fill(UiRect{L.grid.x, L.gridTop - s, L.grid.w, s}, kEdgeDark);

  if (idx.empty()) {
    const int bx = L.grid.x + L.gap;
    const int by = L.gridTop + L.gap;
    const int bw = std::min(L.grid.w - 2 * L.gap, 360 * s);
    // B10: an empty library (not a search with no hits) shows the real folder
    // Bravo looked in, in the active language.
    const bool showPath = m.category == 0 && m.query.empty();
    const int bh = (showPath ? 56 : 46) * s +
                   (m.warnings.empty() ? 0 : 8 * static_cast<int>(m.warnings.size())) * s;
    dashedFrame(c, UiRect{bx, by, bw, bh}, kDim, s);
    if (showPath) {
      const std::vector<std::string> lines = emptyLibraryLines(m.lang, m.gamesFolder);
      c.text(bx + 8 * s, by + 8 * s, lines[0], kCream, s, bx + bw - 4 * s);
      c.text(bx + 8 * s, by + 16 * s, lines[1], kMuted, s, bx + bw - 4 * s);
      c.text(bx + 8 * s, by + 28 * s, lines[2], kLime, s, bx + bw - 4 * s);
      // Shrink the path until it fits so the whole real path is readable.
      // The 3x5 font has '/' but no backslash, so show the path slash-separated.
      std::string folder = lines[3];
      for (char& ch : folder) if (ch == '\\') ch = '/';
      int fsc = s;
      while (fsc > 1 && c.textWidth(folder, fsc) > bw - 16 * s) fsc--;
      c.text(bx + 8 * s, by + 36 * s + (5 * s - 5 * fsc), folder, kCream, fsc,
             bx + bw - 4 * s);
      for (size_t i = 0; i < m.warnings.size() && i < 4; ++i)
        c.text(bx + 8 * s, by + (46 + static_cast<int>(i) * 8) * s,
               m.warnings[i], kPink, s, bx + bw - 4 * s);
    } else {
      const char* l1 = m.category == 1 ? t.emptyRecent1 : t.emptyLibrary1;
      const char* l2 = m.category == 1 ? t.emptyRecent2 : t.emptyLibrary2;
      c.text(bx + 8 * s, by + 8 * s, l1, kCream, s, bx + bw - 4 * s);
      c.text(bx + 8 * s, by + 16 * s, l2, kMuted, s, bx + bw - 4 * s);
      for (size_t i = 0; i < m.warnings.size() && i < 4; ++i)
        c.text(bx + 8 * s, by + (26 + static_cast<int>(i) * 8) * s,
               m.warnings[i], kPink, s, bx + bw - 4 * s);
    }
    return;
  }

  const int firstVisible = m.firstRow * L.columns;
  for (int i = 0; i < L.visibleTiles(); ++i) {
    const int flat = firstVisible + i;
    if (flat >= static_cast<int>(idx.size())) break;
    const int entryIndex = idx[static_cast<size_t>(flat)];
    const Entry& e = m.entries[static_cast<size_t>(entryIndex)];
    const UiRect r = tileRect(L, flat, m.firstRow);
    if (r.y + r.h > L.grid.y + L.grid.h - 4) break;
    const bool sel = flat == m.selected;
    const bool hover = flat == m.hover && !sel;

    // Hard 2px shadow + chunky bevel: reads as a plastic cartridge.
    c.fill(UiRect{r.x + 2 * s, r.y + 2 * s, r.w, r.h}, kInk);
    c.bevel(r, kPanelAlt, kEdge, kEdgeDark, 2 * s);
    UiRect art{r.x + 4 * s, r.y + 4 * s, r.w - 8 * s, r.h - 8 * s};
    c.fill(art, kInk);
    c.drawSheetFit(e.coverKey, m.covers.sheet(entryIndex), e.pal,
                   UiRect{art.x + s, art.y + s, art.w - 2 * s, art.h - 2 * s});

    // In a shelf, membership is visible on the cover itself: a lime "*" box on
    // members, a dim "+" on everything else, so C is never a blind toggle.
    if (m.openCollection() >= 0) {
      const Collection& shelf =
          m.state.collections()[static_cast<size_t>(m.openCollection())];
      const bool member = shelf.contains(e.game.id);
      const int bs = 7 * s;
      const UiRect badge{r.x + r.w - bs - 3 * s, r.y + 3 * s, bs, bs};
      c.fill(badge, member ? kLime : kInk);
      c.outline(badge, member ? kLimeDark : kDim);
      c.text(badge.x + (bs - 3 * s) / 2, badge.y + (bs - 5 * s) / 2, member ? "*" : "+",
             member ? kInk : kMuted, s);
    }

    const UiRect strip{r.x, r.y + r.h + s, r.w, 11 * s};
    if (sel) {
      // Frame drawn outside the tile so the cover is not shrunk.
      const int t2 = 2 * s;
      c.fill(UiRect{r.x - t2, r.y - t2, r.w + 2 * t2, t2}, kLime);
      c.fill(UiRect{r.x - t2, r.y + r.h, r.w + 2 * t2, t2}, kLime);
      c.fill(UiRect{r.x - t2, r.y, t2, r.h}, kLime);
      c.fill(UiRect{r.x + r.w, r.y, t2, r.h}, kLime);
      c.fill(strip, kLime);
      c.text(strip.x + 3 * s, strip.y + (strip.h - 5 * s) / 2, e.game.title, kInk, s,
             strip.x + strip.w - 2 * s);
    } else {
      if (hover) {
        c.fill(UiRect{r.x - s, r.y - s, r.w + 2 * s, s}, kCream);
        c.fill(UiRect{r.x - s, r.y + r.h, r.w + 2 * s, s}, kCream);
        c.fill(UiRect{r.x - s, r.y, s, r.h}, kCream);
        c.fill(UiRect{r.x + r.w, r.y, s, r.h}, kCream);
      }
      c.fill(strip, kPanel);
      c.text(strip.x + 3 * s, strip.y + (strip.h - 5 * s) / 2, e.game.title, kMuted, s,
             strip.x + strip.w - 2 * s);
    }
  }
}

void drawDetails(UiCanvas& c, const LauncherLayout& L, UiModel& m,
                 const std::vector<int>& idx) {
  const UiStrings& t = m.t();
  const int s = L.scale;
  c.fill(L.details, kPanel);
  c.fill(UiRect{L.details.x, L.details.y, 2 * s, L.details.h}, kEdgeDark);
  c.fill(UiRect{L.details.x + 2 * s, L.details.y, s, L.details.h}, kDim);

  const int pad = 9 * s;
  const int x = L.details.x + pad;
  const int w = L.details.w - 2 * pad;
  int y = L.details.y + pad;

  if (idx.empty() || m.selected >= static_cast<int>(idx.size())) {
    c.text(x, y, "BRAVO", kCream, s * 2, x + w);
    c.text(x, y + 13 * s, t.aboutRuntime, kMuted, s, x + w);
    c.text(x, y + 21 * s, t.aboutStudio, kPink, s, x + w);
    c.dither(UiRect{x, y + 30 * s, w, s}, kDim, kPanel, s);
    c.text(x, y + 36 * s, t.addGames1, kMuted, s, x + w);
    c.text(x, y + 44 * s, t.addGames2, kMuted, s, x + w);
    return;
  }

  const int entryIndex = idx[static_cast<size_t>(m.selected)];
  const Entry& e = m.entries[static_cast<size_t>(entryIndex)];
  const RecentEntry* rec = m.state.find(e.game.id);

  c.text(x, y, e.game.title, kCream, s * 2, x + w);
  y += 12 * s;
  c.text(x, y, e.game.id, kPink, s, x + w);
  y += 8 * s;
  c.dither(UiRect{x, y, w, s}, kDim, kPanel, s);
  y += 5 * s;

  // Framed cover with a hard offset shadow.
  const int reserve = 104 * s;
  int maxH = L.details.y + L.details.h - reserve - y;
  if (maxH < 40 * s) maxH = 40 * s;
  const int ch = std::min(w, maxH);
  const UiRect cover{x, y, w, ch};
  c.fill(UiRect{cover.x + 3 * s, cover.y + 3 * s, cover.w, cover.h}, kInk);
  c.fill(cover, kCream);
  c.fill(UiRect{cover.x + s, cover.y + s, cover.w - 2 * s, cover.h - 2 * s}, kEdgeDark);
  c.fill(UiRect{cover.x + 2 * s, cover.y + 2 * s, cover.w - 4 * s, cover.h - 4 * s}, kPanelAlt);
  c.drawSheetFit(e.coverKey, m.covers.sheet(entryIndex), e.pal,
                 UiRect{cover.x + 3 * s, cover.y + 3 * s, cover.w - 6 * s, cover.h - 6 * s});
  y = cover.y + cover.h + 7 * s;

  // Metadata rows with dotted leaders, like an old game manual.
  auto metaLine = [&](const char* key, const std::string& value, RGB col) {
    if (y + 8 * s > L.details.y + L.details.h - 2 * s) return;
    c.text(x, y, key, kMuted, s, x + w);
    const int vw = c.textWidth(value, s);
    const int vx = x + w - vw;
    const int dotsFrom = x + c.textWidth(key, s) + 4 * s;
    if (vx - dotsFrom >= 8 * s) {
      const int n = (vx - dotsFrom) / (4 * s) - 1;
      if (n > 0) c.text(dotsFrom, y, std::string(static_cast<size_t>(n), '.'), kDim, s, vx - 2 * s);
    }
    if (vw < w - 40 * s) c.text(vx, y, value, col, s, x + w);
    else c.text(x + 4 * s, y, value, col, s, x + w); // long file names: clip, don't overlap
    y += 9 * s;
  };
  metaLine(t.format, "BRV V" + std::to_string(e.game.formatVersion), kCream);
  metaLine(t.api, "V" + std::to_string(e.game.apiVersion), kCream);
  metaLine(t.screen, t.screenValue, kCream);
  metaLine(t.file, baseName(e.game.path), kCream);
  char plays[64];
  if (rec) {
    std::snprintf(plays, sizeof(plays), t.timesPlayed, rec->plays);
    metaLine(t.played, plays, kLime);
    metaLine(t.timeLabel, formatPlaytime(rec->seconds), kCream);
    metaLine(t.last, rec->last, kLime);
  } else {
    metaLine(t.played, t.neverPlayed, kMuted);
  }

  y += 3 * s;
  const int bh = 17 * s;
  // Pinned to the bottom edge: the panel always reads as a console card.
  const int btnY = L.details.y + L.details.h - pad - bh;

  // Cartridge label fills the space the metadata leaves: barcode seeded by the
  // game id, studio mark, and the console spec. Pure 8-bit decoration.
  const int plateH = btnY - 6 * s - y;
  if (plateH >= 28 * s) {
    const UiRect plate{x, y, w, plateH};
    c.fill(plate, kInk);
    c.fill(UiRect{plate.x, plate.y, plate.w, s}, kEdgeDark);
    c.dither(UiRect{plate.x, plate.y + s, plate.w, s}, kDim, kInk, s);
    c.text(plate.x + 6 * s, plate.y + 5 * s, "MORON BYTES", kPink, s, plate.x + plate.w - 4 * s);
    char no[16];
    std::snprintf(no, sizeof(no), "NO.%03d",
                  static_cast<int>(hashId(e.game.id) % 1000));
    c.text(plate.x + plate.w - c.textWidth(no, s) - 6 * s, plate.y + 5 * s, no, kDim, s);
    // Deterministic bars: same cart always gets the same label.
    const std::uint32_t seed = hashId(e.game.id);
    int bx = plate.x + 6 * s;
    const int barTop = plate.y + 14 * s;
    const int barH = std::max(4 * s, plate.h - 36 * s);
    for (int i = 0; i < 44 && bx < plate.x + plate.w - 7 * s; ++i) {
      const int bw = (1 + static_cast<int>((seed >> (i % 20)) % 3)) * s;
      if ((seed >> (i % 29)) & 1u)
        c.fill(UiRect{bx, barTop, std::min(bw, plate.x + plate.w - 7 * s - bx), barH}, kMuted);
      bx += bw + s;
    }
    if (plate.h >= 44 * s)
      c.text(plate.x + 6 * s, plate.y + plate.h - 9 * s, "BRAVO VC // 160X120 // 256 COLORS",
             kDim, s, plate.x + plate.w - 4 * s);
  }

  if (btnY >= y) {
    const UiRect btn{x, btnY, w, bh};
    c.fill(UiRect{btn.x + 3 * s, btn.y + 3 * s, btn.w, btn.h}, kInk);
    c.bevel(btn, kLime, kLimeLight, kLimeDark, 2 * s);
    const int labelY = btn.y + (btn.h - 5 * s) / 2;
    const int labelW = c.textWidth(t.play, s);
    c.text(btn.x + (btn.w - labelW) / 2, labelY, t.play, kInk, s, btn.x + btn.w - 2 * s);
    if ((m.frame / 24) % 2 == 0) {
      c.text(btn.x + 5 * s, labelY, ">", kInk, s);
      c.text(btn.x + btn.w - 8 * s, labelY, "<", kInk, s);
    }
  }
}

void drawBottom(UiCanvas& c, const LauncherLayout& L, const UiModel& m, int count) {
  const UiStrings& t = m.t();
  const int s = L.scale;
  c.fill(L.bottom, kInk);
  c.fill(UiRect{L.bottom.x, L.bottom.y, L.bottom.w, s}, kEdgeDark);
  c.dither(UiRect{L.bottom.x, L.bottom.y + s, L.bottom.w, s}, kDim, kInk, s);
  const int ty = L.bottom.y + (L.bottom.h - 5 * s) / 2;
  char right[64];
  const std::string total = formatPlaytime(m.state.totalSeconds());
  std::snprintf(right, sizeof(right), t.footerCount, count, total.c_str());
  const int rx = L.bottom.x + L.bottom.w - c.textWidth(right, s) - 8 * s;

  // A shelf is open: its own keys (C/X/DEL) would be invisible in the generic
  // hints, so swap the whole line rather than printing one over the other.
  const char* hints = L.compact ? t.hints : t.hintsWide;
  if (m.openCollection() >= 0) {
    const Collection& shelf =
        m.state.collections()[static_cast<size_t>(m.openCollection())];
    hints = shelf.ids.empty() ? t.emptyCollection : t.collectionHint;
  }
  c.text(L.bottom.x + 8 * s, ty, hints, kMuted, s, rx - 6 * s);
  c.text(rx, ty, right, kCream, s);

  // Transient feedback ("ADDED TO SHOOTERS") floats above the bar.
  if (m.toastFrames > 0 && !m.toast.empty()) {
    const int tw = c.textWidth(m.toast, s);
    const int bx = L.bottom.x + (L.bottom.w - tw) / 2;
    const int by = L.bottom.y - 11 * s;
    c.fill(UiRect{bx - 5 * s, by - 2 * s, tw + 10 * s, 9 * s}, kInk);
    c.outline(UiRect{bx - 5 * s, by - 2 * s, tw + 10 * s, 9 * s}, kLime);
    c.text(bx, by, m.toast, kLime, s);
  }
}

// Shared modal shell: dimmed backdrop, hard shadow, chunky bevel, title strip.
UiRect modalBox(UiCanvas& c, int w, int h) {
  const int x = (c.width() - w) / 2;
  const int y = (c.height() - h) / 2;
  c.fillAlpha(UiRect{0, 0, c.width(), c.height()}, kInk, 168);
  c.fill(UiRect{x + 4, y + 4, w, h}, kInk);
  c.bevel(UiRect{x, y, w, h}, kPanelAlt, kEdge, kInk, 4);
  return {x, y, w, h};
}

void drawNameDialog(UiCanvas& c, const LauncherLayout& L, const UiModel& m) {
  const UiStrings& t = m.t();
  const int s = L.scale;
  const int w = std::min(230 * s, c.width() - 16 * s);
  const int h = 56 * s;
  const UiRect box = modalBox(c, w, h);
  const int pad = 8 * s;

  const char* title = m.nameIsRename ? t.renameTitle : t.newCollection;
  c.fill(UiRect{box.x, box.y + 2 * s, box.w, 14 * s}, kEdgeDark);
  c.text(box.x + pad, box.y + 6 * s, title, kLime, s, box.x + box.w - pad);

  const UiRect field{box.x + pad, box.y + 19 * s, box.w - 2 * pad, 14 * s};
  c.bevel(field, kInk, kLime, kEdgeDark, 2);
  const int fy = field.y + (field.h - 5 * s) / 2;
  c.text(field.x + 5 * s, fy, m.nameInput, kCream, s, field.x + field.w - 5 * s);
  if ((m.frame / 18) % 2 == 0) {
    const int cx = field.x + 5 * s + c.textWidth(m.nameInput, s) + (m.nameInput.empty() ? 0 : s);
    c.fill(UiRect{cx, fy, s, 5 * s}, kLime);
  }

  // Live preview of the sanitized name, or the reason it was refused. The font
  // is uppercase-only, so show exactly what will be saved.
  const std::string clean = sanitizeCollectionName(m.nameInput);
  if (!m.nameError.empty()) {
    c.text(field.x + 5 * s, field.y + field.h + 3 * s, m.nameError, kPink, s,
           box.x + box.w - pad);
  } else if (!clean.empty() && clean != m.nameInput) {
    c.text(field.x + 5 * s, field.y + field.h + 3 * s, std::string("= ") + clean, kDim, s,
           box.x + box.w - pad);
  }

  c.text(box.x + pad, box.y + h - 9 * s, t.dialogHints, kMuted, s, box.x + box.w - pad);
}

void drawDeleteDialog(UiCanvas& c, const LauncherLayout& L, const UiModel& m) {
  const UiStrings& t = m.t();
  const int s = L.scale;
  const int w = std::min(230 * s, c.width() - 16 * s);
  const int h = 48 * s;
  const UiRect box = modalBox(c, w, h);
  const int pad = 8 * s;
  char msg[160];
  const char* name = "";
  if (m.pendingDelete >= 0 && m.pendingDelete < m.state.collectionCount())
    name = m.state.collections()[static_cast<size_t>(m.pendingDelete)].name.c_str();
  std::snprintf(msg, sizeof(msg), t.deleteConfirm, name);

  // Title strip + body + hint, each on its own band: the earlier version drew
  // the prompt and the key hints on adjacent pixels and they collided.
  c.fill(UiRect{box.x, box.y + 2 * s, box.w, 14 * s}, kEdgeDark);
  c.text(box.x + pad, box.y + 6 * s, t.deleteTitle, kPink, s, box.x + box.w - pad);
  c.text(box.x + pad, box.y + 21 * s, msg, kCream, s, box.x + box.w - pad);
  c.text(box.x + pad, box.y + h - 9 * s, t.deleteHints, kMuted, s, box.x + box.w - pad);
}

void drawImportDialog(UiCanvas& c, const LauncherLayout& L, const UiModel& m) {
  const UiStrings& t = m.t();
  const int s = L.scale;
  const int w = std::min(230 * s, c.width() - 16 * s);
  const int h = 48 * s;
  const UiRect box = modalBox(c, w, h);
  const int pad = 8 * s;
  char msg[160];
  std::snprintf(msg, sizeof(msg), t.importFound, static_cast<int>(m.importFound.size()));
  c.fill(UiRect{box.x, box.y + 2 * s, box.w, 14 * s}, kEdgeDark);
  c.text(box.x + pad, box.y + 6 * s, t.importTitle, kLime, s, box.x + box.w - pad);
  c.text(box.x + pad, box.y + 21 * s, msg, kCream, s, box.x + box.w - pad);
  c.text(box.x + pad, box.y + h - 9 * s, t.importHints, kMuted, s, box.x + box.w - pad);
}

// Folders the import key searches for loose .brv packages (downloads, desktop,
// the exe folder and the current folder).
std::vector<std::string> importSearchRoots() {
  std::vector<std::string> roots;
  roots.push_back(".");
  const std::string base = appBasePath();
  if (!base.empty()) {
    const std::string dir = base.substr(0, base.size() - 1);
    if (!dir.empty()) roots.push_back(dir);
  }
#ifdef _WIN32
  const char* prof = std::getenv("USERPROFILE");
  if (prof && *prof) {
    roots.push_back(std::string(prof) + "\\Downloads");
    roots.push_back(std::string(prof) + "\\Desktop");
  }
#else
  roots.push_back("/roms/ports");
  roots.push_back("/roms/roms");
#endif
  return roots;
}

void ensureSelectionVisible(UiModel& m, const LauncherLayout& L) {
  if (L.columns <= 0) return;
  int selRow = m.selected / L.columns;
  if (selRow < m.firstRow) m.firstRow = selRow;
  if (selRow >= m.firstRow + L.rows) m.firstRow = selRow - L.rows + 1;
  if (m.firstRow < 0) m.firstRow = 0;
}

void clampSelection(UiModel& m, const LauncherLayout& L, const std::vector<int>& idx) {
  if (idx.empty()) { m.selected = 0; m.firstRow = 0; return; }
  int n = static_cast<int>(idx.size());
  int cols = L.columns > 0 ? L.columns : 1;
  int lastRow = (n - 1) / cols;
  int maxFirst = lastRow >= L.rows ? lastRow - L.rows + 1 : 0;
  if (m.firstRow > maxFirst) m.firstRow = maxFirst;
  if (m.selected >= n) m.selected = n - 1;
  if (m.selected < 0) m.selected = 0;
  ensureSelectionVisible(m, L);
}

bool loadPngFile(const std::string& path, std::vector<std::uint8_t>& out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
  return !out.empty();
}

void loadBranding(UiModel& m) {
  const std::string base = appBasePath();
  const std::string candidates[] = {
      base + "assets/branding/bravo_text_logo.png",
      "assets/branding/bravo_text_logo.png",
      base + "bravo_text_logo.png",
      "bravo_text_logo.png",
      "../Source/assets/branding/bravo_text_logo.png",
  };
  for (const std::string& path : candidates) {
    std::vector<std::uint8_t> bytes;
    if (!loadPngFile(path, bytes)) continue;
    std::string err;
    if (decodeRgbaPng(bytes, m.logoW, m.logoH, m.logo, err)) {
      m.hasLogo = true;
      return;
    }
  }
}

void loadGames(UiModel& m) {
  // B11: the scan keeps only the raw cover PNG bytes per game; decoding happens
  // lazily in drawGrid/drawDetails through the bounded LRU CoverCache.
  m.gamesFolder = defaultGamesFolder();
  std::vector<LibraryEntry> games;
  scanGameFolder(m.gamesFolder, games, m.warnings);
  // Imported packages live in the user folder when the exe folder is read-only
  // (Windows installer under Program Files) or in bravo_data/games elsewhere.
  {
    const std::string userDir = userGamesFolder();
    std::error_code lec;
    if (!fs::equivalent(pathFromUtf8(userDir), pathFromUtf8(m.gamesFolder), lec)) {
      std::vector<LibraryEntry> more;
      std::vector<std::string> warn2;
      scanGameFolder(userDir, more, warn2);
      for (auto& w : warn2) m.warnings.push_back(w);
      for (auto& e : more) {
        std::string fname = e.path.substr(e.path.find_last_of("/\\") + 1);
        bool dup = false;
        for (const auto& g : games) {
          if (!g.id.empty() && g.id == e.id) { dup = true; break; }
        }
        if (!dup) games.push_back(std::move(e));
      }
    }
  }
  m.covers.reset();
  m.covers.setCapacity(24);
  m.entries.clear();
  m.entries.reserve(games.size());
  for (size_t i = 0; i < games.size(); ++i) {
    Entry e;
    e.game = std::move(games[i]);
    e.pal = e.game.palette;
    e.coverKey = static_cast<int>(i) + 1;
    m.entries.push_back(std::move(e));
    // Hand the PNG bytes over to the cache; no second copy stays in the entry.
    m.covers.add(std::move(m.entries.back().game.coverPng));
  }
  m.covers.setDecode([](const std::vector<std::uint8_t>& png, SpriteSheet& out,
                        std::string& err) {
    if (!decodeIndexedPng(png, out, err)) return false;
    out.transparentIndex = -1;
    return true;
  });
  m.covers.setFallback([&m](int index) {
    if (index < 0 || index >= static_cast<int>(m.entries.size())) return SpriteSheet{};
    return makeFallbackCover(m.entries[static_cast<size_t>(index)].game);
  });
}

void saveState(UiModel& m) {
  m.state.setLanguage(languageCode(m.lang));
  // B9: the last view (search text, sort order, open shelf) survives restarts.
  m.state.setQuery(m.query);
  m.state.setSortMode(m.sortMode);
  const int ci = m.openCollection();
  m.state.setShelf(ci >= 0 ? m.state.collections()[static_cast<size_t>(ci)].name
                           : std::string());
  m.state.save(defaultLauncherStatePath());
}

} // namespace

std::string showLauncher(const std::string& startupToast) {
  StartupTimer startup;
  UiCanvas canvas;
  std::string err;
  int W = 0, H = 0; // 0 = use the real screen (desktop or R36S panel)
  if (const char* e = std::getenv("BRAVO_UI_W")) W = std::atoi(e);
  if (const char* e = std::getenv("BRAVO_UI_H")) H = std::atoi(e);
  if (!canvas.create("Bravo \u2014 A Moron Bytes Game Studio Product", W, H, err)) {
    std::cerr << "Bravo launcher: " << err << "\n";
    return {};
  }

  startup.mark("window");
  const char* shotPath = std::getenv("BRAVO_UI_SHOT");
  int shotFrames = 3;
  if (const char* f = std::getenv("BRAVO_UI_FRAMES")) shotFrames = std::atoi(f);

  UiModel m;
  m.state.load(defaultLauncherStatePath(), err);
  m.lang = languageFromCode(m.state.language());
  // B9: restore the last search text, sort order and open shelf.
  m.sortMode = m.state.sortMode();
  m.query = m.state.query();
  if (!m.state.shelf().empty()) {
    for (int i = 0; i < m.collectionCount(); ++i) {
      if (m.state.collections()[static_cast<size_t>(i)].name == m.state.shelf()) {
        m.category = 2 + i;
        break;
      }
    }
  }
  loadBranding(m);
  loadGames(m);
  startup.mark("library");

  // Collections remember manifest ids; drop entries whose .brv is gone.
  {
    std::vector<std::string> ids;
    for (auto& e : m.entries) ids.push_back(e.game.id);
    if (m.state.pruneCollections(ids) > 0) saveState(m);
  }
  if (!startupToast.empty()) m.notify(startupToast);

  // Screenshot hooks: desktop keyboard/mouse injection is unreliable on a live
  // machine, so captures open a shelf or a dialog directly from the env.
  if (const char* e = std::getenv("BRAVO_UI_CATEGORY")) {
    m.category = std::atoi(e);
    clampCategory(m);
  }
  if (const char* e = std::getenv("BRAVO_UI_OVERLAY")) {
    const int which = std::atoi(e);
    if (which == 1) {
      m.overlay = 1;
      m.nameIsRename = false;
      m.nameInput = "Shooters";
    } else if (which == 2) {
      m.overlay = 1;
      m.nameIsRename = true;
      m.nameInput = m.collectionCount() > 0 ? m.state.collections()[0].name : "RPG";
    } else if (which == 3 && m.collectionCount() > 0) {
      m.overlay = 2;
      m.pendingDelete = 0;
    } else if (which == 4) {
      m.notify("ADDED TO SHOOTERS");
    } else if (which == 5) {
      m.overlay = 1;
      m.nameIsRename = false;
      m.nameInput = "SHOOTERS";
      m.nameError = m.t().nameTaken;
    } else if (which == 6) {
      m.overlay = 1;
      m.nameIsRename = false;
      m.nameInput.clear();
      m.nameError = m.t().nameEmpty;
    } else if (which == 7) {
      // Import prompt with the real candidates found on disk.
      m.importFound.clear();
      for (const std::string& root : importSearchRoots())
        bravo::findBrvCandidates(root, m.importFound, 3);
      if (m.importFound.empty()) m.notify(m.t().importNone);
      else m.overlay = 3;
      if (std::getenv("BRAVO_UI_IMPORT_YES") && !m.importFound.empty()) {
        int imported = 0;
        for (const std::string& src : m.importFound) {
          std::string out, err;
          if (bravo::importBrvFile(src, out, err)) ++imported;
        }
        const int total = static_cast<int>(m.importFound.size());
        m.importFound.clear();
        m.overlay = 0;
        loadGames(m);
        char msg[96];
        if (imported == total) std::snprintf(msg, sizeof(msg), m.t().importDone, imported);
        else std::snprintf(msg, sizeof(msg), m.t().importFailed, imported, total - imported);
        m.notify(msg);
      }
    }
  }

  std::string pick;
  int frame = 0;
  bool running = true;
  bool firstFrameReported = false;
  auto reportFirstFrame = [&]() {
    if (firstFrameReported) return;
    firstFrameReported = true;
    startup.mark("first-frame");
    printStartupTiming("launcher", startup);
  };
  while (running) {
    UiInput in;
    if (!canvas.poll(in)) break;
    if (in.fullscreen) canvas.toggleFullscreen();
    clampCategory(m); // a removed shelf must not stay selected

    std::vector<int> idx = filtered(m);
    LauncherLayout L = LauncherLayout::compute(canvas.width(), canvas.height());
    clampSelection(m, L, idx);

    if (m.toastFrames > 0) m.toastFrames -= 1;

    // ---- modal dialogs own the keyboard while open ----
    if (m.overlay == 1) {
      // Name entry: type, backspace edits, Enter commits, Esc/pad B cancels.
      // Backspace must never close the dialog: only cancel/quit do, otherwise
      // deleting the last character would silently throw the name away.
      if (in.cancel || in.quit) {
        m.overlay = 0;
        m.nameInput.clear();
        m.nameError.clear();
        in.quit = false;
        in.back = false;
      } else {
        if (!in.text.empty() && m.nameInput.size() < static_cast<size_t>(kMaxCollectionName + 8)) {
          m.nameInput += in.text;
          m.nameError.clear();
        }
        if (in.back && !m.nameInput.empty()) {
          m.nameInput.pop_back();
          m.nameError.clear();
        }
        if (in.confirm) {
          const std::string name = sanitizeCollectionName(m.nameInput);
          if (m.nameIsRename) {
            const int ci = m.openCollection();
            if (ci >= 0) {
              const std::string from = m.state.collections()[static_cast<size_t>(ci)].name;
              if (name == from) {
                m.overlay = 0; // unchanged: nothing to save
                m.nameError.clear();
              } else if (name.empty()) {
                m.nameError = m.t().nameEmpty;
              } else if (m.state.renameCollection(from, name)) {
                m.overlay = 0;
                m.nameInput.clear();
                m.nameError.clear();
                saveState(m);
                m.notify(m.t().saved);
              } else {
                m.nameError = m.t().nameTaken; // stay open to fix the name
              }
            } else {
              m.overlay = 0;
            }
          } else if (name.empty()) {
            m.nameError = m.t().nameEmpty;
          } else if (m.state.addCollection(name)) {
            m.category = 2 + m.state.collectionCount() - 1;
            m.selected = 0;
            m.firstRow = 0;
            m.overlay = 0;
            m.nameInput.clear();
            m.nameError.clear();
            saveState(m);
            m.notify(m.t().saved);
          } else if (m.state.collectionCount() >= kMaxCollections) {
            m.nameError = m.t().collectionFull;
          } else {
            m.nameError = m.t().nameTaken;
          }
          in.confirm = false;
        }
      }
      // Everything else is swallowed: no game launches from under the dialog.
      in.click = false;
      in.newCollection = in.collectToggle = in.rename = in.deleteItem = false;
      in.up = in.down = in.left = in.right = false;
      idx = filtered(m);
      canvas.setTextInput(true);
      canvas.begin(kBg);
      LauncherLayout L3 = LauncherLayout::compute(canvas.width(), canvas.height());
      drawGrid(canvas, L3, m, idx);
      drawSidebar(canvas, L3, m, idx);
      drawDetails(canvas, L3, m, idx);
      drawHeader(canvas, L3, m);
      drawBottom(canvas, L3, m, static_cast<int>(idx.size()));
      if (m.overlay == 1) drawNameDialog(canvas, L3, m); // not after a commit
      frame++;
      if (shotPath && frame >= shotFrames) {
        if (canvas.capture(shotPath)) std::cout << "Bravo: zapisano " << shotPath << "\n";
        running = false;
      }
      canvas.end();
      reportFirstFrame();
      continue;
    }
    if (m.overlay == 3) {
      if (in.confirm) {
        int imported = 0;
        for (const std::string& src : m.importFound) {
          std::string out, err;
          if (bravo::importBrvFile(src, out, err)) ++imported;
        }
        const int total = static_cast<int>(m.importFound.size());
        m.importFound.clear();
        m.overlay = 0;
        m.warnings.clear();
        loadGames(m);
        m.selected = 0;
        m.firstRow = 0;
        idx = filtered(m);
        char msg[96];
        if (imported == total) {
          std::snprintf(msg, sizeof(msg), m.t().importDone, imported);
          m.notify(msg);
        } else {
          std::snprintf(msg, sizeof(msg), m.t().importFailed, imported, total - imported);
          m.notify(msg);
        }
      } else if (in.quit || in.back || in.cancel) {
        m.importFound.clear();
        m.overlay = 0;
      }
      in.quit = false;
      in.click = false;
      in.newCollection = in.collectToggle = in.rename = in.deleteItem = in.rescan = false;
      in.up = in.down = in.left = in.right = false;
      idx = filtered(m);
      canvas.setTextInput(false);
      canvas.begin(kBg);
      LauncherLayout L5 = LauncherLayout::compute(canvas.width(), canvas.height());
      drawGrid(canvas, L5, m, idx);
      drawSidebar(canvas, L5, m, idx);
      drawDetails(canvas, L5, m, idx);
      drawHeader(canvas, L5, m);
      drawBottom(canvas, L5, m, static_cast<int>(idx.size()));
      drawImportDialog(canvas, L5, m);
      frame++;
      if (shotPath && frame >= shotFrames) {
        if (canvas.capture(shotPath)) std::cout << "Bravo: zapisano " << shotPath << "\n";
        running = false;
      }
      canvas.end();
      reportFirstFrame();
      continue;
    }
    if (m.overlay == 2) {
      if (in.confirm && m.pendingDelete >= 0 &&
          m.pendingDelete < m.state.collectionCount()) {
        const std::string name =
            m.state.collections()[static_cast<size_t>(m.pendingDelete)].name;
        m.state.removeCollection(name);
        m.overlay = 0;
        m.pendingDelete = -1;
        m.category = 0;
        m.selected = 0;
        m.firstRow = 0;
        saveState(m);
      } else if (in.quit || in.back || in.confirm) {
        m.overlay = 0;
        m.pendingDelete = -1;
      }
      in.quit = false;
      in.click = false;
      in.newCollection = in.collectToggle = in.rename = in.deleteItem = false;
      in.up = in.down = in.left = in.right = false;
      idx = filtered(m);
      canvas.setTextInput(false);
      canvas.begin(kBg);
      LauncherLayout L4 = LauncherLayout::compute(canvas.width(), canvas.height());
      drawGrid(canvas, L4, m, idx);
      drawSidebar(canvas, L4, m, idx);
      drawDetails(canvas, L4, m, idx);
      drawHeader(canvas, L4, m);
      drawBottom(canvas, L4, m, static_cast<int>(idx.size()));
      if (m.overlay == 2) drawDeleteDialog(canvas, L4, m); // not after a confirm
      frame++;
      if (shotPath && frame >= shotFrames) {
        if (canvas.capture(shotPath)) std::cout << "Bravo: zapisano " << shotPath << "\n";
        running = false;
      }
      canvas.end();
      reportFirstFrame();
      continue;
    }

    if (in.quit) {
      if (!m.searchFocus) break;
      m.searchFocus = false;
      if (!m.query.empty()) {
        m.query.clear();
        saveState(m);
      }
      m.selected = 0;
      m.firstRow = 0;
      idx = filtered(m);
    }
    if (in.searchFocus && L.sidebar.w > 0) m.searchFocus = true;

    if (!m.searchFocus && in.rescan) {
      m.warnings.clear();
      loadGames(m);
      m.selected = 0;
      m.firstRow = 0;
      idx = filtered(m);
    }

    // Import key: collect loose .brv packages and ask before copying them in.
    if (!m.searchFocus && in.importScan) {
      m.importFound.clear();
      for (const std::string& root : importSearchRoots())
        bravo::findBrvCandidates(root, m.importFound, 3);
      if (m.importFound.empty()) {
        m.notify(m.t().importNone);
      } else {
        m.overlay = 3;
      }
    }

    if (!m.searchFocus && in.language) {
      m.lang = nextLanguage(m.lang);
      saveState(m);
    }

    // B9: T cycles the sort order and it is written to launcher_state.json.
    if (!m.searchFocus && in.sort) {
      m.sortMode = (m.sortMode + 1) % kLibrarySortCount;
      m.selected = 0;
      m.firstRow = 0;
      saveState(m);
      const UiStrings& ts = m.t();
      m.notify(m.sortMode == 0 ? ts.sortAZ : (m.sortMode == 1 ? ts.sortZA : ts.sortRecent));
      idx = filtered(m);
    }

    if (m.searchFocus && !in.text.empty()) {
      std::string typed = in.text;
      if (in.searchFocus) // the "/" that opened the field is not a query char
        typed.erase(std::remove(typed.begin(), typed.end(), '/'), typed.end());
      if (!typed.empty() && m.query.size() < 24) m.query += typed;
      m.selected = 0;
      m.firstRow = 0;
      saveState(m); // B9: search text is remembered
      idx = filtered(m);
    }

    const UiRect chip = languageChip(L);
    const UiRect sbox = searchBoxRect(L);
    const SidebarGeom geom = sidebarGeom(L, m);
    m.collFirst = geom.collFirst;
    const int maxCategory = 1 + m.collectionCount();
    if (in.click && L.sidebar.w > 0 && sbox.contains(in.mouseX, in.mouseY)) {
      m.searchFocus = true;
      in.click = false; // focusing the field must not launch anything
    }
    const bool chipClick = in.click && chip.contains(in.mouseX, in.mouseY);
    int clickedCategory = -1;
    if (L.sidebar.w > 0 && in.click) {
      for (int i = 0; i < 2; ++i)
        if (categoryRow(L, i).contains(in.mouseX, in.mouseY)) clickedCategory = i;
      for (int k = 0; k < geom.collShown; ++k) {
        if (collectionRowRect(L, geom, k).contains(in.mouseX, in.mouseY))
          clickedCategory = 2 + geom.collFirst + k;
      }
      // "+ NEW COLLECTION" starts the create flow, exactly like the N key.
      if (newCollectionRect(L, geom).contains(in.mouseX, in.mouseY)) {
        m.overlay = 1;
        m.nameIsRename = false;
        m.nameInput.clear();
        m.nameError.clear();
        in.click = false;
      }
    }
    if (chipClick) m.lang = nextLanguage(m.lang);
    if (clickedCategory >= 0 && clickedCategory != m.category) {
      m.category = clickedCategory;
      m.selected = 0;
      m.firstRow = 0;
      idx = filtered(m);
    }
    if (chipClick || clickedCategory >= 0) saveState(m);
    if (in.click) m.searchFocus = false; // clicked elsewhere

    // ---- collection keyboard actions ----
    if (!m.searchFocus) {
      if (in.newCollection) {
        m.overlay = 1;
        m.nameIsRename = false;
        m.nameInput.clear();
        m.nameError.clear();
      }
      if (in.collectToggle) {
        const int ci = m.openCollection();
        if (ci < 0) {
          m.notify(m.t().needCollection);
        } else if (!idx.empty()) {
          const std::string& shelf = m.state.collections()[static_cast<size_t>(ci)].name;
          const std::string gid =
              m.entries[static_cast<size_t>(idx[static_cast<size_t>(std::min(
                  m.selected, static_cast<int>(idx.size()) - 1))])].game.id;
          const bool wasMember = m.state.findCollection(shelf)->contains(gid);
          if (wasMember) m.state.removeFromCollection(shelf, gid);
          else m.state.addToCollection(shelf, gid);
          saveState(m);
          char msg[64];
          std::snprintf(msg, sizeof(msg), wasMember ? m.t().removedFrom : m.t().addedTo,
                        shelf.c_str());
          m.notify(msg);
          idx = filtered(m);
          // Reordering moves the game (members first), so keep the cursor on
          // the game the player just toggled instead of on its old position.
          for (size_t k = 0; k < idx.size(); ++k) {
            if (m.entries[static_cast<size_t>(idx[k])].game.id == gid) {
              m.selected = static_cast<int>(k);
              break;
            }
          }
        }
      }
      if (in.rename) {
        const int ci = m.openCollection();
        if (ci < 0) {
          m.notify(m.t().needCollection);
        } else {
          m.overlay = 1;
          m.nameIsRename = true;
          m.nameInput = m.state.collections()[static_cast<size_t>(ci)].name;
          m.nameError.clear();
        }
      }
      if (in.deleteItem) {
        const int ci = m.openCollection();
        if (ci < 0) m.notify(m.t().needCollection);
        else {
          m.overlay = 2;
          m.pendingDelete = ci;
        }
      }
    }

    int n = static_cast<int>(idx.size());
    if (in.left) {
      if (m.selected % L.columns == 0) {
        if (m.category > 0) {
          m.category--;
          m.selected = 0;
          m.firstRow = 0;
          saveState(m); // open shelf is remembered (B9)
        }
      } else m.selected--;
    }
    if (in.right) {
      // "At the end" means the last column or the last game: in compact mode
      // there is no sidebar, so Right is the only way to reach the next shelf.
      if (m.selected % L.columns == L.columns - 1 || m.selected + 1 >= n) {
        if (m.category < maxCategory) {
          m.category++;
          m.selected = 0;
          m.firstRow = 0;
          saveState(m);
        }
      } else m.selected++;
    }
    if (in.up) m.selected = std::max(0, m.selected - L.columns);
    if (in.down) m.selected = std::min(std::max(0, n - 1), m.selected + L.columns);
    if (in.scrollUp) m.selected = std::max(0, m.selected - L.columns);
    if (in.scrollDown) m.selected = std::min(std::max(0, n - 1), m.selected + L.columns);
    idx = filtered(m);
    clampSelection(m, L, idx);

    // Mouse: hover, click on a tile selects it, double click launches (a stray
    // single click on the already-selected tile must not start a game).
    m.hover = -1;
    int clickLaunch = -1;
    for (int i = 0; i < L.visibleTiles(); ++i) {
      int flat = m.firstRow * L.columns + i;
      if (flat >= n) break;
      UiRect r = tileRect(L, flat, m.firstRow);
      if (!r.contains(in.mouseX, in.mouseY)) continue;
      m.hover = flat;
      if (!in.click) continue;
      const auto now = std::chrono::steady_clock::now();
      const int sinceMs = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                  now - m.clickTileTime).count());
      switch (resolveTileClick(m.selected, flat, m.clickTileFlat, sinceMs)) {
        case TileClick::Select:
          m.selected = flat;
          m.clickTileFlat = flat;
          m.clickTileTime = now;
          break;
        case TileClick::Launch:
          clickLaunch = flat;
          m.clickTileFlat = -1;
          break;
        case TileClick::Arm:
          m.clickTileFlat = flat;
          m.clickTileTime = now;
          break;
        case TileClick::None:
          break;
      }
    }
    {
      int s = L.scale, pad = 9 * s;
      UiRect details = L.details;
      int btnY = details.y + details.h - 26 * s;
      UiRect btn{details.x + pad, btnY, details.w - 2 * pad, 17 * s};
      if (in.click && btn.contains(in.mouseX, in.mouseY)) clickLaunch = m.selected;
    }

    // Enter in the search field applies the filter instead of launching.
    if (m.searchFocus && in.confirm) {
      m.searchFocus = false;
      in.confirm = false;
    }

    if ((in.confirm || clickLaunch >= 0) && !idx.empty()) {
      int chosen = clickLaunch >= 0 ? clickLaunch : m.selected;
      chosen = std::min(chosen, static_cast<int>(idx.size()) - 1);
      const Entry& e = m.entries[static_cast<size_t>(idx[static_cast<size_t>(chosen)])];
      pick = e.game.path;
      m.state.markPlayed(e.game.id, e.game.path, nowTimestamp());
      saveState(m);
      running = false;
      continue;
    }
    if (in.back) {
      // Backspace edits the search first, then leaves the category, then quits.
      if (m.searchFocus) {
        if (!m.query.empty()) { m.query.pop_back(); saveState(m); }
        else m.searchFocus = false;
        m.selected = 0;
        m.firstRow = 0;
        idx = filtered(m);
        clampSelection(m, L, idx);
      } else if (!m.query.empty()) {
        m.query.clear();
        saveState(m);
        m.selected = 0;
        m.firstRow = 0;
        idx = filtered(m);
        clampSelection(m, L, idx);
      } else if (m.category > 0) {
        m.category = 0;
        m.selected = 0;
        m.firstRow = 0;
        idx = filtered(m);
      } else {
        break;
      }
    }

    // ---- draw ----
    canvas.setTextInput(m.searchFocus); // only a focused field needs text input
    canvas.begin(kBg);
    LauncherLayout L2 = LauncherLayout::compute(canvas.width(), canvas.height());
    m.firstRow = LauncherLayout::scrollRow(m.selected, L2.columns, L2.rows);
    m.frame = frame;
    idx = filtered(m);
    drawGrid(canvas, L2, m, idx);
    drawSidebar(canvas, L2, m, idx);
    drawDetails(canvas, L2, m, idx);
    drawHeader(canvas, L2, m);
    drawBottom(canvas, L2, m, static_cast<int>(idx.size()));
    frame++;
    if (shotPath && frame >= shotFrames) {
      if (canvas.capture(shotPath)) std::cout << "Bravo: zapisano " << shotPath << "\n";
      running = false;
    }
    canvas.end();
    reportFirstFrame();
  }
  canvas.destroy();
  // B11: memory numbers when BRAVO_MEMORY is set (cover cache + process RSS).
  if (const char* mem = std::getenv("BRAVO_MEMORY")) {
    if (*mem && !(mem[0] == '0' && mem[1] == '\0')) {
      const CoverCache::Stats& st = m.covers.stats();
      std::cout << "Bravo: pamiec: gry=" << st.total << " z_png=" << st.withPng
                << " zdekodowane=" << st.decodedCount << "/" << st.total
                << " dekodowania=" << st.decodeCalls << " awaryjne=" << st.fallbacks
                << " wysuniete=" << st.evictions
                << " png=" << formatMemoryBytes(st.pngBytes)
                << " piksele=" << formatMemoryBytes(st.decodedBytes)
                << " rss=" << formatMemoryBytes(processMemoryBytes()) << "\n";
      std::cout.flush();
    }
  }
  return pick;
}

int runLauncherLoop() {
  std::string startupToast;
  for (;;) {
    std::string pick = showLauncher(startupToast);
    startupToast.clear();
    if (pick.empty()) return 0;
    const auto started = std::chrono::steady_clock::now();
    int exitCode = 0;
    int crashCode = 0;
    // B14: a game that crashes (access violation, divide by zero, abort,
    // uncaught exception) or fails at run time lands back in the launcher.
    const bool normal = runGuarded([&]() { exitCode = runGame(pick); }, crashCode);
    const long long spentMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                                  std::chrono::steady_clock::now() - started).count();
    // B8: millisecond-accurate playtime, sub-second remainders carry over.
    // Record the session after the fact: the launcher already saved "played",
    // this adds the accumulated time. A corrupt state file must not be clobbered.
    const std::string statePath = defaultLauncherStatePath();
    LauncherState state;
    std::string err;
    const bool stateOk = state.load(statePath, err);
    if (stateOk) {
      state.addPlaytimeMs("", pick, spentMs);
      state.save(statePath);
    }
    if (!normal || exitCode != 0) {
      const int code = normal ? exitCode : (crashCode ? crashCode : 1);
      if (!normal) SDL_Quit(); // release a window/device a crashed run left open
      char msg[160];
      const Language lang = stateOk ? languageFromCode(state.language()) : Language::English;
      std::snprintf(msg, sizeof(msg), uiStrings(lang).gameCrashed, code);
      startupToast = msg;
      std::cerr << "Bravo: " << startupToast << " (" << pick << ")\n";
      std::cerr.flush();
    }
  }
}

} // namespace bravo
