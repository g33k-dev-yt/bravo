#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace bravo {

struct Color {
  std::uint8_t r, g, b;
};

// Bravo is an indexed-color console: one byte per pixel, so the palette is the
// hardware limit of 256 entries. The R36S composites a 160x120 RGBA texture at
// 640x480 on the GPU, so 256 colors cost nothing extra; keeping the format at
// 8 bits per pixel is what makes Aseprite exports a straight copy.
inline constexpr int kPaletteSize = 256;
using Palette = std::array<Color, kPaletteSize>;

// Index 0 = dark background #171A21 (the brand background).
inline constexpr std::uint8_t kDefaultBg = 0;

namespace detail {
constexpr std::uint8_t clampByte(int v) {
  return static_cast<std::uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
}

// Integer HSV -> RGB. Fixed point keeps the whole default palette constexpr and
// away from floating point behaviour differences between compilers.
constexpr Color hsv(int h, int s, int v) {
  const int region = (h / 60) % 6;
  const int rem = (h % 60) * 255 / 60;
  const int p = v * (255 - s) / 255;
  const int q = v * (255 - (s * rem) / 255) / 255;
  const int t = v * (255 - (s * (255 - rem)) / 255) / 255;
  switch (region) {
    case 0: return {clampByte(v), clampByte(t), clampByte(p)};
    case 1: return {clampByte(q), clampByte(v), clampByte(p)};
    case 2: return {clampByte(p), clampByte(v), clampByte(t)};
    case 3: return {clampByte(p), clampByte(q), clampByte(v)};
    case 4: return {clampByte(t), clampByte(p), clampByte(v)};
    default: return {clampByte(v), clampByte(p), clampByte(q)};
  }
}

// 16 brand colors first (so every existing 16-color game keeps its look), then
// a 16 hue x 15 shade ramp that gives pixel artists usable ramps out of the box.
constexpr Palette makeDefaultPalette() {
  Palette p{};
  const Color base[16] = {
      {0x17, 0x1A, 0x21}, // 0  #171A21 dark bg
      {0xF1, 0xEB, 0xDD}, // 1  #F1EBDD cream white
      {0xB7, 0xF3, 0x4C}, // 2  #B7F34C lime
      {0xFF, 0x5C, 0x8D}, // 3  #FF5C8D pink
      {0x3B, 0x82, 0xF6}, // 4  blue
      {0xF5, 0x9E, 0x0B}, // 5  orange
      {0x22, 0xC5, 0x5E}, // 6  green
      {0xA8, 0x55, 0xF7}, // 7  purple
      {0xEF, 0x44, 0x44}, // 8  red
      {0x14, 0xB8, 0xA6}, // 9  teal
      {0xE8, 0xB4, 0x1C}, // 10 yellow
      {0xEC, 0x48, 0x99}, // 11 magenta
      {0x6B, 0x72, 0x80}, // 12 gray
      {0x0F, 0x17, 0x2A}, // 13 near-black blue
      {0xFF, 0xFF, 0xFF}, // 14 white
      {0x00, 0x00, 0x00}, // 15 black
  };
  for (int i = 0; i < 16; ++i) p[static_cast<size_t>(i)] = base[i];
  for (int i = 0; i < kPaletteSize - 16; ++i) {
    const int hue = (i / 15) * 24;         // 16 hue families, 15 shades each
    const int shade = i % 15;
    const int v = 36 + shade * 15;         // 36..246, dark to bright
    p[static_cast<size_t>(16 + i)] = hsv(hue % 360, 235, v);
  }
  return p;
}
} // namespace detail

// Default palette used when a package does not ship its own.
inline constexpr Palette kTestPalette = detail::makeDefaultPalette();

// Packs a color as SDL_PIXELFORMAT_RGBA8888 (0xRRGGBBAA, alpha in the low byte).
// Kept here so the exact layout is testable without SDL: getting this wrong
// swaps or corrupts channels on screen while headless captures still look fine.
inline constexpr std::uint32_t rgba8888(Color c, std::uint8_t a = 255) {
  return (static_cast<std::uint32_t>(c.r) << 24) |
         (static_cast<std::uint32_t>(c.g) << 16) |
         (static_cast<std::uint32_t>(c.b) << 8) |
         static_cast<std::uint32_t>(a);
}

} // namespace bravo
