#include "random_gen.h"
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace bravo {

RandomGen::RandomGen(std::uint32_t s) { reseed(s); }

double RandomGen::next() {
  // xorshift32 (Marsaglia). Zero is a fixed point, so reseed() maps it to a
  // nonzero constant; 24 random bits give a double in [0, 1) exactly.
  std::uint32_t x = state_;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  state_ = x;
  return static_cast<double>(x >> 8) * (1.0 / 16777216.0);
}

bool RandomGen::seed(double s) {
  std::uint32_t v = 0;
  if (!std::isfinite(s)) {
    v = 0;
  } else {
    const double clamped = s < 0.0 ? 0.0 : (s > 4294967295.0 ? 4294967295.0 : s);
    v = static_cast<std::uint32_t>(clamped);
  }
  reseed(v);
  return true;
}

void RandomGen::reseed(std::uint32_t s) {
  seed_ = s;
  state_ = s ? s : 0x6D2B79F5u;
}

std::uint32_t seedFromEnvironment(std::uint32_t fallback) {
  const char* raw = std::getenv("BRAVO_SEED");
  if (!raw || !*raw) return fallback;
  // Accept only a plain unsigned decimal number; ignore junk so a typo in the
  // environment cannot silently change behaviour.
  std::uint64_t value = 0;
  for (const char* p = raw; *p; ++p) {
    if (!std::isdigit(static_cast<unsigned char>(*p))) return fallback;
    value = value * 10 + static_cast<unsigned>(*p - '0');
    if (value > 0xFFFFFFFFull) return fallback;
  }
  return static_cast<std::uint32_t>(value);
}

} // namespace bravo
