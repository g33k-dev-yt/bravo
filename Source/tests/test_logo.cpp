// RGBA PNG decoder test (branding logo): channels must survive unfiltering.
#include "png_loader.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main() {
  std::ifstream f(BRAVO_LOGO_PATH, std::ios::binary);
  if (!f) {
    std::cerr << "logo_test: FAIL cannot open " << BRAVO_LOGO_PATH << "\n";
    return 1;
  }
  std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),
                                  std::istreambuf_iterator<char>());
  int w = 0, h = 0;
  std::string err;
  std::vector<std::uint8_t> rgba;
  if (!bravo::decodeRgbaPng(bytes, w, h, rgba, err)) {
    std::cerr << "logo_test: FAIL decode: " << err << "\n";
    return 1;
  }
  if (w != 244 || h != 70 || rgba.size() != static_cast<size_t>(w) * h * 4) {
    std::cerr << "logo_test: FAIL bad size " << w << "x" << h << " bytes " << rgba.size() << "\n";
    return 1;
  }
  int lime = 0, pink = 0, clear = 0;
  for (size_t i = 0; i + 3 < rgba.size(); i += 4) {
    if (rgba[i] == 0xB7 && rgba[i + 1] == 0xF3 && rgba[i + 2] == 0x4C) ++lime;
    if (rgba[i] == 0xFF && rgba[i + 1] == 0x5C && rgba[i + 2] == 0x8D) ++pink;
    if (rgba[i + 3] == 0) ++clear;
  }
  assert(lime > 1000);   // the wordmark itself
  assert(pink > 100);    // baseline accent
  assert(clear > 1000);  // transparent background preserved
  // Exact pixel from the wordmark's top-left stroke (2,2).
  std::cout << "pixel(2,2)=" << static_cast<int>(rgba[1960]) << ","
            << static_cast<int>(rgba[1961]) << "," << static_cast<int>(rgba[1962]) << ","
            << static_cast<int>(rgba[1963]) << "\n";
  assert(rgba[1960] == 0xB7 && rgba[1961] == 0xF3 && rgba[1962] == 0x4C && rgba[1963] == 255);
  std::cout << "logo_test: PASS (lime=" << lime << " pink=" << pink
            << " clear=" << clear << ")\n";
  return 0;
}
