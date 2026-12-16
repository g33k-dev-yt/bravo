#include "cover_cache.h"
#include <limits>

namespace bravo {

void CoverCache::reset() {
  slots_.clear();
  lastUse_.clear();
  stats_ = Stats{};
  clock_ = 0;
}

void CoverCache::add(std::vector<std::uint8_t> png) {
  Slot s;
  s.hasPng = !png.empty();
  s.png = std::move(png);
  stats_.total += 1;
  if (s.hasPng) {
    stats_.withPng += 1;
    stats_.pngBytes += s.png.size();
  }
  slots_.emplace(stats_.total - 1, std::move(s));
}

void CoverCache::touch(int index) {
  lastUse_[index] = ++clock_;
}

void CoverCache::evict() {
  int decoded = 0;
  for (const auto& [i, s] : slots_) if (s.decoded && i >= 0) decoded += 1;
  while (decoded > capacity_) {
    int victim = -1;
    int oldest = std::numeric_limits<int>::max();
    for (const auto& [i, s] : slots_) {
      if (!s.decoded) continue;
      auto it = lastUse_.find(i);
      const int used = it == lastUse_.end() ? 0 : it->second;
      if (used < oldest) { oldest = used; victim = i; }
    }
    if (victim < 0) break;
    Slot& s = slots_[victim];
    stats_.decodedBytes -= s.sheet.pixels.size();
    s.decoded = false;
    s.sheet = SpriteSheet{};
    lastUse_.erase(victim);
    stats_.evictions += 1;
    decoded -= 1;
  }
  stats_.decodedCount = decoded;
}

const SpriteSheet& CoverCache::sheet(int index) {
  auto it = slots_.find(index);
  if (it == slots_.end()) return empty_;
  Slot& s = it->second;
  if (!s.decoded) {
    SpriteSheet out;
    bool ok = false;
    if (s.hasPng && decode_) {
      std::string err;
      stats_.decodeCalls += 1; // only real PNG decodes; fallbacks counted separately
      ok = decode_(s.png, out, err);
    }
    if (!ok) {
      out = fallback_ ? fallback_(index) : SpriteSheet{};
      stats_.fallbacks += 1;
    }
    s.sheet = std::move(out);
    s.decoded = true;
    stats_.decodedBytes += s.sheet.pixels.size();
    stats_.decodedCount += 1;
  }
  touch(index);
  evict();
  return s.sheet;
}

bool CoverCache::isDecoded(int index) const {
  auto it = slots_.find(index);
  return it != slots_.end() && it->second.decoded;
}

} // namespace bravo
