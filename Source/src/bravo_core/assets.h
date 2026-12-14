#pragma once
#include "json.h"
#include "palette.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace bravo {

struct SpriteDef {
  int x = 0, y = 0, w = 0, h = 0;
};

struct SpriteSheet {
  int width = 0, height = 0;
  int transparentIndex = 0;
  std::vector<std::uint8_t> pixels; // palette indices, row-major width*height
  std::map<std::string, SpriteDef> sprites;
  std::uint8_t at(int x, int y) const {
    if (x < 0 || y < 0 || x >= width || y >= height) return static_cast<std::uint8_t>(transparentIndex);
    return pixels[static_cast<size_t>(y * width + x)];
  }
};

// Minimal paletted PNG reader (8-bit indexed color, non-interlaced) used for
// sprites.png. Uses miniz inflate via the platform layer? No: core must stay
// dependency-free, so decoding is done by the platform PNG loader and this
// header only validates sprites.json. See platform `png_loader`.
bool loadSpritesJson(const std::string& text, SpriteSheet& sheet, std::string& errorOut);

struct TileMap {
  std::string name;
  int tileSize = 8;
  int w = 0, h = 0;                       // in tiles
  std::vector<std::string> cells;         // sprite names, row-major ("" = empty)
};
bool loadMapJson(const std::string& text, TileMap& out, std::string& errorOut);

} // namespace bravo
