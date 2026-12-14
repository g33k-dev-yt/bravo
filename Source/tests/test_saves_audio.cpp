// Stage 5a tests: SaveStore round-trip + EasyScript save_get/save_set,
// random_seed determinism, and WAV parsing through SdlAudio.
#include "framebuffer.h"
#include "input.h"
#include "save_store.h"
#include "sdl_audio.h"
#include "vm.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <random>

namespace {
struct Host : bravo::GameHost {
  std::mt19937 rng{1};
  std::uniform_real_distribution<double> d{0.0, 1.0};
  bravo::SaveStore* saves = nullptr;
  bravo::SdlAudio* audio = nullptr;
  double random01() override { return d(rng); }
  bool randomSeed(double s) override { rng.seed(static_cast<unsigned>(s)); return true; }
  bool playSound(const std::string& id) override { return audio && audio->play(id); }
  void stopAudio() override {}
  bravo::Value saveGet(const std::string& k, const bravo::Value& fb) override {
    return saves ? saves->get(k, fb) : fb;
  }
  bool saveSet(const std::string& k, const bravo::Value& v) override {
    if (!saves) return false;
    saves->set(k, v);
    return saves->save();
  }
};
std::vector<std::uint8_t> makeWav(int secsFreq = 440, int rate = 22050, int secs = 1) {
  // minimal 16-bit mono WAV with a sine beep
  std::vector<std::uint8_t> b;
  auto put = [&](const char* s) { b.insert(b.end(), s, s + 4); };
  auto u32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) b.push_back(static_cast<std::uint8_t>((v >> (8 * i)) & 0xFF)); };
  auto u16 = [&](uint16_t v) { b.push_back(static_cast<std::uint8_t>(v & 0xFF)); b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF)); };
  int frames = rate * secs;
  uint32_t dataLen = static_cast<uint32_t>(frames * 2);
  put("RIFF"); u32(36 + dataLen); put("WAVE");
  put("fmt "); u32(16); u16(1); u16(1); u32(rate); u32(rate * 2); u16(2); u16(16);
  put("data"); u32(dataLen);
  for (int i = 0; i < frames; ++i) {
    double v = std::sin(2 * 3.14159265 * secsFreq * i / rate) * 8000;
    int16_t s = static_cast<int16_t>(v);
    b.push_back(static_cast<std::uint8_t>(s & 0xFF));
    b.push_back(static_cast<std::uint8_t>((s >> 8) & 0xFF));
  }
  return b;
}
} // namespace

int main() {
  using namespace bravo;
  namespace fs = std::filesystem;
  std::string dir = "test_saves_tmp";
  fs::remove_all(dir);
  fs::create_directories(dir);

  // 1) SaveStore round-trip (numbers stay numbers, text stays text)
  {
    SaveStore st(dir, "example.tiny-garden");
    assert(st.load());
    assert(st.get("missing", Value::number(42)).num == 42);
    st.set("score", Value::number(123));
    st.set("name", Value::string_("ala"));
    assert(st.save());
    SaveStore st2(dir, "example.tiny-garden");
    assert(st2.load());
    assert(st2.get("score", Value::nil()).num == 123);
    assert(st2.get("name", Value::nil()).str == "ala");
    // path safety: weird ids are flattened
    SaveStore evil(dir, "../../etc/passwd");
    assert(evil.path().find("..") == std::string::npos);
  }

  // 2) EasyScript save API + random_seed determinism
  {
    Framebuffer fb; InputState in; Host host;
    SaveStore st(dir, "test.game");
    st.load();
    host.saves = &st;
    host.fb = &fb; host.input = &in;
    auto ls = loadScript(R"ES(
function run() {
    save_set("best", 777)
    random_seed(42)
    let a = random()
    random_seed(42)
    let b = random()
    return [save_get("best", 0), a - b, save_get("nope", 5)]
}
)ES", "test.es", host);
    assert(ls.ok);
    Value out; std::string err;
    assert(ls.vm->callFunction("run", {}, out, err));
    assert(out.type == Value::Array && out.arr->size() == 3);
    assert((*out.arr)[0].num == 777);                 // saved value
    assert(std::fabs((*out.arr)[1].num) < 1e-12);     // same seed -> same value
    assert((*out.arr)[2].num == 5);                   // fallback
    // persisted across store instances
    SaveStore st2(dir, "test.game");
    st2.load();
    assert(st2.get("best", Value::nil()).num == 777);
    delete ls.vm;
  }

  // 3) WAV: parse + register + play (no audio device needed in CI: play()
  //    on uninitialized-but-registered sound returns true/silent).
  {
    SdlAudio audio; // not init()'ed: addSound still parses
    auto wav = makeWav();
    assert(audio.addSound("beep", wav));
    assert(audio.play("beep"));
    assert(!audio.play("nope"));
    assert(!audio.addSound("bad", {'n', 'o', 'p', 'e'}));
  }

  fs::remove_all(dir);
  std::cout << "saves_audio_test: PASS\n";
  return 0;
}
