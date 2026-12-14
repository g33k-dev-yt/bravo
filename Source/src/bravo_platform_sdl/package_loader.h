#pragma once
#include "package.h"
#include <string>

namespace bravo {

// Load + validate a .brv file (ZIP). On success fills GamePackage
// (entrySource, palette, extra text files). Never executes package binaries.
bool loadBrvPackage(const std::string& path, GamePackage& out, std::string& errorOut);

} // namespace bravo
