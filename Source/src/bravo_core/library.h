#pragma once
#include "palette.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace bravo {

// One game discovered in the library folder (metadata from manifest.json only;
// no new manifest fields are invented — docs/04_FORMAT_GRY_BRV.md).
struct LibraryEntry {
  std::string path;      // filesystem path to the .brv
  std::string id;
  std::string title;
  std::string entryPath;
  int formatVersion = 1;
  int apiVersion = 1;
  bool hasCover = false;               // assets/cover.png present
  std::vector<std::uint8_t> coverPng;  // optional indexed PNG bytes
  Palette palette = kTestPalette; // indices for cover/sprites (256 entries)
};

struct RecentEntry {
  std::string id;
  std::string path;
  std::string last;   // "YYYY-MM-DD HH:MM" (sortable)
  int plays = 0;
  int seconds = 0;    // total playtime across all sessions
};

// A user-made list of games. Members are stored by manifest id, so renaming or
// moving a .brv keeps every collection intact; the launcher drops ids that no
// longer exist in the games folder on the next scan.
struct Collection {
  std::string name;
  std::vector<std::string> ids;
  bool contains(const std::string& id) const;
};

// Names go straight into the narrow sidebar, which only knows A-Z, 0-9 and a
// few separators: uppercase them, collapse junk and cap the length.
inline constexpr int kMaxCollectionName = 16;
inline constexpr int kMaxCollections = 12;
inline constexpr int kMaxCollectionGames = 64;
std::string sanitizeCollectionName(const std::string& name);

// Human-readable playtime: "45S", "12M 30S", "3H 07M". Never empty, so the UI
// can print it unconditionally.
std::string formatPlaytime(int seconds);

// Launcher persistence: recent games, play counts and playtime.
// Stored as JSON in the Bravo data directory (outside any .brv).
class LauncherState {
public:
  bool load(const std::string& file, std::string& errorOut);
  bool save(const std::string& file) const;
  const RecentEntry* find(const std::string& id) const;
  void markPlayed(const std::string& id, const std::string& path, const std::string& when);
  // Adds a finished session. Ignores <= 0 so a failed launch adds nothing.
  void addPlaytime(const std::string& id, int seconds);
  void addPlaytimeByPath(const std::string& path, int seconds);
  int totalSeconds() const;  // sum over every game in the library state
  // Most recent first, limited to `limit` entries.
  std::vector<RecentEntry> sortedRecent(int limit) const;
  const std::vector<RecentEntry>& recent() const { return recent_; }
  void setFile(std::string f) { file_ = std::move(f); }
  const std::string& file() const { return file_; }
  // UI language code ("en" / "pl"). Defaults to English for first runs.
  const std::string& language() const { return language_; }
  void setLanguage(std::string code) { language_ = std::move(code); }

  // ---- Custom collections (user-made shelves of games) ----
  const std::vector<Collection>& collections() const { return collections_; }
  int collectionCount() const { return static_cast<int>(collections_.size()); }
  Collection* findCollection(const std::string& name);
  const Collection* findCollection(const std::string& name) const;
  // Creates an empty collection. Returns nullptr when the name is empty, already
  // taken, or the limit is reached.
  Collection* addCollection(const std::string& name);
  // Renames in place, keeping members. Returns false on an invalid/taken name.
  bool renameCollection(const std::string& from, const std::string& to);
  bool removeCollection(const std::string& name);
  // Adds/removes one game id. Returns true when the membership actually changed.
  bool addToCollection(const std::string& name, const std::string& id);
  bool removeFromCollection(const std::string& name, const std::string& id);
  // Drops ids that are no longer in the library, then empty collections that
  // the player never filled. Returns how many games were removed.
  int pruneCollections(const std::vector<std::string>& knownIds);

private:
  std::vector<RecentEntry> recent_;
  std::vector<Collection> collections_;
  std::string file_;
  std::string language_ = "en";
};

std::string nowTimestamp(); // local time "YYYY-MM-DD HH:MM"

} // namespace bravo
