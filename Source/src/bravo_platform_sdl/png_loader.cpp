#include "png_loader.h"
#include <cstdlib>
#include <cstring>
#include <miniz.h>

namespace bravo {
namespace {
std::uint32_t be32(const std::uint8_t* p) {
  return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
         (static_cast<std::uint32_t>(p[2]) << 8) | p[3];
}
std::uint16_t be16(const std::uint8_t* p) {
  return static_cast<std::uint16_t>((p[0] << 8) | p[1]);
}
} // namespace

bool decodeRgbaPng(const std::vector<std::uint8_t>& b, int& width, int& height,
                   std::vector<std::uint8_t>& rgba, std::string& errorOut) {
  static const std::uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  if (b.size() < 8 || std::memcmp(b.data(), sig, 8) != 0) {
    errorOut = "PNG: zla sygnatura";
    return false;
  }
  int bitDepth = 0, colorType = -1, interlace = 0;
  std::vector<std::uint8_t> idat;
  size_t o = 8;
  bool haveIHDR = false;
  while (o + 8 <= b.size()) {
    std::uint32_t len = be32(b.data() + o);
    const char* type = reinterpret_cast<const char*>(b.data() + o + 4);
    if (o + 8 + len + 4 > b.size()) { errorOut = "PNG: obciety chunk"; return false; }
    const std::uint8_t* data = b.data() + o + 8;
    if (std::memcmp(type, "IHDR", 4) == 0) {
      width = static_cast<int>(be32(data));
      height = static_cast<int>(be32(data + 4));
      bitDepth = data[8]; colorType = data[9]; interlace = data[12];
      haveIHDR = true;
    } else if (std::memcmp(type, "IDAT", 4) == 0) {
      idat.insert(idat.end(), data, data + len);
    } else if (std::memcmp(type, "IEND", 4) == 0) {
      break;
    }
    o += 8 + len + 4;
  }
  if (!haveIHDR || width <= 0 || height <= 0) { errorOut = "PNG: brak IHDR"; return false; }
  if (bitDepth != 8 || (colorType != 2 && colorType != 6)) {
    errorOut = "PNG: logo musi byc 8-bit RGB/RGBA (bez palety)";
    return false;
  }
  if (interlace != 0) { errorOut = "PNG: interlacing nieobslugiwany"; return false; }
  const int bpp = colorType == 6 ? 4 : 3;
  const size_t stride = static_cast<size_t>(width) * bpp + 1;
  std::vector<std::uint8_t> raw(stride * static_cast<size_t>(height));
  mz_ulong rawLen = static_cast<mz_ulong>(raw.size());
  if (mz_uncompress(raw.data(), &rawLen, idat.data(), static_cast<mz_ulong>(idat.size())) != MZ_OK) {
    errorOut = "PNG: blad dekompresji IDAT";
    return false;
  }
  rgba.assign(static_cast<size_t>(width) * height * 4, 255);
  std::vector<std::uint8_t> prev(static_cast<size_t>(width) * bpp, 0);
  for (int y = 0; y < height; ++y) {
    const std::uint8_t* row = raw.data() + static_cast<size_t>(y) * stride;
    const int filter = row[0];
    const std::uint8_t* p = row + 1;
    std::vector<std::uint8_t> cur(static_cast<size_t>(width) * bpp);
    for (int i = 0; i < width * bpp; ++i) {
      // PNG filters work on bytes: "left" is bpp bytes left, not the previous
      // byte (that is only the same thing for 1-byte-per-pixel images).
      const int a = i >= bpp ? cur[static_cast<size_t>(i - bpp)] : 0;
      const int bb = prev[static_cast<size_t>(i)];
      const int c = i >= bpp ? prev[static_cast<size_t>(i - bpp)] : 0;
      int r = p[i];
      switch (filter) {
        case 0: break;
        case 1: r += a; break;
        case 2: r += bb; break;
        case 3: r += (a + bb) / 2; break;
        case 4: {
          const int pp = a + bb - c;
          const int pa = std::abs(pp - a), pb = std::abs(pp - bb), pc = std::abs(pp - c);
          r += (pa <= pb && pa <= pc) ? a : (pb <= pc ? bb : c);
          break;
        }
        default: errorOut = "PNG: nieznany filtr"; return false;
      }
      cur[static_cast<size_t>(i)] = static_cast<std::uint8_t>(r & 0xFF);
    }
    for (int x = 0; x < width; ++x) {
      const size_t dst = (static_cast<size_t>(y) * width + x) * 4;
      const size_t src = static_cast<size_t>(x) * bpp;
      rgba[dst + 0] = cur[src + 0];
      rgba[dst + 1] = cur[src + 1];
      rgba[dst + 2] = cur[src + 2];
      rgba[dst + 3] = bpp == 4 ? cur[src + 3] : 255;
    }
    prev = cur;
  }
  return true;
}

bool decodeIndexedPng(const std::vector<std::uint8_t>& b, SpriteSheet& out, std::string& errorOut) {
  static const std::uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  if (b.size() < 8 || std::memcmp(b.data(), sig, 8) != 0) { errorOut = "PNG: zla sygnatura"; return false; }
  int width = 0, height = 0, bitDepth = 0, colorType = -1, interlace = 0;
  std::vector<std::uint8_t> idat;
  size_t o = 8;
  bool haveIHDR = false;
  while (o + 8 <= b.size()) {
    std::uint32_t len = be32(b.data() + o);
    const char* type = reinterpret_cast<const char*>(b.data() + o + 4);
    if (o + 8 + len + 4 > b.size()) { errorOut = "PNG: obciety chunk"; return false; }
    const std::uint8_t* data = b.data() + o + 8;
    if (std::memcmp(type, "IHDR", 4) == 0) {
      width = static_cast<int>(be32(data));
      height = static_cast<int>(be32(data + 4));
      bitDepth = data[8]; colorType = data[9]; interlace = data[12];
      haveIHDR = true;
    } else if (std::memcmp(type, "IDAT", 4) == 0) {
      idat.insert(idat.end(), data, data + len);
    } else if (std::memcmp(type, "IEND", 4) == 0) {
      break;
    }
    o += 8 + len + 4;
  }
  if (!haveIHDR || width <= 0 || height <= 0) { errorOut = "PNG: brak IHDR"; return false; }
  if (colorType != 3 || bitDepth != 8) { errorOut = "PNG: obslugiwany jest tylko 8-bit indexed (eksport z Aseprite: Indexed)"; return false; }
  if (interlace != 0) { errorOut = "PNG: interlacing nieobslugiwany"; return false; }

  size_t stride = static_cast<size_t>(width) + 1;
  std::vector<std::uint8_t> raw;
  raw.resize(stride * static_cast<size_t>(height));
  mz_ulong rawLen = static_cast<mz_ulong>(raw.size());
  if (mz_uncompress(raw.data(), &rawLen, idat.data(), static_cast<mz_ulong>(idat.size())) != MZ_OK) {
    errorOut = "PNG: blad dekompresji IDAT"; return false;
  }
  out.width = width; out.height = height;
  out.pixels.assign(static_cast<size_t>(width * height), 0);
  std::vector<std::uint8_t> prev(static_cast<size_t>(width), 0);
  for (int y = 0; y < height; ++y) {
    const std::uint8_t* row = raw.data() + static_cast<size_t>(y) * stride;
    int filter = row[0];
    const std::uint8_t* p = row + 1;
    std::vector<std::uint8_t> cur(static_cast<size_t>(width));
    for (int x = 0; x < width; ++x) {
      int a = x > 0 ? cur[x - 1] : 0;
      int bb = prev[static_cast<size_t>(x)];
      int c = x > 0 ? prev[x - 1] : 0;
      int v = p[x];
      int r = v;
      switch (filter) {
        case 0: r = v; break;
        case 1: r = v + a; break;
        case 2: r = v + bb; break;
        case 3: r = v + (a + bb) / 2; break;
        case 4: {
          int pp = a + bb - c;
          int pa = std::abs(pp - a), pb = std::abs(pp - bb), pc = std::abs(pp - c);
          int pr = (pa <= pb && pa <= pc) ? a : (pb <= pc ? bb : c);
          r = v + pr; break;
        }
        default: errorOut = "PNG: nieznany filtr"; return false;
      }
      cur[static_cast<size_t>(x)] = static_cast<std::uint8_t>(r & 0xFF);
    }
    std::memcpy(out.pixels.data() + static_cast<size_t>(y * width), cur.data(), static_cast<size_t>(width));
    prev = cur;
    (void)be16;
  }
  return true;
}

} // namespace bravo
