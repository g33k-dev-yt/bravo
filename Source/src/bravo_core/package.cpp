#include "package.h"
#include <algorithm>

namespace bravo {

bool isSafePackagePath(const std::string& p) {
  if (p.empty()) return false;
  if (p[0] == '/' || p[0] == '\\') return false;
  if (p.size() >= 2 && p[1] == ':') return false; // drive absolute
  // reject ".." components and backslashes (normalization attacks)
  size_t i = 0;
  while (i <= p.size()) {
    size_t j = p.find('/', i);
    std::string comp = p.substr(i, j == std::string::npos ? std::string::npos : j - i);
    if (comp == ".." || comp == ".") return false;
    if (comp.find('\\') != std::string::npos) return false;
    if (j == std::string::npos) break;
    i = j + 1;
  }
  return true;
}

namespace {
bool reqString(const JsonValue& root, const char* key, std::string& out, std::string& err) {
  auto* v = root.get(key);
  if (!v) { err = std::string("manifest: brak pola \"") + key + "\""; return false; }
  if (!v->isString()) { err = std::string("manifest: pole \"") + key + "\" musi byc tekstem"; return false; }
  out = v->str; return true;
}
bool reqInt(const JsonValue& root, const char* key, int& out, std::string& err) {
  auto* v = root.get(key);
  if (!v) { err = std::string("manifest: brak pola \"") + key + "\""; return false; }
  if (!v->isNumber()) { err = std::string("manifest: pole \"") + key + "\" musi byc liczba"; return false; }
  out = static_cast<int>(v->number); return true;
}
// Optional numeric field. Absent leaves `out` alone; present must be a number.
bool optInt(const JsonValue& root, const char* key, int& out, std::string& err) {
  auto* v = root.get(key);
  if (!v) return true;
  if (!v->isNumber()) { err = std::string("manifest: pole \"") + key + "\" musi byc liczba"; return false; }
  out = static_cast<int>(v->number); return true;
}
} // namespace

bool validateManifest(const std::string& manifestText, GamePackage& pkg, std::string& errorOut) {
  JsonValue root;
  if (!parseJson(manifestText, root, errorOut)) { errorOut = "manifest.json: " + errorOut; return false; }
  if (root.type != JsonValue::Object) { errorOut = "manifest.json: oczekiwano obiektu"; return false; }
  std::string err;
  if (!reqInt(root, "format_version", pkg.formatVersion, err) ||
      !reqInt(root, "api_version", pkg.apiVersion, err) ||
      !reqString(root, "id", pkg.id, err) ||
      !reqString(root, "title", pkg.title, err) ||
      !reqString(root, "entry", pkg.entryPath, err)) {
    errorOut = err; return false;
  }
  if (pkg.formatVersion != 1) { errorOut = "manifest: nieobslugiwana format_version=" + std::to_string(pkg.formatVersion); return false; }
  if (pkg.apiVersion != 1) { errorOut = "manifest: nieobslugiwana api_version=" + std::to_string(pkg.apiVersion); return false; }
  if (pkg.id.empty()) { errorOut = "manifest: puste id"; return false; }
  if (!isSafePackagePath(pkg.entryPath)) { errorOut = "manifest: niebezpieczna sciezka entry \"" + pkg.entryPath + "\""; return false; }
  // Optional per-game instruction budget for a single frame call (a chess
  // search needs more than the 1M default). Clamped so a typo cannot hang
  // the console: 1000..40M.
  if (!optInt(root, "instr_limit", pkg.instrLimit, err)) { errorOut = err; return false; }
  if (pkg.instrLimit < 1000 || pkg.instrLimit > 40000000) {
    errorOut = "manifest: instr_limit musi byc w zakresie 1000..40000000"; return false;
  }
  if (auto* scr = root.get("screen")) {
    auto* w = scr->get("width"); auto* h = scr->get("height");
    if (w && h && (w->number != 160 || h->number != 120)) {
      errorOut = "manifest: ekran API 1 musi miec 160x120"; return false;
    }
  }
  // optional palette path safety
  if (auto* pal = root.get("palette")) {
    if (!pal->isString() || !isSafePackagePath(pal->str)) {
      errorOut = "manifest: niebezpieczna sciezka palette"; return false;
    }
  }
  return true;
}

bool loadPaletteJson(const std::string& text, Palette& out, std::string& errorOut,
                     size_t* colorCount) {
  JsonValue root;
  if (!parseJson(text, root, errorOut)) { errorOut = "palette: " + errorOut; return false; }
  const JsonValue* arr = nullptr;
  if (root.type == JsonValue::Array) arr = &root;
  else if (auto* c = root.get("colors")) arr = c;
  if (!arr || arr->type != JsonValue::Array) {
    errorOut = "palette: oczekiwano tablicy kolorow (2..256)"; return false;
  }
  const size_t n = arr->arr.size();
  if (n < 2 || n > static_cast<size_t>(kPaletteSize)) {
    errorOut = "palette: oczekiwano 2..256 kolorow, jest " + std::to_string(n); return false;
  }
  out = kTestPalette; // unlisted trailing entries keep the default ramp
  for (size_t i = 0; i < n; ++i) {
    if (!arr->arr[i].isString() || !parseHexColor(arr->arr[i].str, out[i].r, out[i].g, out[i].b)) {
      errorOut = "palette: zly kolor #" + std::to_string(i) + " (oczekiwano \"#RRGGBB\")";
      return false;
    }
  }
  if (colorCount) *colorCount = n;
  return true;
}

} // namespace bravo
