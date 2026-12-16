#pragma once
#include "game_api.h"
#include "value.h"
#include <map>
#include <string>

namespace bravo {

// Isolated per-game save store (docs/04_FORMAT_GRY_BRV.md section 5).
// Data lives outside the .brv, under <baseDir>/<sanitized game id>/saves.txt.
// File format (E13, version 2):
//   !bravo-save v2
//   <escaped key><TAB><escaped value>
// One entry per line. Keys and values escape backslash, tab, CR and LF as
// \\, \t, \r, \n. Files without the header line are the old 0.1.x format
// ("key<TAB>value" per line, no escaping) and are still read correctly.
constexpr int kSaveFormatVersion = 2;
//
// Writes are atomic (B7): saves.txt.tmp is written first and renamed over
// saves.txt; the previous good file is kept as saves.txt.bak. load() validates
// the file and recovers from a damaged one (B3): corrupt main -> keep a copy as
// saves.txt.corrupt, load the backup, and rewrite the main file from it.
class SaveStore {
public:
  SaveStore(std::string baseDir, std::string gameId);
  // Load existing saves (missing file = empty store, not an error).
  // `noteOut` (optional) receives a readable message when recovery happened.
  bool load(std::string* noteOut = nullptr);
  // Persist current values atomically. Returns false on IO error.
  bool save() const;
  Value get(const std::string& key, const Value& fallback) const;
  void set(const std::string& key, const Value& v);
  const std::string& path() const { return filePath_; }
  bool recovered() const { return recovered_; }

private:
  std::string filePath_;
  std::map<std::string, std::string> values_;
  mutable bool recovered_ = false;
};

// Sanitize a game id into a safe directory name (letters, digits, -, _, .).
std::string sanitizeSaveId(const std::string& id);

} // namespace bravo
