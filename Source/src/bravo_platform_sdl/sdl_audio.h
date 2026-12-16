#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace bravo {

// Minimal SDL_audio WAV player: named sounds loaded from .brv bytes,
// one-shot playback. No-ops gracefully if audio device is unavailable.
class SdlAudio {
public:
  ~SdlAudio();
  bool init(std::string& errorOut);
  void shutdown();
  // Register a WAV from memory (PCM16/8, mono/stereo). False if not WAV.
  bool addSound(const std::string& id, const std::vector<std::uint8_t>& wavBytes);
  bool play(const std::string& id);
  void stop();
  bool available() const { return ready_; }
  // Registered sound ids, sorted (used for "did you mean" hints in play()).
  std::vector<std::string> names() const;

private:
  struct Sound { std::vector<std::uint8_t> samples; int channels = 1; int rate = 44100; };
  std::map<std::string, Sound> sounds_;
  void* device_ = nullptr; // SDL_AudioDeviceID (boxed to keep header SDL-free)
  bool ready_ = false;
  std::vector<std::uint8_t> playing_; // current stream buffer
  size_t playPos_ = 0;
  static void audioCallback(void* userdata, std::uint8_t* stream, int len);
};

} // namespace bravo
