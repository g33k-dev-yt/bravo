#pragma once
#include "framebuffer.h"
#include "palette.h"
#include <string>

namespace bravo {

// Binary PPM (P6) writer shared by --shot and the F12 on-device screenshot
// (B4). Returns false if the file cannot be written.
bool writePpm(const std::string& path, const Framebuffer& fb, const Palette& pal);

// Returns the first free "shot_NNNN.ppm" path inside `dir` and creates the
// directory. Deterministic: starts at 0001 and never overwrites an existing
// screenshot.
std::string nextScreenshotPath(const std::string& dir = "bravo_data/screenshots");

} // namespace bravo
