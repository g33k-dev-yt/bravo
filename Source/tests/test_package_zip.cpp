// End-to-end .brv test: writes a real ZIP package with miniz, loads it back
// with the runtime loader, runs its EasyScript, checks the framebuffer.
#include "framebuffer.h"
#include "input.h"
#include "package_loader.h"
#include "vm.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <miniz.h>
#include <random>

namespace {
struct Host : bravo::GameHost {
  std::mt19937 rng{7};
  std::uniform_real_distribution<double> d{0.0, 1.0};
  double random01() override { return d(rng); }
};
bool writeBrv(const char* path) {
  mz_zip_archive zip;
  std::memset(&zip, 0, sizeof(zip));
  if (!mz_zip_writer_init_file(&zip, path, 0)) return false;
  auto add = [&](const char* name, const char* text) {
    return mz_zip_writer_add_mem(&zip, name, text, std::strlen(text), MZ_DEFAULT_COMPRESSION) != MZ_FALSE;
  };
  bool ok = true;
  ok &= add("manifest.json",
            "{\"format_version\":1,\"api_version\":1,\"id\":\"test.game\",\"title\":\"Test Game\","
            "\"entry\":\"src/main.es\",\"screen\":{\"width\":160,\"height\":120},"
            "\"palette\":\"assets/palette.json\"}");
  ok &= add("assets/palette.json",
            "[\"#171A21\",\"#F1EBDD\",\"#B7F34C\",\"#FF5C8D\",\"#000000\",\"#111111\",\"#222222\",\"#333333\","
            "\"#444444\",\"#555555\",\"#666666\",\"#777777\",\"#888888\",\"#999999\",\"#AAAAAA\",\"#BBBBBB\"]");
  ok &= add("src/main.es",
            "let x = 10\n"
            "function update(dt) { x += 10 * dt }\n"
            "function draw() { clear(0)\n rect(x, 20, 4, 4, 2) }\n");
  ok &= mz_zip_writer_finalize_archive(&zip) != MZ_FALSE;
  mz_zip_writer_end(&zip);
  return ok;
}
} // namespace

int main() {
  using namespace bravo;
  const char* path = "test_game.brv";
  assert(writeBrv(path));

  GamePackage pkg; std::string err;
  assert(loadBrvPackage(path, pkg, err));
  assert(pkg.id == "test.game");
  assert(pkg.palette[2].r == 0xB7 && pkg.palette[2].g == 0xF3 && pkg.palette[2].b == 0x4C);

  Framebuffer fb; InputState in; Host host;
  host.fb = &fb; host.input = &in;
  auto ls = loadScript(pkg.entrySource, pkg.entryPath, host);
  assert(ls.ok);
  Value out;
  assert(ls.vm->callFunction("update", {Value::number(1.0)}, out, err));
  assert(ls.vm->callFunction("draw", {}, out, err));
  // x = 10 + 10*1.0 = 20, rect at (20,20) color 2
  assert(fb.getPixel(20, 20) == 2);
  assert(fb.getPixel(23, 23) == 2);
  delete ls.vm;

  std::remove(path);
  std::cout << "package_zip_test: PASS\n";
  return 0;
}
