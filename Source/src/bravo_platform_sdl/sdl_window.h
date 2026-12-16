#pragma once
#include "framebuffer.h"
#include "input.h"
#include "input_map.h"
#include "palette.h"
#include <array>
#include <string>
#include <vector>

namespace bravo {

// Keyboard mapping (visible in help/README):
//   Arrows / WASD -> up/down/left/right,  Z/X -> a/b, Enter -> start, Shift -> select, Esc -> quit
class SdlWindow {
public:
  SdlWindow();
  ~SdlWindow();
  SdlWindow(const SdlWindow&) = delete;
  SdlWindow& operator=(const SdlWindow&) = delete;

  bool init(std::string& errorOut);
  bool pollEvents();            // false -> quit requested
  // Gamepad handling: opens first connected controller; merged into buttons().
  void refreshGamepad();
  void toggleFullscreen();
  void setTitle(const std::string& title);
  // Games that define on_escape() get Esc delivered as the Start button
  // (pause / back menu) instead of the window closing at once.
  void setEscapeOpensMenu(bool v) { escapeOpensMenu_ = v; }
  bool present(const Framebuffer& fb);
  bool present(const Framebuffer& fb, const Palette& palette);
  void shutdown();
  Buttons buttons() const;      // snapshot from SDL keyboard state
  // Drops remembered short taps. Called after a simulation step consumed them.
  void consumePresses() { latch_.clear(); }
  // Keyboard mapping loaded from bravo_data/input.json (B5); defaults otherwise.
  const InputMap& inputMap() const { return inputMap_; }
  // F12 screenshot request (B4) / F3 debug overlay toggle request (B1).
  bool takeScreenshotRequest() { const bool v = screenshotRequested_; screenshotRequested_ = false; return v; }
  bool takeDebugToggle() { const bool v = debugToggleRequested_; debugToggleRequested_ = false; return v; }

private:
  void* window_ = nullptr;
  void* renderer_ = nullptr;
  void* texture_ = nullptr;
  bool quit_ = false;
  bool initialized_ = false;
  bool fullscreen_ = false;
  void* gamepad_ = nullptr;  // SDL_GameController*
  void* joystick_ = nullptr; // SDL_Joystick* raw fallback (R36S has no mapping)
  int quitHold_ = 0;         // frames Select+Start has been held (built-in exit)
  PressLatch latch_;         // short taps between frames, see input.h
  InputMap inputMap_;
  std::vector<int> keyToButton_; // indexed by SDL scancode, -1 = unmapped
  bool screenshotRequested_ = false;
  bool debugToggleRequested_ = false;
  bool shotComboHeld_ = false;
  bool escapeOpensMenu_ = false;
  bool keyButton(int scancode, Button& out) const;
};

} // namespace bravo
