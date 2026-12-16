#pragma once
#include "framebuffer.h"
#include <string>

namespace bravo {

// In-game debug overlay (B1). Toggled with F3 (or started on with
// BRAVO_DEBUG=1). The frame-time math lives here, without SDL, so it can be
// tested deterministically; draw() paints the finished frame in the top-left
// corner using palette index 0 as the box and 15 as the text colour.
class DebugOverlay {
public:
  bool visible = false;
  void toggle() { visible = !visible; }

  // Call once per rendered frame with the wall-clock interval in seconds.
  void frame(double seconds);
  void reset();
  double fps() const { return fps_; }
  double frameMs() const { return frameMs_; }
  double worstMs() const { return worstMs_; }
  int frames() const { return frames_; }

  // Paints the overlay over the frame. `extra` lines (split on '\n') appear
  // below the FPS line, e.g. the VM instruction count or the game id.
  void draw(Framebuffer& fb, const std::string& extra = {}) const;

  // Formats "(fps, frame ms, worst ms)" for the overlay; clamped to ASCII.
  static std::string statusLine(double fps, double frameMs, double worstMs);

private:
  int frames_ = 0;
  double accum_ = 0.0;
  double fps_ = 0.0;
  double frameMs_ = 0.0;
  double worstMs_ = 0.0;
};

} // namespace bravo
