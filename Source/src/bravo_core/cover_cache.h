#pragma once
#include "assets.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace bravo {

// Lazy, bounded cover cache for the launcher (B11).
//
// The library scan keeps only the raw cover PNG bytes per game; a cover is
// decoded the first time it is actually drawn, and the least recently used
// decoded sheets are dropped when the cache is full. That keeps startup cheap
// (no PNG decoding for games that are not on screen) and memory bounded no
// matter how large the library is. stats() gives the numbers shown by
// BRAVO_MEMORY.
class CoverCache {
public:
  using DecodeFn = std::function<bool(const std::vector<std::uint8_t>&, SpriteSheet&, std::string&)>;
  using FallbackFn = std::function<SpriteSheet(int index)>;

  struct Stats {
    int total = 0;             // number of games
    int withPng = 0;           // games that carry assets/cover.png
    int decodedCount = 0;      // decoded sheets currently held
    int decodeCalls = 0;       // total decodes since reset (lazy-load proof)
    int fallbacks = 0;         // procedural fallback covers built
    int evictions = 0;         // sheets dropped by the LRU bound
    std::size_t pngBytes = 0;  // raw PNG bytes kept by the library
    std::size_t decodedBytes = 0; // pixels of decoded sheets currently held
  };

  explicit CoverCache(int capacity = 12) : capacity_(capacity < 1 ? 1 : capacity) {}

  void setCapacity(int capacity) { capacity_ = capacity < 1 ? 1 : capacity; evict(); }
  void setDecode(DecodeFn fn) { decode_ = std::move(fn); }
  void setFallback(FallbackFn fn) { fallback_ = std::move(fn); }

  // Drops every entry (new scan, rescan).
  void reset();
  // Adds one game's raw cover PNG (empty = no PNG -> fallback cover).
  void add(std::vector<std::uint8_t> png);

  // Sheet for `index`, decoded/built on first use. Never returns nullptr;
  // the reference stays valid until the next call with another index.
  const SpriteSheet& sheet(int index);
  // True when the sheet for `index` is decoded and currently held.
  bool isDecoded(int index) const;

  const Stats& stats() const { return stats_; }

private:
  struct Slot {
    std::vector<std::uint8_t> png;
    bool hasPng = false;
    bool decoded = false;
    SpriteSheet sheet;
  };
  void touch(int index);
  void evict();

  int capacity_;
  int clock_ = 0;
  DecodeFn decode_;
  FallbackFn fallback_;
  std::map<int, Slot> slots_;
  std::map<int, int> lastUse_;
  Stats stats_;
  SpriteSheet empty_;
};

} // namespace bravo
