#pragma once
#include "game_api.h"
#include "value.h"
#include <map>
#include <string>

namespace bravo {

// Isolated per-game save store (docs/04_FORMAT_GRY_BRV.md section 5).
// Data lives outside the .brv, under <baseDir>/<sanitized game id>/saves.txt.
// File format: one "key<TAB>value" per line, value = number as text.
class SaveStore {
public:
  SaveStore(std::string baseDir, std::string gameId);
  // Load existing saves (missing file = empty store, not an error).
  bool load();
  // Persist current values. Returns false on IO error.
  bool save() const;
  Value get(const std::string& key, const Value& fallback) const;
  void set(const std::string& key, const Value& v);
  const std::string& path() const { return filePath_; }

private:
  std::string filePath_;
  std::map<std::string, std::string> values_;
};

// Sanitize a game id into a safe directory name (letters, digits, -, _, .).
std::string sanitizeSaveId(const std::string& id);

} // namespace bravo
