#pragma once
#include <array>
#include <string>
#include <vector>

namespace bravo {

// Virtual buttons (docs/02_SPECYFIKACJA_BRAVO.md section 4).
enum class Button : int { Up=0, Down, Left, Right, A, B, Start, Select, Count };
inline constexpr int kButtonCount = static_cast<int>(Button::Count);

inline const char* buttonName(Button b) {
  switch (b) {
    case Button::Up: return "up"; case Button::Down: return "down";
    case Button::Left: return "left"; case Button::Right: return "right";
    case Button::A: return "a"; case Button::B: return "b";
    case Button::Start: return "start"; case Button::Select: return "select";
    default: return "";
  }
}
inline bool buttonFromName(const std::string& name, Button& out) {
  for (int i = 0; i < kButtonCount; ++i) {
    auto b = static_cast<Button>(i);
    if (name == buttonName(b)) { out = b; return true; }
  }
  return false;
}
// Canonical button names in enum order; derived from buttonName() so the
// runtime, the launcher and the generated EasyScript reference share one list.
inline const std::vector<std::string>& easyScriptButtonNames() {
  static const std::vector<std::string> names = [] {
    std::vector<std::string> v;
    for (int i = 0; i < kButtonCount; ++i)
      v.emplace_back(buttonName(static_cast<Button>(i)));
    return v;
  }();
  return names;
}

struct Buttons {
  std::array<bool, kButtonCount> held{};
  bool get(Button b) const { return held[static_cast<int>(b)]; }
  void set(Button b, bool v) { held[static_cast<int>(b)] = v; }
};

// Edge detection per simulation step: pressed = went down this step.
struct InputState {
  Buttons current{};
  Buttons previous{};
  void beginStep(const Buttons& raw) { previous = current; current = raw; }
  bool button(Button b) const { return current.get(b); }
  bool pressed(Button b) const { return current.get(b) && !previous.get(b); }
  bool released(Button b) const { return !current.get(b) && previous.get(b); }
  void clear() { current = {}; previous = {}; }
};

// Sticky presses. A quick tap can start and end between two frames, so sampling
// key state once per frame would never see it; this remembers the press until a
// step consumes it, so short taps always reach the game.
struct PressLatch {
  Buttons pending{};
  void note(Button b) { pending.set(b, true); }
  Buttons merge(const Buttons& raw) const {
    Buttons out = raw;
    for (int i = 0; i < kButtonCount; ++i)
      if (pending.held[static_cast<size_t>(i)]) out.held[static_cast<size_t>(i)] = true;
    return out;
  }
  void clear() { pending = {}; }
};

} // namespace bravo
