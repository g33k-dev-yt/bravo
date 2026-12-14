#include "framebuffer.h"
#include "font3x5.h"
#include "palette.h"
#include <algorithm>
#include <cstdlib>

namespace bravo {

Framebuffer::Framebuffer() : pixels(kPixels, kDefaultBg) {}

void Framebuffer::clear(std::uint8_t colorIndex) {
  std::fill(pixels.begin(), pixels.end(), colorIndex);
}

bool Framebuffer::setPixel(int x, int y, std::uint8_t colorIndex) {
  if (x < 0 || x >= kWidth || y < 0 || y >= kHeight) return false;
  pixels[y * kWidth + x] = colorIndex;
  return true;
}

std::uint8_t Framebuffer::getPixel(int x, int y) const {
  if (x < 0 || x >= kWidth || y < 0 || y >= kHeight) return 0;
  return pixels[y * kWidth + x];
}

void Framebuffer::fillRect(int x, int y, int w, int h, std::uint8_t colorIndex) {
  if (w <= 0 || h <= 0) return;
  int x0 = std::max(x, 0), y0 = std::max(y, 0);
  int x1 = std::min(x + w, kWidth), y1 = std::min(y + h, kHeight);
  for (int yy = y0; yy < y1; ++yy)
    for (int xx = x0; xx < x1; ++xx)
      pixels[yy * kWidth + xx] = colorIndex;
}

void Framebuffer::outlineRect(int x, int y, int w, int h, std::uint8_t colorIndex) {
  if (w <= 0 || h <= 0) return;
  fillRect(x, y, w, 1, colorIndex);
  fillRect(x, y + h - 1, w, 1, colorIndex);
  fillRect(x, y, 1, h, colorIndex);
  fillRect(x + w - 1, y, 1, h, colorIndex);
}

void Framebuffer::line(int x1, int y1, int x2, int y2, std::uint8_t colorIndex) {
  int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
  int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    setPixel(x1, y1, colorIndex);
    if (x1 == x2 && y1 == y2) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x1 += sx; }
    if (e2 <= dx) { err += dx; y1 += sy; }
  }
}

int Framebuffer::text(int x, int y, const std::string& value, std::uint8_t colorIndex) {
  int cx = x, cy = y;
  for (char c : value) {
    if (c == '\n') { cx = x; cy += 7; continue; }
    if (c == ' ') { cx += 4; continue; }
    const auto& g = glyphFor(c);
    for (int row = 0; row < 5; ++row)
      for (int col = 0; col < 3; ++col)
        if (g[row] & (1 << (2 - col))) setPixel(cx + col, cy + row, colorIndex);
    cx += 4;
  }
  return cx - x;
}

} // namespace bravo
