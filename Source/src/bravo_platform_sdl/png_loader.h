#pragma once
#include "assets.h"
#include <cstdint>
#include <string>
#include <vector>

namespace bravo {

// Decode a paletted (indexed-color) PNG into palette indices using miniz
// inflate. Supports 8-bit indexed, non-interlaced PNGs (Aseprite indexed export).
bool decodeIndexedPng(const std::vector<std::uint8_t>& bytes, SpriteSheet& out, std::string& errorOut);

// Decode a standard RGB/RGBA 8-bit non-interlaced PNG (branding logo, icons).
bool decodeRgbaPng(const std::vector<std::uint8_t>& bytes, int& width, int& height,
                   std::vector<std::uint8_t>& rgba, std::string& errorOut);

} // namespace bravo
