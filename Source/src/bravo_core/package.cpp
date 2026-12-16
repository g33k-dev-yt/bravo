#include <cctype>
#include "package.h"
#include <algorithm>
#include <cstdio>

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
// B15: optional text field, capped so a huge description cannot bloat the UI.
bool optText(const JsonValue& root, const char* key, std::string& out, size_t maxLen,
             bool allowNumber, std::string& err) {
  auto* v = root.get(key);
  if (!v) return true;
  if (v->isString()) {
    out = v->str;
  } else if (allowNumber && v->isNumber()) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%g", v->number);
    out = buf;
  } else {
    err = std::string("manifest: pole \"") + key + "\" musi byc tekstem";
    return false;
  }
  if (out.size() > maxLen) out.resize(maxLen);
  return true;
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
  // B15: optional metadata: author, description, version (game version string).
  if (!optText(root, "author", pkg.author, 120, false, err) ||
      !optText(root, "description", pkg.description, 400, false, err) ||
      !optText(root, "version", pkg.gameVersion, 40, true, err) ||
      !optText(root, "min_bravo", pkg.minBravo, 24, true, err)) {
    errorOut = err; return false;
  }
  // E34: optional minimum Bravo runtime version. Packages without the field
  // keep working exactly as before.
  if (!pkg.minBravo.empty() && !isValidVersionString(pkg.minBravo)) {
    errorOut = "manifest: min_bravo musi byc wersja X.Y.Z (np. \"0.1.3\")";
    return false;
  }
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

bool isValidVersionString(const std::string& s) {
  if (s.empty()) return false;
  size_t i = 0;
  if (s[0] == 'v' || s[0] == 'V') i = 1;
  bool digit = false, dot = false;
  size_t parts = 1;
  for (; i < s.size(); ++i) {
    const char c = s[i];
    if (c >= '0' && c <= '9') { digit = true; continue; }
    if (c == '.') {
      if (!digit) return false;
      digit = false; dot = true; ++parts;
      if (parts > 3) return false;
      continue;
    }
    if (c == '-' || c == '+') break; // suffix like -beta / +build
    return false;
  }
  if (!digit) return false;
  (void)dot;
  for (; i < s.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    if (!(std::isalnum(c) || c == '.' || c == '-')) return false;
  }
  return true;
}

int compareVersionStrings(const std::string& a, const std::string& b, bool* valid) {
  auto parse = [](const std::string& s, int out[3]) -> bool {
    out[0] = out[1] = out[2] = 0;
    size_t i = 0;
    if (!s.empty() && (s[0] == 'v' || s[0] == 'V')) i = 1;
    int part = 0;
    bool any = false;
    long long cur = 0;
    for (; i < s.size() && part < 3; ++i) {
      const char c = s[i];
      if (c >= '0' && c <= '9') {
        cur = cur * 10 + (c - '0');
        if (cur > 1000000) cur = 1000000;
        any = true;
      } else if (c == '.') {
        out[part++] = static_cast<int>(cur);
        cur = 0;
      } else {
        break;
      }
    }
    if (part < 3) out[part] = static_cast<int>(cur);
    return any;
  };
  int va[3], vb[3];
  const bool oka = parse(a, va), okb = parse(b, vb);
  if (valid) *valid = oka && okb;
  for (int i = 0; i < 3; ++i) {
    if (va[i] != vb[i]) return va[i] < vb[i] ? -1 : 1;
  }
  return 0;
}

} // namespace bravo
