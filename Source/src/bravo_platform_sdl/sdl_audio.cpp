#include "sdl_audio.h"
#include <SDL.h>
#include <cstring>

namespace bravo {
namespace {
struct SoundInfo { int channels = 0; int rate = 0; int bits = 0; };
bool parseWav2(const std::vector<std::uint8_t>& b, SoundInfo& info, size_t& dataOff, size_t& dataLen) {
  auto u16 = [&](size_t o) { return static_cast<int>(b[o] | (b[o + 1] << 8)); };
  auto u32 = [&](size_t o) { return static_cast<int>(b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24)); };
  if (b.size() < 44) return false;
  if (std::memcmp(b.data(), "RIFF", 4) != 0 || std::memcmp(b.data() + 8, "WAVE", 4) != 0) return false;
  size_t o = 12;
  bool haveFmt = false, haveData = false;
  while (o + 8 <= b.size()) {
    char id[5] = {0};
    std::memcpy(id, b.data() + o, 4);
    int chunk = u32(o + 4);
    if (std::memcmp(id, "fmt ", 4) == 0 && o + 24 <= b.size()) {
      info.channels = u16(o + 10);
      info.rate = u32(o + 12);
      info.bits = u16(o + 22);
      haveFmt = true;
    } else if (std::memcmp(id, "data", 4) == 0) {
      dataOff = o + 8;
      dataLen = static_cast<size_t>(chunk);
      haveData = true;
      break;
    }
    o += 8 + static_cast<size_t>(chunk) + (chunk & 1 ? 1 : 0);
  }
  return haveFmt && haveData && info.channels > 0 && info.rate > 0 && dataOff + dataLen <= b.size();
}
} // namespace

SdlAudio::~SdlAudio() { shutdown(); }

void SdlAudio::audioCallback(void* userdata, std::uint8_t* stream, int len) {
  auto* self = static_cast<SdlAudio*>(userdata);
  std::memset(stream, 0, static_cast<size_t>(len));
  if (self->playPos_ >= self->playing_.size()) return;
  size_t avail = self->playing_.size() - self->playPos_;
  size_t n = std::min(avail, static_cast<size_t>(len));
  std::memcpy(stream, self->playing_.data() + self->playPos_, n);
  self->playPos_ += n;
}

bool SdlAudio::init(std::string& errorOut) {
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { errorOut = SDL_GetError(); return false; }
  SDL_AudioSpec want;
  std::memset(&want, 0, sizeof(want));
  want.freq = 44100;
  want.format = AUDIO_S16LSB;
  want.channels = 2;
  want.samples = 1024;
  want.callback = &SdlAudio::audioCallback;
  want.userdata = this;
  SDL_AudioSpec have;
  SDL_AudioDeviceID dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
  if (!dev) { errorOut = SDL_GetError(); return false; }
  device_ = reinterpret_cast<void*>(static_cast<intptr_t>(dev));
  ready_ = true;
  SDL_PauseAudioDevice(dev, 0);
  return true;
}

bool SdlAudio::addSound(const std::string& id, const std::vector<std::uint8_t>& wav) {
  SoundInfo info; size_t off = 0, len = 0;
  if (!parseWav2(wav, info, off, len)) return false;
  Sound s;
  s.channels = info.channels;
  s.rate = info.rate;
  // Convert to S16 stereo 44100 by nearest resample (good enough for bleeps).
  int bps = info.bits / 8;
  if (bps <= 0) return false;
  size_t frames = len / (static_cast<size_t>(bps) * static_cast<size_t>(info.channels));
  s.samples.reserve(frames * 2 * 2);
  auto sampleAt = [&](size_t frame, int ch) -> int {
    size_t base = off + (frame * static_cast<size_t>(info.channels) + static_cast<size_t>(ch)) * static_cast<size_t>(bps);
    if (info.bits == 16) {
      int v = wav[base] | (wav[base + 1] << 8);
      if (v >= 32768) v -= 65536;
      return v;
    }
    if (info.bits == 8) return (static_cast<int>(wav[base]) - 128) * 256;
    return 0;
  };
  for (size_t f = 0; f < frames; ++f) {
    size_t srcF = (f * static_cast<size_t>(info.rate)) / 44100;
    if (srcF >= frames) srcF = frames - 1;
    for (int ch = 0; ch < 2; ++ch) {
      int v = sampleAt(srcF, std::min(ch, info.channels - 1));
      s.samples.push_back(static_cast<std::uint8_t>(v & 0xFF));
      s.samples.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    }
  }
  sounds_[id] = std::move(s);
  return true;
}

bool SdlAudio::play(const std::string& id) {
  auto it = sounds_.find(id);
  if (it == sounds_.end()) return false;
  if (!ready_) return true; // registered but no device: treat as ok (silent)
  SDL_LockAudioDevice(static_cast<SDL_AudioDeviceID>(reinterpret_cast<intptr_t>(device_)));
  playing_ = it->second.samples;
  playPos_ = 0;
  SDL_UnlockAudioDevice(static_cast<SDL_AudioDeviceID>(reinterpret_cast<intptr_t>(device_)));
  return true;
}

std::vector<std::string> SdlAudio::names() const {
  std::vector<std::string> out;
  out.reserve(sounds_.size());
  for (const auto& entry : sounds_) out.push_back(entry.first);
  return out;
}

void SdlAudio::stop() {
  if (!ready_) return;
  SDL_LockAudioDevice(static_cast<SDL_AudioDeviceID>(reinterpret_cast<intptr_t>(device_)));
  playPos_ = playing_.size();
  SDL_UnlockAudioDevice(static_cast<SDL_AudioDeviceID>(reinterpret_cast<intptr_t>(device_)));
}

void SdlAudio::shutdown() {
  if (device_) {
    SDL_CloseAudioDevice(static_cast<SDL_AudioDeviceID>(reinterpret_cast<intptr_t>(device_)));
    device_ = nullptr;
  }
  if (ready_) { SDL_QuitSubSystem(SDL_INIT_AUDIO); ready_ = false; }
}

} // namespace bravo
