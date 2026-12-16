#include "game_api.h"
#include "suggest.h"
#include <cmath>
#include <unordered_set>

namespace bravo {
namespace {
bool need(const char* fn, const std::vector<Value>& a, size_t n,
          RuntimeError& err) {
  if (a.size() != n) {
    err.message = std::string(fn) + ": oczekiwano " + std::to_string(n) +
                  " argumentow, jest " + std::to_string(a.size());
    return false;
  }
  return true;
}
bool num(const char* fn, const Value& v, double& out, RuntimeError& err) {
  if (v.type != Value::Number) {
    err.message = std::string(fn) + ": oczekiwano liczby, jest " + v.typeName();
    return false;
  }
  out = v.num; return true;
}
bool colorIdx(const char* fn, const Value& v, std::uint8_t& out, RuntimeError& err) {
  double d; if (!num(fn, v, d, err)) return false;
  long long iv = static_cast<long long>(std::llround(d));
  if (iv < 0 || iv >= kPaletteSize) {
    err.message = std::string(fn) + ": kolor poza zakresem 0.." + std::to_string(kPaletteSize - 1);
    return false;
  }
  out = static_cast<std::uint8_t>(iv); return true;
}
int iround(double d) { return static_cast<int>(std::llround(d)); }
} // namespace

const std::vector<BuiltinSpec>& easyScriptBuiltins() {
  static const std::vector<BuiltinSpec> kBuiltins = {
      {"clear", "clear(color)", "nil", "draw",
       "Fill the whole 160x120 screen with a palette colour (0..255).", ""},
      {"pixel", "pixel(x, y, color)", "nil", "draw",
       "Draw one pixel at world (x, y); the camera offset is applied.", ""},
      {"rect", "rect(x, y, w, h, color)", "nil", "draw",
       "Draw a filled rectangle at world (x, y) with size w x h.", ""},
      {"outline", "outline(x, y, w, h, color)", "nil", "draw",
       "Draw a one-pixel rectangle border at world (x, y) with size w x h.", ""},
      {"line", "line(x1, y1, x2, y2, color)", "nil", "draw",
       "Draw a one-pixel line from (x1, y1) to (x2, y2).", ""},
      {"text", "text(x, y, value, color)", "nil", "draw",
       "Draw text with the 3x5 font; any value is converted to text, \\n starts a new line.", ""},
      {"camera", "camera(x, y)", "nil", "draw",
       "Set the camera offset applied to draw calls until changed (0, 0 resets it).",
       "noun used as a command (setter); kept for compatibility"},
      {"button", "button(name)", "bool", "input",
       "True while the named virtual button is held (up, down, left, right, a, b, start, select).", ""},
      {"button_pressed", "button_pressed(name)", "bool", "input",
       "True on the step the named button went down.", ""},
      {"button_released", "button_released(name)", "bool", "input",
       "True on the step the named button went up.", ""},
      {"play", "play(id)", "nil", "audio",
       "Play the sound registered under id (e.g. assets/audio/bloom).",
       "asymmetric pair with stop_audio (play vs stop_audio); kept for compatibility"},
      {"stop_audio", "stop_audio()", "nil", "audio",
       "Stop the currently playing sound.",
       "asymmetric pair with play (play vs stop_audio); kept for compatibility"},
      {"random", "random() | random(min, max)", "number", "math",
       "Uniform random number: [0, 1) with no arguments, [min, max) with two.", ""},
      {"random_seed", "random_seed(seed)", "bool", "math",
       "Reseed the generator; the same seed always yields the same sequence.", ""},
      {"save_get", "save_get(key, fallback)", "any", "saves",
       "Read key from the game's save slot, or return fallback when it is missing.", ""},
      {"save_set", "save_set(key, value)", "nil", "saves",
       "Store value under key in the game's save slot.", ""},
      {"log", "log(value)", "nil", "debug",
       "Print value as a Bravo: log: line on stdout (shown in BravoGE's Log panel).", ""},
      {"sprite", "sprite(id, x, y[, flip_x[, flip_y]])", "nil", "assets",
       "Draw the named sprite from the package's sprite sheet, optionally flipped.", ""},
      {"map_draw", "map_draw(id, x, y)", "nil", "assets",
       "Draw the named tile map with its top-left corner at world (x, y).", ""},
      {"language", "language()", "string", "system",
       "Current launcher/UI language code: \"en\" or \"pl\".",
       "noun getter without get_ prefix; kept for compatibility"},
  };
  return kBuiltins;
}

const std::vector<DeprecatedBuiltin>& deprecatedBuiltins() {
  static const std::vector<DeprecatedBuiltin> kAliases = {
      {"cls", "clear", "0.1.3", "TBD"},
      {"fill_rect", "rect", "0.1.3", "TBD"},
      {"print_text", "text", "0.1.3", "TBD"},
  };
  return kAliases;
}

const char* deprecatedBuiltinReplacement(const std::string& name) {
  for (const auto& d : deprecatedBuiltins())
    if (name == d.oldName) return d.replacement;
  return nullptr;
}

bool isBuiltinName(const std::string& n) {
  // Hot path: every call expression asks this. Built once from the table.
  static const std::unordered_set<std::string> names = [] {
    std::unordered_set<std::string> s;
    for (const auto& b : easyScriptBuiltins()) s.insert(b.name);
    for (const auto& d : deprecatedBuiltins()) s.insert(d.oldName);
    return s;
  }();
  return names.count(n) != 0;
}

bool callBuiltin(const std::string& origName, const std::vector<Value>& a,
                 GameHost& host, Value& out, RuntimeError& err) {
  out = Value::nil();
  // E33: deprecated aliases are resolved to their canonical built-in. The
  // error messages inside the implementation name the canonical function.
  const std::string name = deprecatedBuiltinReplacement(origName)
                               ? std::string(deprecatedBuiltinReplacement(origName))
                               : origName;
  auto& fb = *host.fb;
  if (name == "clear") {
    if (!need("clear", a, 1, err)) return false;
    std::uint8_t c; if (!colorIdx("clear", a[0], c, err)) return false;
    fb.clear(c); return true;
  }
  if (name == "pixel") {
    if (!need("pixel", a, 3, err)) return false;
    double x, y; std::uint8_t c;
    if (!num("pixel", a[0], x, err) || !num("pixel", a[1], y, err) || !colorIdx("pixel", a[2], c, err)) return false;
    fb.setPixel(iround(x) - host.camX, iround(y) - host.camY, c); return true;
  }
  if (name == "rect") {
    if (!need("rect", a, 5, err)) return false;
    double x, y, w, h; std::uint8_t c;
    if (!num("rect", a[0], x, err) || !num("rect", a[1], y, err) ||
        !num("rect", a[2], w, err) || !num("rect", a[3], h, err) ||
        !colorIdx("rect", a[4], c, err)) return false;
    fb.fillRect(iround(x) - host.camX, iround(y) - host.camY, iround(w), iround(h), c); return true;
  }
  if (name == "outline") {
    if (!need("outline", a, 5, err)) return false;
    double x, y, w, h; std::uint8_t c;
    if (!num("outline", a[0], x, err) || !num("outline", a[1], y, err) ||
        !num("outline", a[2], w, err) || !num("outline", a[3], h, err) ||
        !colorIdx("outline", a[4], c, err)) return false;
    fb.outlineRect(iround(x) - host.camX, iround(y) - host.camY, iround(w), iround(h), c); return true;
  }
  if (name == "line") {
    if (!need("line", a, 5, err)) return false;
    double x1, y1, x2, y2; std::uint8_t c;
    if (!num("line", a[0], x1, err) || !num("line", a[1], y1, err) ||
        !num("line", a[2], x2, err) || !num("line", a[3], y2, err) ||
        !colorIdx("line", a[4], c, err)) return false;
    fb.line(iround(x1) - host.camX, iround(y1) - host.camY, iround(x2) - host.camX, iround(y2) - host.camY, c); return true;
  }
  if (name == "text") {
    if (!need("text", a, 4, err)) return false;
    double x, y; std::uint8_t c;
    if (!num("text", a[0], x, err) || !num("text", a[1], y, err) || !colorIdx("text", a[3], c, err)) return false;
    fb.text(iround(x) - host.camX, iround(y) - host.camY, a[2].toString(), c); return true;
  }
  if (name == "camera") {
    if (!need("camera", a, 2, err)) return false;
    double x, y;
    if (!num("camera", a[0], x, err) || !num("camera", a[1], y, err)) return false;
    host.camX = iround(x); host.camY = iround(y); return true;
  }
  if (name == "button" || name == "button_pressed" || name == "button_released") {
    if (!need(name.c_str(), a, 1, err)) return false;
    if (a[0].type != Value::String) { err.message = name + ": oczekiwano nazwy przycisku (tekst)"; return false; }
    Button b;
    if (!buttonFromName(a[0].str, b)) {
      err.message = name + ": nieznany przycisk \"" + a[0].str + "\"" +
                    suggestionSuffix(a[0].str, easyScriptButtonNames());
      return false;
    }
    bool v = name == "button" ? host.input->button(b)
             : name == "button_pressed" ? host.input->pressed(b)
                                        : host.input->released(b);
    out = Value::boolean_(v); return true;
  }
  if (name == "log") {
    if (!need("log", a, 1, err)) return false;
    host.logs.push_back(a[0].toString()); return true;
  }
  if (name == "random") {
    if (a.size() == 0) { out = Value::number(host.random01()); return true; }
    if (a.size() != 2) { err.message = "random: oczekiwano 0 lub 2 argumentow"; return false; }
    double lo, hi;
    if (!num("random", a[0], lo, err) || !num("random", a[1], hi, err)) return false;
    out = Value::number(lo + (hi - lo) * host.random01()); return true;
  }
  if (name == "random_seed") {
    if (!need("random_seed", a, 1, err)) return false;
    double s; if (!num("random_seed", a[0], s, err)) return false;
    out = Value::boolean_(host.randomSeed(s)); return true;
  }
  if (name == "language") {
    if (!need("language", a, 0, err)) return false;
    out = Value::string_(host.language());
    return true;
  }
  if (name == "save_get") {
    if (!need("save_get", a, 2, err)) return false;
    if (a[0].type != Value::String) { err.message = "save_get: klucz musi byc tekstem"; return false; }
    out = host.saveGet(a[0].str, a[1]); return true;
  }
  if (name == "save_set") {
    if (!need("save_set", a, 2, err)) return false;
    if (a[0].type != Value::String) { err.message = "save_set: klucz musi byc tekstem"; return false; }
    if (!host.saveSet(a[0].str, a[1])) { err.message = "save_set: brak magazynu zapisow"; return false; }
    return true;
  }
  if (name == "play") {
    if (!need("play", a, 1, err)) return false;
    const std::string id = a[0].toString();
    if (!host.playSound(id)) {
      err.message = "play: nieznany dzwiek \"" + id + "\"" +
                    suggestionSuffix(id, host.soundNames());
      return false;
    }
    return true;
  }
  if (name == "stop_audio") { host.stopAudio(); return true; }
  if (name == "sprite") {
    if (!host.sprites) { err.message = "sprite: brak arkusza sprite'ow w pakiecie"; return false; }
    if (a.size() < 3 || a.size() > 5) { err.message = "sprite: oczekiwano sprite(id,x,y[,flip_x[,flip_y]])"; return false; }
    if (a[0].type != Value::String) { err.message = "sprite: id musi byc tekstem"; return false; }
    auto sit = host.sprites->sprites.find(a[0].str);
    if (sit == host.sprites->sprites.end()) {
      std::vector<std::string> names;
      names.reserve(host.sprites->sprites.size());
      for (const auto& entry : host.sprites->sprites) names.push_back(entry.first);
      err.message = "sprite: nieznany sprite \"" + a[0].str + "\"" +
                    suggestionSuffix(a[0].str, names);
      return false;
    }
    double dx, dy;
    if (!num("sprite", a[1], dx, err) || !num("sprite", a[2], dy, err)) return false;
    bool fx = a.size() > 3 && a[3].truthy();
    bool fy = a.size() > 4 && a[4].truthy();
    const SpriteDef& d = sit->second;
    int ox = iround(dx) - host.camX, oy = iround(dy) - host.camY;
    for (int yy = 0; yy < d.h; ++yy) {
      for (int xx = 0; xx < d.w; ++xx) {
        std::uint8_t v = host.sprites->at(d.x + (fx ? d.w - 1 - xx : xx), d.y + (fy ? d.h - 1 - yy : yy));
        if (v != host.sprites->transparentIndex) fb.setPixel(ox + xx, oy + yy, v);
      }
    }
    return true;
  }
  if (name == "map_draw") {
    if (!host.maps) { err.message = "map_draw: brak map w pakiecie"; return false; }
    if (!need("map_draw", a, 3, err)) return false;
    if (a[0].type != Value::String) { err.message = "map_draw: id musi byc tekstem"; return false; }
    auto mit = host.maps->find(a[0].str);
    if (mit == host.maps->end()) {
      std::vector<std::string> names;
      names.reserve(host.maps->size());
      for (const auto& entry : *host.maps) names.push_back(entry.first);
      err.message = "map_draw: nieznana mapa \"" + a[0].str + "\"" +
                    suggestionSuffix(a[0].str, names);
      return false;
    }
    double dx, dy;
    if (!num("map_draw", a[1], dx, err) || !num("map_draw", a[2], dy, err)) return false;
    const TileMap& m = mit->second;
    int ox = iround(dx) - host.camX, oy = iround(dy) - host.camY;
    for (int ty = 0; ty < m.h; ++ty)
      for (int tx = 0; tx < m.w; ++tx) {
        const std::string& cell = m.cells[static_cast<size_t>(ty * m.w + tx)];
        if (cell.empty() || !host.sprites) continue;
        auto sit = host.sprites->sprites.find(cell);
        if (sit == host.sprites->sprites.end()) continue;
        const SpriteDef& d = sit->second;
        for (int yy = 0; yy < d.h; ++yy)
          for (int xx = 0; xx < d.w; ++xx) {
            std::uint8_t v = host.sprites->at(d.x + xx, d.y + yy);
            if (v != host.sprites->transparentIndex)
              fb.setPixel(ox + tx * m.tileSize + xx, oy + ty * m.tileSize + yy, v);
          }
      }
    return true;
  }
  {
    std::vector<std::string> names;
    names.reserve(easyScriptBuiltins().size());
    for (const auto& b : easyScriptBuiltins()) names.push_back(b.name);
    err.message = "nieznana funkcja wbudowana \"" + name + "\"" +
                  suggestionSuffix(name, names);
  }
  return false;
}

} // namespace bravo
