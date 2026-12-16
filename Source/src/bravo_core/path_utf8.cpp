#include "path_utf8.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>

namespace bravo {
namespace fs = std::filesystem;

std::filesystem::path pathFromUtf8(const std::string& utf8) {
#if defined(_WIN32)
  return fs::u8path(utf8);
#else
  return fs::path(utf8);
#endif
}

std::string pathToUtf8(const std::filesystem::path& p) {
#if defined(_WIN32)
  return p.u8string(); // C++17: std::filesystem::u8path/u8string use UTF-8 (char)
#else
  return p.string();
#endif
}

namespace {
// Decodes the next UTF-8 code point. Invalid bytes advance by one and yield
// U+FFFD so the loop always terminates.
std::uint32_t nextCodePoint(const std::string& s, size_t& i) {
  const unsigned char c = static_cast<unsigned char>(s[i]);
  if (c < 0x80) { ++i; return c; }
  int extra = 0;
  std::uint32_t cp = 0xFFFD;
  if ((c & 0xE0) == 0xC0) { extra = 1; cp = c & 0x1F; }
  else if ((c & 0xF0) == 0xE0) { extra = 2; cp = c & 0x0F; }
  else if ((c & 0xF8) == 0xF0) { extra = 3; cp = c & 0x07; }
  else { ++i; return 0xFFFD; }
  if (i + static_cast<size_t>(extra) >= s.size()) { ++i; return 0xFFFD; }
  for (int k = 1; k <= extra; ++k) {
    const unsigned char cc = static_cast<unsigned char>(s[i + static_cast<size_t>(k)]);
    if ((cc & 0xC0) != 0x80) { ++i; return 0xFFFD; }
    cp = (cp << 6) | (cc & 0x3F);
  }
  i += static_cast<size_t>(extra) + 1;
  return cp;
}
} // namespace

std::string asciiFold(const std::string& utf8) {
  std::string out;
  out.reserve(utf8.size());
  size_t i = 0;
  while (i < utf8.size()) {
    const std::uint32_t cp = nextCodePoint(utf8, i);
    if (cp == '\n') { out += '\n'; continue; }
    if (cp < 0x20 || cp == 0x7F) { out += ' '; continue; }
    if (cp < 0x80) { out += static_cast<char>(cp); continue; }
    char m = '?';
    switch (cp) {
      // Polish diacritics (upper and lower case).
      case 0x0104: case 0x0105: m = 'A'; break; // A/a ogonek
      case 0x0106: case 0x0107: m = 'C'; break; // C/c acute
      case 0x0118: case 0x0119: m = 'E'; break; // E/e ogonek
      case 0x0141: case 0x0142: m = 'L'; break; // L/l stroke
      case 0x0143: case 0x0144: m = 'N'; break; // N/n acute
      case 0x00D3: case 0x00F3: m = 'O'; break; // O/o acute
      case 0x015A: case 0x015B: m = 'S'; break; // S/s acute
      case 0x0179: case 0x017A: m = 'Z'; break; // Z/z acute
      case 0x017B: case 0x017C: m = 'Z'; break; // Z/z dot
      // A few common Latin friends so western titles stay readable too.
      case 0x00C0: case 0x00C1: case 0x00C2: case 0x00C3: case 0x00C4: case 0x00C5:
      case 0x00E0: case 0x00E1: case 0x00E2: case 0x00E3: case 0x00E4: case 0x00E5:
        m = 'A'; break;
      case 0x00C7: case 0x00E7: m = 'C'; break;
      case 0x00C8: case 0x00C9: case 0x00CA: case 0x00CB:
      case 0x00E8: case 0x00E9: case 0x00EA: case 0x00EB: m = 'E'; break;
      case 0x00CC: case 0x00CD: case 0x00CE: case 0x00CF:
      case 0x00EC: case 0x00ED: case 0x00EE: case 0x00EF: m = 'I'; break;
      case 0x00D1: case 0x00F1: m = 'N'; break;
      case 0x00D2: case 0x00D4: case 0x00D5: case 0x00D6: case 0x00D8:
      case 0x00F2: case 0x00F4: case 0x00F5: case 0x00F6: case 0x00F8: m = 'O'; break;
      case 0x00D9: case 0x00DA: case 0x00DB: case 0x00DC:
      case 0x00F9: case 0x00FA: case 0x00FB: case 0x00FC: m = 'U'; break;
      case 0x00DD: case 0x00FD: case 0x00FF: m = 'Y'; break;
      case 0x2013: case 0x2014: m = '-'; break; // en/em dash
      case 0x2018: case 0x2019: m = '\''; break;
      case 0x201C: case 0x201D: m = '"'; break;
      case 0x2026: m = '.'; break;
      default: m = '?'; break;
    }
    out += m;
  }
  return out;
}

std::string truncateForDisplay(const std::string& s, size_t maxChars) {
  if (maxChars == 0) return {};
  // Count UTF-8 code points, not bytes, so a shorter limit never cuts a
  // multi-byte letter in half.
  size_t i = 0, chars = 0;
  while (i < s.size()) {
    nextCodePoint(s, i);
    ++chars;
  }
  if (chars <= maxChars) return s;
  if (maxChars == 1) return "~";
  i = 0;
  for (size_t k = 0; k + 1 < maxChars && i < s.size(); ++k) nextCodePoint(s, i);
  return s.substr(0, i) + "~";
}

std::vector<std::string> findCaseCollisions(const std::vector<std::string>& names) {
  std::map<std::string, std::vector<std::string>> byLower;
  for (const auto& n : names) {
    std::string key = n;
    for (char& c : key)
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    byLower[key].push_back(n);
  }
  std::vector<std::string> out;
  for (auto& [key, group] : byLower) {
    if (group.size() < 2) continue;
    std::sort(group.begin(), group.end());
    std::string line = "pliki rozniace sie tylko wielkoscia liter (FAT32 ich nie rozroznii): ";
    for (size_t i = 0; i < group.size(); ++i) {
      if (i) line += " / ";
      line += group[i];
    }
    out.push_back(line);
  }
  return out;
}

} // namespace bravo
