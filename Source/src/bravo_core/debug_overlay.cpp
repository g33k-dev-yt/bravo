#include "debug_overlay.h"
#include <algorithm>
#include <cstdio>
#include <vector>

namespace bravo {

void DebugOverlay::reset() {
  frames_ = 0;
  accum_ = 0.0;
  fps_ = 0.0;
  frameMs_ = 0.0;
  worstMs_ = 0.0;
}

void DebugOverlay::frame(double seconds) {
  if (!(seconds >= 0.0)) return; // ignore negative/NaN clocks
  if (seconds > 1.0) seconds = 1.0; // a stall must not poison the average
  frames_ += 1;
  accum_ += seconds;
  const double ms = seconds * 1000.0;
  if (ms > worstMs_) worstMs_ = ms;
  if (accum_ >= 0.5) {
    fps_ = static_cast<double>(frames_) / accum_;
    frameMs_ = accum_ * 1000.0 / static_cast<double>(frames_);
    frames_ = 0;
    accum_ = 0.0;
  }
}

std::string DebugOverlay::statusLine(double fps, double frameMs, double worstMs) {
  char buf[80];
  std::snprintf(buf, sizeof(buf), "FPS %.1f  FRAME %.1f MS  MAX %.1f MS", fps, frameMs, worstMs);
  std::string out;
  for (char* p = buf; *p; ++p)
    if (static_cast<unsigned char>(*p) >= 32 && static_cast<unsigned char>(*p) < 127) out += *p;
  return out;
}

void DebugOverlay::draw(Framebuffer& fb, const std::string& extra) const {
  std::vector<std::string> lines;
  lines.push_back(statusLine(fps_, frameMs_, worstMs_));
  size_t start = 0;
  while (start <= extra.size()) {
    const size_t nl = extra.find('\n', start);
    const std::string line = extra.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
    if (!line.empty()) lines.push_back(line);
    if (nl == std::string::npos) break;
    start = nl + 1;
  }
  // Longest line determines the box width; never wider than the screen.
  size_t longest = 0;
  for (const auto& l : lines) longest = std::max(longest, l.size());
  int boxW = static_cast<int>(longest) * 4 + 5;
  if (boxW > Framebuffer::kWidth) boxW = Framebuffer::kWidth;
  const int boxH = static_cast<int>(lines.size()) * 7 + 3;
  fb.fillRect(0, 0, boxW, boxH, 0);
  fb.outlineRect(0, 0, boxW, boxH, 15);
  int y = 2;
  for (const auto& l : lines) {
    fb.text(2, y, l, 15);
    y += 7;
  }
}

} // namespace bravo
