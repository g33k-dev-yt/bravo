#pragma once
#include <cstdint>

namespace bravo {

// Shared deterministic RNG (E12). The headless ShotHost, the real AppHost and
// the VM tests all get the same sequence for the same seed; the real runtime
// seeds from BRAVO_SEED when set, otherwise from std::random_device.
// The generator is a plain xorshift32 so the sequence is identical on every
// compiler and C++ standard library (Windows x64, ARM64, desktop Linux/macOS).
class RandomGen {
public:
  static constexpr std::uint32_t kDefaultSeed = 77;
  explicit RandomGen(std::uint32_t s = kDefaultSeed);
  double next();               // uniform in [0, 1)
  bool seed(double s);         // random_seed() built-in
  void reseed(std::uint32_t s);
  std::uint32_t seedValue() const { return seed_; }

private:
  std::uint32_t state_ = kDefaultSeed;
  std::uint32_t seed_ = kDefaultSeed;
};

// Reads BRAVO_SEED ("0".."4294967295"); returns fallback when unset or invalid.
std::uint32_t seedFromEnvironment(std::uint32_t fallback);

} // namespace bravo
