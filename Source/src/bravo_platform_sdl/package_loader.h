#pragma once
#include "package.h"
#include <string>

namespace bravo {

// Full load: manifest, entry script, palette, cover and every resource of the
// .brv package (path is UTF-8). Used when a game is launched or checked.
bool loadBrvPackage(const std::string& path, GamePackage& out, std::string& errorOut);

// B18: light inspection for the library scan. Reads only manifest.json, the
// palette named in it (if any) and assets/cover.png - never the entry script
// or the rest of the resources. A damaged archive or manifest fails here
// without stopping the scan.
bool inspectBrvPackage(const std::string& path, GamePackage& out, std::string& errorOut);

} // namespace bravo
