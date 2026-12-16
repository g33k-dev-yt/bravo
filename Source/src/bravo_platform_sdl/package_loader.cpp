#include "package_loader.h"
#include "path_utf8.h"
#include "zip_reader.h"
#include <algorithm>
#include <filesystem>
#include <utility>

namespace bravo {
namespace {
std::string asText(const std::vector<std::uint8_t>& v) {
  return std::string(reinterpret_cast<const char*>(v.data()), v.size());
}

std::string baseNameOf(const std::string& path) {
  const size_t slash = path.find_last_of("/\\");
  return slash == std::string::npos ? path : path.substr(slash + 1);
}

std::string kb(std::uintmax_t bytes) {
  return std::to_string((bytes + 512) / 1024) + " KB";
}

// B25: warn (never fail) when the archive or its unpacked content is larger
// than kPackageSizeWarnBytes, naming the members that take the most space.
void addSizeWarnings(const std::string& path,
                     const std::map<std::string, std::vector<std::uint8_t>>& files,
                     GamePackage& pkg) {
  std::uintmax_t total = 0;
  std::vector<std::pair<std::string, std::uintmax_t>> sizes;
  for (const auto& [name, bytes] : files) {
    total += bytes.size();
    sizes.emplace_back(name, static_cast<std::uintmax_t>(bytes.size()));
  }
  std::error_code ec;
  const auto archiveBytes = std::filesystem::file_size(pathFromUtf8(path), ec);
  const std::uintmax_t disk = ec ? 0 : static_cast<std::uintmax_t>(archiveBytes);
  if (disk <= kPackageSizeWarnBytes && total <= kPackageSizeWarnBytes) return;
  std::sort(sizes.begin(), sizes.end(), [](const auto& a, const auto& b) {
    if (a.second != b.second) return a.second > b.second;
    return a.first < b.first;
  });
  std::string msg = "paczka \"" + baseNameOf(path) + "\" ma " + kb(std::max(disk, total)) +
                    " (prog " + kb(kPackageSizeWarnBytes) + "); najwiecej zajmuja: ";
  for (size_t i = 0; i < sizes.size() && i < 3; ++i) {
    if (i) msg += ", ";
    msg += sizes[i].first + " (" + kb(sizes[i].second) + ")";
  }
  pkg.sizeWarnings.push_back(msg);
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
  addSizeWarnings(path, files, out);
  return true;
}

bool inspectBrvPackage(const std::string& path, GamePackage& out, std::string& errorOut) {
  out = GamePackage{};
  std::vector<std::uint8_t> manifest;
  if (!readZipMemberUtf8(path, "manifest.json", manifest, 256 * 1024, errorOut)) {
    if (errorOut.rfind("brak pliku", 0) == 0) errorOut = "pakiet: brak manifest.json";
    return false;
  }
  if (!validateManifest(asText(manifest), out, errorOut)) return false;

  JsonValue root;
  std::string jerr;
  if (parseJson(asText(manifest), root, jerr)) {
    if (auto* pal = root.get("palette")) {
      std::vector<std::uint8_t> palBytes;
      std::string perr;
      if (!readZipMemberUtf8(path, pal->str, palBytes, 512 * 1024, perr)) {
        errorOut = "pakiet: brak palety \"" + pal->str + "\"";
        return false;
      }
      if (!loadPaletteJson(asText(palBytes), out.palette, errorOut)) return false;
    }
  }
  std::vector<std::uint8_t> cover;
  std::string cerr;
  if (readZipMemberUtf8(path, "assets/cover.png", cover, 4 * 1024 * 1024, cerr)) {
    out.binaryFiles["assets/cover.png"] = cover;
    out.hasCover = true;
  }
  return true;
}

} // namespace bravo
