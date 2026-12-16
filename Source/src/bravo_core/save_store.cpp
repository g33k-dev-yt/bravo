#include "save_store.h"
#include "atomic_write.h"
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace bravo {
namespace fs = std::filesystem;

std::string sanitizeSaveId(const std::string& id) {
  std::string filtered;
  for (char c : id) {
    unsigned char u = static_cast<unsigned char>(c);
    if (std::isalnum(u) || c == '-' || c == '_' || c == '.') filtered += c;
    else filtered += '_';
  }
  // Collapse runs of dots so "..": can never survive as a path component,
  // and drop leading dots so ids can't create hidden directories.
  std::string out;
  for (char c : filtered) {
    if (c == '.') {
      if (out.empty()) continue;                        // no leading dot
      if (out.back() == '.') continue;                   // collapse ".."
    }
    out += c;
  }
  if (out.empty()) out = "game";
  return out;
}

namespace {

bool readWholeFile(const std::string& path, std::string& out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  std::ostringstream ss;
  ss << f.rdbuf();
  out = ss.str();
  return true;
}

const char* const kSaveMagicV2 = "!bravo-save v2";

std::string escapeField(const std::string& s) {
  std::string out;
  out.reserve(s.size());
  for (char c : s) {
    switch (c) {
      case '\\': out += "\\\\"; break;
      case '\t': out += "\\t"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      default: out += c; break;
    }
  }
  return out;
}

std::string unescapeField(const std::string& s) {
  std::string out;
  out.reserve(s.size());
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] != '\\' || i + 1 >= s.size()) {
      out += s[i];
      continue;
    }
    const char e = s[++i];
    if (e == 't') out += '\t';
    else if (e == 'n') out += '\n';
    else if (e == 'r') out += '\r';
    else out += e; // "\\\\" -> '\' and any unknown escape stays literal
  }
  return out;
}

// Parses v2 files (first line "!bravo-save v2", escaped fields) and the old
// v1 files ("key<TAB>value" lines, no escaping). Returns false when any
// non-empty line is malformed (no tab, empty key), but still fills `out` with
// the good lines so a partial recovery is possible.
bool parseSaveText(const std::string& text, std::map<std::string, std::string>& out) {
  out.clear();
  bool clean = true;
  bool versioned = false;
  bool firstLine = true;
  std::istringstream in(text);
  std::string line;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    if (firstLine) {
      firstLine = false;
      if (line == kSaveMagicV2) {
        versioned = true;
        continue;
      }
      if (line.rfind("!bravo-save ", 0) == 0) {
        // A version we do not know: report the file as damaged rather than
        // silently reading fields with the wrong escaping rules.
        clean = false;
        continue;
      }
    }
    const size_t tab = line.find('\t');
    if (tab == std::string::npos || tab == 0) {
      clean = false;
      continue;
    }
    const std::string key = versioned ? unescapeField(line.substr(0, tab))
                                      : line.substr(0, tab);
    const std::string value = versioned ? unescapeField(line.substr(tab + 1))
                                        : line.substr(tab + 1);
    if (key.empty()) {
      clean = false;
      continue;
    }
    out[key] = value;
  }
  return clean;
}

std::string serialize(const std::map<std::string, std::string>& values) {
  std::string out = std::string(kSaveMagicV2) + "\n";
  for (const auto& [k, v] : values)
    out += escapeField(k) + '\t' + escapeField(v) + '\n';
  return out;
}

bool isValidSave(const std::string& path, std::map<std::string, std::string>& out) {
  std::string text;
  if (!readWholeFile(path, text)) return false;
  return parseSaveText(text, out);
}

} // namespace

SaveStore::SaveStore(std::string baseDir, std::string gameId) {
  // resolve "." and ".." style ids already flattened by sanitizeSaveId
  std::string safe = sanitizeSaveId(gameId);
  while (!safe.empty() && safe[0] == '.') safe.erase(safe.begin());
  if (safe.empty()) safe = "game";
  filePath_ = (fs::path(baseDir) / safe / "saves.txt").string();
}

bool SaveStore::load(std::string* noteOut) {
  recovered_ = false;
  values_.clear();
  const std::string mainPath = filePath_;
  const std::string bakPath = filePath_ + ".bak";
  std::error_code ec;
  if (!fs::exists(mainPath, ec)) return true; // first run: no saves yet

  std::string text;
  std::map<std::string, std::string> parsed;
  if (readWholeFile(mainPath, text) && parseSaveText(text, parsed)) {
    values_ = std::move(parsed);
    return true;
  }

  // Damaged saves.txt: keep the broken file for inspection, then try the backup.
  recovered_ = true;
  fs::copy_file(mainPath, mainPath + ".corrupt", fs::copy_options::overwrite_existing, ec);
  std::map<std::string, std::string> backup;
  if (isValidSave(bakPath, backup)) {
    values_ = std::move(backup);
    writeFileAtomic(mainPath, serialize(values_));
    if (noteOut) *noteOut = "saves.txt uszkodzony - przywrocono z saves.txt.bak";
    return true;
  }
  // No usable backup: keep whatever good lines the main file had.
  values_ = std::move(parsed);
  if (noteOut) {
    *noteOut = "saves.txt uszkodzony - odczytano " + std::to_string(values_.size()) +
               " poprawnych wpisow, brak kopii .bak";
  }
  return true;
}

bool SaveStore::save() const {
  std::error_code ec;
  const fs::path dir = fs::path(filePath_).parent_path();
  fs::create_directories(dir, ec);
  if (ec) return false;
  // Keep the previous good file as the backup before replacing it.
  if (fs::exists(filePath_, ec)) {
    fs::copy_file(filePath_, filePath_ + ".bak", fs::copy_options::overwrite_existing, ec);
  }
  return writeFileAtomic(filePath_, serialize(values_));
}

Value SaveStore::get(const std::string& key, const Value& fallback) const {
  auto it = values_.find(key);
  if (it == values_.end()) return fallback;
  // numbers round-trip as numbers; everything else as text
  try {
    size_t used = 0;
    double d = std::stod(it->second, &used);
    if (used == it->second.size()) return Value::number(d);
  } catch (...) {}
  return Value::string_(it->second);
}

void SaveStore::set(const std::string& key, const Value& v) {
  values_[key] = v.toString();
}

} // namespace bravo
