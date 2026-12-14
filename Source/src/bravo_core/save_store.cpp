#include "save_store.h"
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

SaveStore::SaveStore(std::string baseDir, std::string gameId) {
  // resolve "." and ".." style ids already flattened by sanitizeSaveId
  std::string safe = sanitizeSaveId(gameId);
  while (!safe.empty() && safe[0] == '.') safe.erase(safe.begin());
  if (safe.empty()) safe = "game";
  filePath_ = (fs::path(baseDir) / safe / "saves.txt").string();
}

bool SaveStore::load() {
  std::ifstream f(filePath_);
  if (!f) return true; // first run: no saves yet
  std::string line;
  while (std::getline(f, line)) {
    size_t tab = line.find('\t');
    if (tab == std::string::npos) continue;
    values_[line.substr(0, tab)] = line.substr(tab + 1);
  }
  return true;
}

bool SaveStore::save() const {
  std::error_code ec;
  fs::create_directories(fs::path(filePath_).parent_path(), ec);
  if (ec) return false;
  std::ofstream f(filePath_, std::ios::trunc);
  if (!f) return false;
  for (auto& [k, v] : values_) f << k << '\t' << v << '\n';
  return static_cast<bool>(f);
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
