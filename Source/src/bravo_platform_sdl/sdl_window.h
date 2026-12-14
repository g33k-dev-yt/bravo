#pragma once
#include "framebuffer.h"
#include "input.h"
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
  bool present(const Framebuffer& fb);
  bool present(const Framebuffer& fb, const Palette& palette);
  void shutdown();
  Buttons buttons() const;      // snapshot from SDL keyboard state
  // Drops remembered short taps. Called after a simulation step consumed them.
  void consumePresses() { latch_.clear(); }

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
};

} // namespace bravo
