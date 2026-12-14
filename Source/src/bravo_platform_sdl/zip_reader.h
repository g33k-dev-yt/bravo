#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace bravo {

// Thin wrapper over miniz ZIP reader. Reads entries into memory (never
// extracts to disk), validates entry names, and enforces size limits.
// Kept in the platform layer so bravo_core stays free of ZIP/SDL deps.
struct ZipLimits {
  size_t maxArchiveBytes = 64ull * 1024 * 1024;
  size_t maxTotalUncompressed = 128ull * 1024 * 1024;
  size_t maxSingleFile = 32ull * 1024 * 1024;
  size_t maxEntries = 4096;
};

// Returns files: normalized entry name -> contents. False + errorOut on failure.
bool readZipArchive(const std::string& path, std::map<std::string, std::vector<std::uint8_t>>& out,
                      const ZipLimits& limits, std::string& errorOut);

} // namespace bravo
