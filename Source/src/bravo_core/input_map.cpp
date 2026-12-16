#include "input_map.h"
#include "json.h"
#include <algorithm>

namespace bravo {

const std::vector<std::string>& knownKeyNames() {
  static const std::vector<std::string> names = {
      "up", "down", "left", "right",
      "space", "enter", "kp_enter", "shift", "rshift", "tab", "backspace", "escape",
      "comma", "period", "minus", "equals", "slash", "backslash", "semicolon",
      "apostrophe", "lbracket", "rbracket", "grave", "delete", "home", "end",
      "pageup", "pagedown", "insert",
      "f1", "f2", "f3", "f4", "f5", "f6", "f7", "f8", "f9", "f10", "f11", "f12",
      "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m",
      "n", "o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z",
      "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
  };
  return names;
}

bool isKnownKeyName(const std::string& name) {
  const auto& all = knownKeyNames();
  return std::find(all.begin(), all.end(), name) != all.end();
}

// Defaults match the historical hard-coded mapping in sdl_window.cpp.
InputMap InputMap::defaults() {
  InputMap m;
  m.setKeys(Button::Up, {"up", "w"});
  m.setKeys(Button::Down, {"down", "s"});
  m.setKeys(Button::Left, {"left", "a"});
  m.setKeys(Button::Right, {"right", "d"});
  m.setKeys(Button::A, {"z", "k", "space"});
  m.setKeys(Button::B, {"x", "j"});
  m.setKeys(Button::Start, {"enter", "kp_enter"});
  m.setKeys(Button::Select, {"rshift", "shift"});
  return m;
}

bool parseInputMap(const std::string& jsonText, InputMap& out, std::string& errorOut) {
  JsonValue root;
  if (!parseJson(jsonText, root, errorOut)) {
    errorOut = "input.json: " + errorOut;
    return false;
  }
  if (root.type != JsonValue::Object) {
    errorOut = "input.json: expected a JSON object of action -> [keys]";
    return false;
  }
  InputMap map = InputMap::defaults();
  for (const auto& [action, value] : root.obj) {
    Button btn;
    if (!buttonFromName(action, btn)) {
      errorOut = "input.json: unknown action \"" + action +
                 "\" (use up, down, left, right, a, b, start, select)";
      return false;
    }
    if (value.type != JsonValue::Array) {
      errorOut = "input.json: \"" + action + "\" must be a list of key names";
      return false;
    }
    std::vector<std::string> keys;
    for (const auto& item : value.arr) {
      if (item.type != JsonValue::String) {
        errorOut = "input.json: \"" + action + "\" contains something that is not a key name";
        return false;
      }
      std::string name = item.str;
      for (char& c : name) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
      // "lshift" is the same physical key as "shift" in our table.
      const std::string canon = (name == "lshift") ? "shift" : name;
      if (!isKnownKeyName(canon)) {
        errorOut = "input.json: unknown key \"" + item.str + "\" for " + action;
        return false;
      }
      if (std::find(keys.begin(), keys.end(), canon) == keys.end()) keys.push_back(canon);
    }
    if (keys.empty()) {
      errorOut = "input.json: \"" + action + "\" has no keys";
      return false;
    }
    map.setKeys(btn, std::move(keys));
  }
  out = std::move(map);
  return true;
}

} // namespace bravo
