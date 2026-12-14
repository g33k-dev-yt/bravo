#include "package_loader.h"
#include "zip_reader.h"
#include <algorithm>

namespace bravo {
namespace {
std::string asText(const std::vector<std::uint8_t>& v) {
  return std::string(reinterpret_cast<const char*>(v.data()), v.size());
}
} // namespace

bool loadBrvPackage(const std::string& path, GamePackage& out, std::string& errorOut) {
  std::map<std::string, std::vector<std::uint8_t>> files;
  ZipLimits lim;
  if (!readZipArchive(path, files, lim, errorOut)) return false;

  auto mit = files.find("manifest.json");
  if (mit == files.end()) { errorOut = "pakiet: brak manifest.json"; return false; }
  if (!validateManifest(asText(mit->second), out, errorOut)) return false;

  auto eit = files.find(out.entryPath);
  if (eit == files.end()) { errorOut = "pakiet: brak pliku entry \"" + out.entryPath + "\""; return false; }
  out.entrySource = asText(eit->second);

  // Optional palette: if the manifest names one, it must exist and be valid.
  // (We re-read the manifest to find the path; safe because validateManifest checked it.)
  JsonValue root;
  if (parseJson(asText(mit->second), root, errorOut)) {
    if (auto* pal = root.get("palette")) {
      auto pit = files.find(pal->str);
      if (pit == files.end()) { errorOut = "pakiet: brak palety \"" + pal->str + "\""; return false; }
      if (!loadPaletteJson(asText(pit->second), out.palette, errorOut)) return false;
    }
  }
  for (auto& [name, bytes] : files) {
    if (name == "manifest.json" || name == out.entryPath) continue;
    out.extraFiles[name] = asText(bytes);
    out.binaryFiles[name] = bytes;
  }
  out.hasCover = files.count("assets/cover.png") != 0;
  return true;
}

} // namespace bravo
