#pragma once
#include "assets.h"
#include "launcher_layout.h"
#include "palette.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace bravo {

// Native-resolution UI drawing for the launcher (menus, not the 160x120 game
// canvas). Keeps SDL out of the header so launcher code stays portable.
struct UiInput {
  bool up = false, down = false, left = false, right = false;
  bool confirm = false, back = false, rescan = false, fullscreen = false;
  bool language = false;   // L key / pad Y: cycle UI language
  bool sort = false;       // T key: cycle cover-grid sort order (B9)
  bool quit = false;       // Esc: quit unless the caller consumes it
  bool searchFocus = false; // "/" focuses the search field
  bool click = false;
  int mouseX = 0, mouseY = 0;
  bool scrollUp = false, scrollDown = false;
  // Custom collections: N creates one, C toggles the selected game's membership,
  // X renames, Delete removes the shelf.
  bool newCollection = false;
  bool collectToggle = false;
  bool rename = false;
  bool deleteItem = false;
  bool importScan = false; // I / pad X: look for .brv files to import
  bool cancel = false;     // pad B / Back: closes a dialog without editing text
  std::string text;        // printable characters typed this frame (search)
};

class UiCanvas {
public:
  UiCanvas();
  ~UiCanvas();
  UiCanvas(const UiCanvas&) = delete;
  UiCanvas& operator=(const UiCanvas&) = delete;

  bool create(const std::string& title, int w, int h, std::string& errorOut);
  void destroy();
  bool alive() const { return renderer_ != nullptr; }
  int width() const { return width_; }
  int height() const { return height_; }

  // Frame
  void begin(Color background);
  void end(); // present
  void fill(UiRect r, Color c);
  void fillAlpha(UiRect r, Color c, int alpha);
  void outline(UiRect r, Color c);
  // Fills with a checkerboard of a/b (classic 1-bit dither, never a gradient).
  void dither(UiRect r, Color a, Color b, int cell);
  // Chunky raised frame: face, light top/left edge, dark bottom/right edge.
  void bevel(UiRect r, Color face, Color light, Color dark, int t);
  void vgrad(UiRect r, Color top, Color bottom);
  void hline(int x, int y, int w, Color c);

  // Pixel text (3x5 glyphs scaled). Returns advance width. maxX clips.
  int text(int x, int y, const std::string& s, Color c, int scale, int maxX = 1 << 30);
  int textWidth(const std::string& s, int scale) const;

  // Images: indexed sprite sheet + palette -> cached SDL texture.
  void drawSheet(int key, const SpriteSheet& sheet, const Palette& pal,
                 UiRect dst, int srcX, int srcY, int srcW, int srcH);
  void drawSheetScaled(int key, const SpriteSheet& sheet, const Palette& pal,
                       UiRect dst);
  // Preserves aspect ratio and centers inside the box (covers are never squashed).
  void drawSheetFit(int key, const SpriteSheet& sheet, const Palette& pal,
                    UiRect box);
  // RGBA image (branding logo) fitted into the box, aspect preserved.
  void drawRgbaFit(int key, int w, int h, const std::vector<std::uint8_t>& rgba, UiRect box);

  // Saves the current backbuffer as a binary PPM (verification/screenshots).
  bool capture(const std::string& ppmPath);

  // Input: polls SDL events, returns false if the window should close.
  bool poll(UiInput& in);
  void setTitle(const std::string& title);
  void toggleFullscreen();
  // Text input is only enabled while a field is focused: keeping it on lets an
  // IME swallow ordinary key presses, which looks like "the keyboard stopped
  // working". Cheap to call every frame (no-ops when the state is unchanged).
  void setTextInput(bool on);

private:
  void openDevices();
  void handleAxis(int axis, float value, UiInput& in);

  void* window_ = nullptr;
  void* renderer_ = nullptr;
  std::map<int, void*> textures_;
  int width_ = 0, height_ = 0;
  void* gamepad_ = nullptr;   // SDL_GameController*
  void* joystick_ = nullptr;  // raw fallback: R36S has no SDL mapping
  bool axisLatch_[4] = {false, false, false, false}; // up, down, left, right
  bool textInputOn_ = false;
};

} // namespace bravo
