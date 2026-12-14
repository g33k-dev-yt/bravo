#include "assets.h"

namespace bravo {

bool loadSpritesJson(const std::string& text, SpriteSheet& sheet, std::string& errorOut) {
  JsonValue root;
  if (!parseJson(text, root, errorOut)) { errorOut = "sprites.json: " + errorOut; return false; }
  if (auto* t = root.get("transparent_index")) sheet.transparentIndex = static_cast<int>(t->number);
  const JsonValue* spr = root.get("sprites");
  if (!spr || spr->type != JsonValue::Object) { errorOut = "sprites.json: brak obiektu \"sprites\""; return false; }
  for (auto& [name, v] : spr->obj) {
    SpriteDef d;
    auto num = [&](const char* k, int& out) {
      auto* f = v.get(k);
      if (!f || !f->isNumber()) { errorOut = "sprites.json: sprite \"" + name + "\" brak pola " + k; return false; }
      out = static_cast<int>(f->number);
      return true;
    };
    if (!num("x", d.x) || !num("y", d.y) || !num("w", d.w) || !num("h", d.h)) return false;
    if (d.w <= 0 || d.h <= 0 || d.x < 0 || d.y < 0) { errorOut = "sprites.json: zly prostokat \"" + name + "\""; return false; }
    sheet.sprites[name] = d;
  }
  return true;
}

bool loadMapJson(const std::string& text, TileMap& out, std::string& errorOut) {
  JsonValue root;
  if (!parseJson(text, root, errorOut)) { errorOut = "mapa: " + errorOut; return false; }
  if (auto* n = root.get("name")) out.name = n->str;
  if (auto* t = root.get("tile_size")) out.tileSize = static_cast<int>(t->number);
  if (auto* w = root.get("width")) out.w = static_cast<int>(w->number);
  if (auto* h = root.get("height")) out.h = static_cast<int>(h->number);
  auto* cells = root.get("cells");
  if (!cells || cells->type != JsonValue::Array) { errorOut = "mapa: brak tablicy \"cells\""; return false; }
  if (out.w <= 0 || out.h <= 0) { errorOut = "mapa: zly rozmiar"; return false; }
  if (static_cast<int>(cells->arr.size()) != out.w * out.h) {
    errorOut = "mapa: cells != width*height"; return false;
  }
  out.cells.clear();
  for (auto& c : cells->arr) out.cells.push_back(c.isString() ? c.str : std::string());
  return true;
}

} // namespace bravo
