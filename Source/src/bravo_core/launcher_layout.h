#pragma once
#include <algorithm>

namespace bravo {

struct UiRect {
  int x = 0, y = 0, w = 0, h = 0;
  bool contains(int px, int py) const {
    return px >= x && py >= y && px < x + w && py < y + h;
  }
};

// Mouse policy for the cover grid: a single click only selects. A stray click
// on the already-selected tile must not start a game, so launching needs a
// second click on the same tile within kDoubleClickMs.
inline constexpr int kDoubleClickMs = 450;
inline bool isDoubleClickLaunch(int armedFlat, int clickedFlat, int sinceMs) {
  return armedFlat == clickedFlat && sinceMs >= 0 && sinceMs <= kDoubleClickMs;
}

// What a click on a cover tile should do. Selection and arming are merged:
// a click that changes the selection also arms it, so a later quick click on
// the same tile launches.
enum class TileClick { None, Select, Arm, Launch };

inline TileClick resolveTileClick(int selected, int flat, int armedFlat, int sinceMs) {
  if (selected != flat) return TileClick::Select;
  if (isDoubleClickLaunch(armedFlat, flat, sinceMs)) return TileClick::Launch;
  return TileClick::Arm;
}

// Responsive launcher layout (LaunchBox-like): sidebar | cover grid | details,
// plus a bottom status bar. Desktop gets the sidebar; small screens (R36S)
// switch to compact mode without the sidebar so everything stays usable.
struct LauncherLayout {
  bool compact = false;
  int scale = 2;          // text scale for the UI font
  UiRect header, sidebar, grid, details, bottom;
  int gridTop = 0;        // first usable y inside the grid (below the label row)
  int columns = 4, rows = 3, gap = 12, tileW = 96, tileH = 120;

  static LauncherLayout compute(int W, int H) {
    LauncherLayout L;
    L.scale = std::max(1, H / 300);          // 480 -> 1, 720 -> 2, 1080 -> 3
    const int headerBar = std::max(24, 22 * L.scale);
    const int bar = std::max(18, 14 * L.scale);
    L.compact = W < 900;
    L.header = {0, 0, W, headerBar};
    L.bottom = {0, H - bar, W, bar};
    int bodyY = headerBar;
    int bodyH = H - headerBar - bar;
    if (L.compact) {
      // No sidebar. Details on the right but narrower; grid keeps 2-3 columns.
      int detailsW = std::max(150, W * 34 / 100);
      L.sidebar = {0, bodyY, 0, bodyH};
      L.details = {W - detailsW, bodyY, detailsW, bodyH};
      L.grid = {0, bodyY, W - detailsW, bodyH};
      L.columns = W < 620 ? 2 : 3;
    } else {
      int sideW = std::min(260, std::max(170, W * 16 / 100));
      int detailsW = std::min(360, std::max(240, W * 26 / 100));
      L.sidebar = {0, bodyY, sideW, bodyH};
      L.grid = {sideW, bodyY, W - sideW - detailsW, bodyH};
      L.details = {W - detailsW, bodyY, detailsW, bodyH};
      L.columns = std::max(2, (L.grid.w - 24) / 120);
    }
    int labelH = 14 * L.scale;
    L.gridTop = L.grid.y + labelH;
    L.rows = std::max(1, (L.grid.h - labelH - 24) / (110 + 24));
    int gap = std::max(6, 8 * L.scale / 2);
    L.gap = gap;
    int usableW = L.grid.w - gap * (L.columns + 1);
    L.tileW = std::max(48, usableW / std::max(1, L.columns));
    L.tileH = std::max(46, (L.grid.h - labelH) / std::max(1, L.rows) - gap);
    return L;
  }

  // Tile rectangle for index i (0-based in the full list). Height excludes the
  // title strip, which is drawn directly underneath inside the same cell.
  UiRect tileAt(int index) const {
    if (columns <= 0) return {};
    int col = index % columns;
    int row = index / columns;
    int x = grid.x + gap + col * (tileW + gap);
    int y = gridTop + gap + row * (tileH + gap);
    return {x, y, tileW, tileH - 13 * scale};
  }

  int visibleTiles() const { return columns * rows; }

  // First row index visible for a scroll offset in rows.
  static int scrollRow(int selected, int columns, int rows) {
    if (rows <= 0) return 0;
    int selRow = selected / std::max(1, columns);
    if (selRow < rows) return 0;
    return selRow - rows + 1;
  }
};

} // namespace bravo
