// .brv package validation tests (core-level: manifest/palette/path safety).
// ZIP-level test builds a real .brv with miniz in test_package_zip.cpp.
#include "package.h"
#include <cassert>
#include <iostream>

int main() {
  using namespace bravo;
  // path safety
  assert(isSafePackagePath("src/main.es"));
  assert(isSafePackagePath("manifest.json"));
  assert(!isSafePackagePath("../evil.es"));
  assert(!isSafePackagePath("src/../evil.es"));
  assert(!isSafePackagePath("/abs.es"));
  assert(!isSafePackagePath("C:/evil.es"));
  assert(!isSafePackagePath("src\\evil.es"));
  assert(!isSafePackagePath(""));

  const char* good = R"JSON({
    "format_version": 1, "api_version": 1,
    "id": "example.tiny-garden", "title": "Tiny Garden",
    "entry": "src/main.es",
    "screen": {"width": 160, "height": 120},
    "palette": "assets/palette.json"
  })JSON";
  GamePackage pkg; std::string err;
  assert(validateManifest(good, pkg, err));
  assert(pkg.id == "example.tiny-garden");
  assert(pkg.entryPath == "src/main.es");

  // wrong version rejected
  GamePackage p2;
  assert(!validateManifest(R"JSON({"format_version":2,"api_version":1,"id":"x","title":"t","entry":"src/main.es"})JSON", p2, err));
  // missing field rejected
  assert(!validateManifest(R"JSON({"format_version":1,"api_version":1,"id":"x","entry":"src/main.es"})JSON", p2, err));
  // unsafe entry rejected
  assert(!validateManifest(R"JSON({"format_version":1,"api_version":1,"id":"x","title":"t","entry":"../evil.es"})JSON", p2, err));

  // palette: 16 colors ok (legacy), 256 ok, too few / too many rejected
  Palette pal;
  assert(loadPaletteJson(R"JSON(["#171A21","#F1EBDD","#B7F34C","#FF5C8D","#000000","#111111","#222222","#333333","#444444","#555555","#666666","#777777","#888888","#999999","#AAAAAA","#BBBBBB"])JSON", pal, err));
  assert(pal[0].r == 0x17 && pal[2].g == 0xF3);
  // A short palette keeps the default ramp after its last entry.
  assert(pal[255].r == kTestPalette[255].r && pal[16].g == kTestPalette[16].g);
  assert(!loadPaletteJson(R"JSON(["#000000"])JSON", pal, err));
  // 256 entries fill the whole palette, and index 200 is readable.
  std::string many = "[";
  for (int i = 0; i < 256; ++i) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), i ? ",\"#%02X%02X%02X\"" : "\"#%02X%02X%02X\"", i & 0xFF, 0x80, 0x10);
    many += buf;
  }
  many += "]";
  assert(loadPaletteJson(many, pal, err));
  assert(pal[200].r == 200 && pal[200].g == 0x80 && pal[200].b == 0x10);
  std::string tooMany = "[";
  for (int i = 0; i < 257; ++i) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), i ? ",\"#%02X%02X%02X\"" : "\"#%02X%02X%02X\"", i & 0xFF, 0x11, 0x22);
    tooMany += buf;
  }
  tooMany += "]";
  assert(!loadPaletteJson(tooMany, pal, err));

  std::cout << "package_test: PASS\n";
  return 0;
}
