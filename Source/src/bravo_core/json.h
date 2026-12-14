#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace bravo {

// Minimal JSON reader for manifest.json / palette.json (docs/04_FORMAT_GRY_BRV.md).
// Supports objects, arrays, strings, numbers, bool, null. Written small on purpose.
struct JsonValue {
  enum Type { Null, Bool, Number, String, Array, Object } type = Null;
  bool boolean = false;
  double number = 0;
  std::string str;
  std::vector<JsonValue> arr;
  std::map<std::string, JsonValue> obj;

  const JsonValue* get(const std::string& key) const {
    if (type != Object) return nullptr;
    auto it = obj.find(key);
    return it == obj.end() ? nullptr : &it->second;
  }
  bool isString() const { return type == String; }
  bool isNumber() const { return type == Number; }
};

bool parseJson(const std::string& text, JsonValue& out, std::string& errorOut);
bool parseHexColor(const std::string& s, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b);

// Escapes a string for embedding between double quotes. Needed because Windows
// paths contain backslashes: writing them raw produces invalid JSON ("\U").
std::string jsonEscape(const std::string& in);

} // namespace bravo
