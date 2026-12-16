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
// The path is UTF-8; the file is opened through std::filesystem so Polish and
// other non-ASCII names work on Windows too (B37).
bool readZipArchive(const std::string& path, std::map<std::string, std::vector<std::uint8_t>>& out,
                      const ZipLimits& limits, std::string& errorOut);

// B18: reads one member without unpacking the rest of the archive. Used by the
// light library scan (manifest, optional palette and cover only). False when
// the archive is damaged, the member is missing or exceeds maxBytes.
bool readZipMemberUtf8(const std::string& path, const std::string& member,
                       std::vector<std::uint8_t>& out, size_t maxBytes, std::string& errorOut);

} // namespace bravo
