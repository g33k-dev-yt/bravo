#include "screenshot.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace bravo {

bool writePpm(const std::string& path, const Framebuffer& fb, const Palette& pal) {
  std::ofstream f(path, std::ios::binary | std::ios::trunc);
  if (!f) return false;
  f << "P6\n" << Framebuffer::kWidth << " " << Framebuffer::kHeight << "\n255\n";
  for (auto idx : fb.pixels) {
    const Color c = pal[idx];
    const char rgb[3] = {static_cast<char>(c.r), static_cast<char>(c.g), static_cast<char>(c.b)};
    f.write(rgb, 3);
  }
  f.flush();
  return static_cast<bool>(f);
}

std::string nextScreenshotPath(const std::string& dir) {
  namespace fs = std::filesystem;
  std::error_code ec;
  fs::create_directories(dir, ec);
  for (int n = 1; n < 100000; ++n) {
    char name[40];
    std::snprintf(name, sizeof(name), "/shot_%04d.ppm", n);
    std::string path = dir + name;
    if (!fs::exists(path, ec)) return path;
  }
  return dir + "/shot_99999.ppm";
}

} // namespace bravo
