#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace bravo {

// Logical Bravo Virtual Console screen: fixed 160x120, 8-bit palette indices.
struct Framebuffer {
  static constexpr int kWidth = 160;
  static constexpr int kHeight = 120;
  static constexpr int kPixels = kWidth * kHeight;

  std::vector<std::uint8_t> pixels; // index = y*kWidth+x, value 0..255

  Framebuffer();
  void clear(std::uint8_t colorIndex);
  bool setPixel(int x, int y, std::uint8_t colorIndex); // false if clipped
  std::uint8_t getPixel(int x, int y) const;            // 0 if out of bounds
  void fillRect(int x, int y, int w, int h, std::uint8_t colorIndex);
  void outlineRect(int x, int y, int w, int h, std::uint8_t colorIndex);
  void line(int x1, int y1, int x2, int y2, std::uint8_t colorIndex);
  // Built-in pixel font (3x5, advance 4). Returns width drawn.
  int text(int x, int y, const std::string& value, std::uint8_t colorIndex);
};

} // namespace bravo
