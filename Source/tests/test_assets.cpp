// Stage 5b tests: indexed PNG decode + sprites.json + map JSON + sprite()/map_draw() rendering.
#include "assets.h"
#include "framebuffer.h"
#include "input.h"
#include "png_loader.h"
#include "vm.h"
#include <cassert>
#include <iostream>
#include <miniz.h>
#include <random>
#include <string>
#include <vector>

namespace {
struct Host : bravo::GameHost {
  std::mt19937 rng{3};
  std::uniform_real_distribution<double> d{0.0, 1.0};
  double random01() override { return d(rng); }
};
// Build a tiny 8x8 indexed PNG in memory (one sprite at 0,0) using miniz compress.
std::vector<std::uint8_t> makePng() {
  // raw scanlines: filter 0 + 8 indexed pixels per row
  std::vector<std::uint8_t> raw;
  for (int y = 0; y < 8; ++y) {
    raw.push_back(0);
    for (int x = 0; x < 8; ++x) raw.push_back(static_cast<std::uint8_t>((x + y) % 4));
  }
  mz_ulong bound = mz_compressBound(static_cast<mz_ulong>(raw.size()));
  std::vector<std::uint8_t> comp(bound);
  if (mz_compress2(comp.data(), &bound, raw.data(), static_cast<mz_ulong>(raw.size()), MZ_DEFAULT_COMPRESSION) != MZ_OK)
    return {};
  comp.resize(static_cast<size_t>(bound));
  std::vector<std::uint8_t> png = {137, 80, 78, 71, 13, 10, 26, 10};
  auto chunk = [&](const char* tag, const std::vector<std::uint8_t>& data) {
    std::uint32_t len = static_cast<std::uint32_t>(data.size());
    png.push_back(static_cast<std::uint8_t>((len >> 24) & 0xFF));
    png.push_back(static_cast<std::uint8_t>((len >> 16) & 0xFF));
    png.push_back(static_cast<std::uint8_t>((len >> 8) & 0xFF));
    png.push_back(static_cast<std::uint8_t>(len & 0xFF));
    std::vector<std::uint8_t> crcData(tag, tag + 4);
    crcData.insert(crcData.end(), data.begin(), data.end());
    png.insert(png.end(), tag, tag + 4);
    png.insert(png.end(), data.begin(), data.end());
    mz_ulong crc = mz_crc32(0, crcData.data(), static_cast<mz_ulong>(crcData.size()));
    png.push_back(static_cast<std::uint8_t>((crc >> 24) & 0xFF));
    png.push_back(static_cast<std::uint8_t>((crc >> 16) & 0xFF));
    png.push_back(static_cast<std::uint8_t>((crc >> 8) & 0xFF));
    png.push_back(static_cast<std::uint8_t>(crc & 0xFF));
  };
  std::vector<std::uint8_t> ihdr = {0, 0, 0, 8, 0, 0, 0, 8, 8, 3, 0, 0, 0};
  chunk("IHDR", ihdr);
  chunk("IDAT", comp);
  chunk("IEND", {});
  return png;
}
} // namespace

int main() {
  using namespace bravo;
  // 1) PNG decode
  SpriteSheet sheet;
  std::string err;
  assert(decodeIndexedPng(makePng(), sheet, err));
  assert(sheet.width == 8 && sheet.height == 8);
  assert(sheet.at(0, 0) == 0 && sheet.at(1, 0) == 1 && sheet.at(3, 1) == 0);

  // 2) sprites.json
  assert(loadSpritesJson(R"JSON({"transparent_index":0,"sprites":{"hero":{"x":0,"y":0,"w":8,"h":8}}})JSON", sheet, err));
  assert(sheet.sprites.count("hero"));

  // 3) map json: 2x1 grass tiles
  TileMap map;
  assert(loadMapJson(R"JSON({"name":"g","tile_size":8,"width":2,"height":1,"cells":["grass","grass"]})JSON", map, err));

  // 4) sprite() + map_draw() through the VM
  std::map<std::string, TileMap> maps{{"g", map}};
  SpriteDef def; def.x = 0; def.y = 0; def.w = 8; def.h = 8;
  sheet.sprites["grass"] = def;
  Framebuffer fb; InputState in; Host host;
  host.fb = &fb; host.input = &in;
  host.sprites = &sheet;
  host.maps = &maps;
  auto ls = loadScript(R"ES(
function draw() {
    clear(0)
    sprite("grass", 16, 8)
    map_draw("g", 0, 32)
}
)ES", "test.es", host);
  assert(ls.ok);
  Value out;
  assert(ls.vm->callFunction("draw", {}, out, err));
  // sprite pixel (1,0)=1 at (17,8); transparent 0s skipped
  assert(fb.getPixel(17, 8) == 1);
  // map tile at (0,32): pixel (2,0)=2 ; second tile at x=8: (9,32)=1
  assert(fb.getPixel(2, 32) == 2);
  assert(fb.getPixel(9, 32) == 1);
  // unknown sprite -> error with name
  auto ls2 = loadScript("function draw() { sprite(\"nope\", 0, 0) }\n", "test.es", host);
  assert(ls2.ok);
  assert(!ls2.vm->callFunction("draw", {}, out, err));
  assert(err.find("nope") != std::string::npos);
  delete ls.vm; delete ls2.vm;

  std::cout << "assets_test: PASS\n";
  return 0;
}
