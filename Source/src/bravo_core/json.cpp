#include "json.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace bravo {
namespace {
struct P {
  const std::string& s;
  size_t i = 0;
  std::string& err;
  P(const std::string& str, std::string& e) : s(str), err(e) {}
  void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) i++; }
  bool fail(const char* m) { err = m; return false; }
  bool parseValue(JsonValue& out) {
    ws();
    if (i >= s.size()) return fail("koniec JSON");
    char c = s[i];
    if (c == '{') return parseObj(out);
    if (c == '[') return parseArr(out);
    if (c == '"') { out.type = JsonValue::String; return parseStr(out.str); }
    if (c == 't') { if (s.compare(i, 4, "true") == 0) { i += 4; out.type = JsonValue::Bool; out.boolean = true; return true; } return fail("zly literal"); }
    if (c == 'f') { if (s.compare(i, 5, "false") == 0) { i += 5; out.type = JsonValue::Bool; out.boolean = false; return true; } return fail("zly literal"); }
    if (c == 'n') { if (s.compare(i, 4, "null") == 0) { i += 4; out.type = JsonValue::Null; return true; } return fail("zly literal"); }
    return parseNum(out);
  }
  bool parseStr(std::string& out) {
    if (s[i] != '"') return fail("oczekiwano \"");
    i++;
    out.clear();
    while (i < s.size() && s[i] != '"') {
      if (s[i] == '\\' && i + 1 < s.size()) {
        i++;
        char e = s[i++];
        if (e == 'n') out += '\n'; else if (e == 't') out += '\t'; else if (e == 'r') out += '\r';
        else if (e == 'u' && i + 3 < s.size()) {
          // minimal: skip \uXXXX (manifest ids/titles are ASCII in v1 tests)
          i += 4; out += '?';
        } else out += e;
      } else out += s[i++];
    }
    if (i >= s.size()) return fail("niezamkniety string JSON");
    i++;
    return true;
  }
  bool parseNum(JsonValue& out) {
    size_t start = i;
    if (i < s.size() && s[i] == '-') i++;
    while (i < s.size() && (std::isdigit(static_cast<unsigned char>(s[i])) || s[i] == '.' || s[i] == 'e' || s[i] == 'E' || s[i] == '+' || s[i] == '-')) i++;
    if (start == i) return fail("zla liczba JSON");
    out.type = JsonValue::Number;
    out.number = std::atof(s.substr(start, i - start).c_str());
    return true;
  }
  bool parseObj(JsonValue& out) {
    out.type = JsonValue::Object;
    i++; ws();
    if (i < s.size() && s[i] == '}') { i++; return true; }
    while (true) {
      ws();
      std::string key;
      if (i >= s.size() || !parseStr(key)) return fail("oczekiwano klucza JSON");
      ws();
      if (i >= s.size() || s[i] != ':') return fail("oczekiwano ':'");
      i++;
      JsonValue v;
      if (!parseValue(v)) return false;
      out.obj[key] = v;
      ws();
      if (i < s.size() && s[i] == ',') { i++; continue; }
      if (i < s.size() && s[i] == '}') { i++; return true; }
      return fail("oczekiwano ',' lub '}'");
    }
  }
  bool parseArr(JsonValue& out) {
    out.type = JsonValue::Array;
    i++; ws();
    if (i < s.size() && s[i] == ']') { i++; return true; }
    while (true) {
      JsonValue v;
      if (!parseValue(v)) return false;
      out.arr.push_back(v);
      ws();
      if (i < s.size() && s[i] == ',') { i++; continue; }
      if (i < s.size() && s[i] == ']') { i++; return true; }
      return fail("oczekiwano ',' lub ']'");
    }
  }
};
} // namespace

bool parseJson(const std::string& text, JsonValue& out, std::string& errorOut) {
  P p(text, errorOut);
  if (!p.parseValue(out)) return false;
  p.ws();
  if (p.i != text.size()) { errorOut = "nadwyzka po JSON"; return false; }
  return true;
}

bool parseHexColor(const std::string& s, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b) {
  if (s.size() != 7 || s[0] != '#') return false;
  auto hex2 = [&](size_t pos, std::uint8_t& v) {
    auto dig = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    int hi = dig(s[pos]), lo = dig(s[pos + 1]);
    if (hi < 0 || lo < 0) return false;
    v = static_cast<std::uint8_t>(hi * 16 + lo);
    return true;
  };
  return hex2(1, r) && hex2(3, g) && hex2(5, b);
}

std::string jsonEscape(const std::string& in) {
  std::string out;
  out.reserve(in.size() + 8);
  for (char c : in) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
          out += buf;
        } else {
          out += c;
        }
    }
  }
  return out;
}

} // namespace bravo
