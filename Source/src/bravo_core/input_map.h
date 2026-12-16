#pragma once
#include "input.h"
#include <array>
#include <string>
#include <vector>

namespace bravo {

// Configurable keyboard mapping (B5). Loaded from bravo_data/input.json:
//
//   {
//     "up": ["up", "w"], "down": ["down", "s"],
//     "left": ["left", "a"], "right": ["right", "d"],
//     "a": ["z", "k", "space"], "b": ["x", "j"],
//     "start": ["enter"], "select": ["shift"]
//   }
//
// Actions are the virtual button names (up, down, left, right, a, b, start,
// select). Key names are the ones in keyNameList(): arrows, letters a-z,
// digits 0-9, space, enter, kp_enter, shift, rshift, tab, backspace, escape,
// f1..f12, and punctuation names (comma, period, minus, equals, slash, ...).
// Every action has at least one key; an empty list or an unknown key name is
// an error and the launcher keeps the defaults instead.
struct InputMap {
  std::vector<std::string> keys[kButtonCount];

  static InputMap defaults();
  // Replaces the keys of the listed actions; others keep the defaults.
  void setKeys(Button b, std::vector<std::string> names) {
    keys[static_cast<int>(b)] = std::move(names);
  }
};

bool isKnownKeyName(const std::string& name);
const std::vector<std::string>& knownKeyNames();

// Parses the JSON text. Returns false + errorOut on malformed JSON, unknown
// action, unknown key name or an action with no keys.
bool parseInputMap(const std::string& jsonText, InputMap& out, std::string& errorOut);

} // namespace bravo
