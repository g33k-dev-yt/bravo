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
  std::string path;      // filesystem path to the .brv (UTF-8)
  std::string id;
  std::string title;
  std::string entryPath;
  // B15: optional manifest metadata (empty for packages that do not set it).
  std::string author;
  std::string description;
  std::string gameVersion;
  int formatVersion = 1;
  int apiVersion = 1;
  bool hasCover = false;               // assets/cover.png present
  std::vector<std::uint8_t> coverPng;  // optional indexed PNG bytes
  Palette palette = kTestPalette; // indices for cover/sprites (256 entries)
  // B18: a .brv that failed the light scan stays in the list, marked broken,
  // with the reason in `error`; the rest of the library is unaffected.
  bool broken = false;
  std::string error;
  std::uintmax_t bytes = 0;            // package file size on disk
};

struct RecentEntry {
  std::string id;
  std::string path;
  std::string last;   // "YYYY-MM-DD HH:MM" (sortable)
  int plays = 0;
  int seconds = 0;    // total playtime across all sessions
  int ms = 0;         // leftover milliseconds (< 1000), so short sessions add up (B8)
};

// Cover grid sort order (T key in the launcher, remembered between runs).
enum class LibrarySort { TitleAZ = 0, TitleZA = 1, LastPlayed = 2 };
inline constexpr int kLibrarySortCount = 3;
LibrarySort nextLibrarySort(LibrarySort s);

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
  // Millisecond-accurate session (B8): matches by id or path, carries the
  // sub-second remainder into the next session so 3 x 400 ms = 1 second.
  void addPlaytimeMs(const std::string& id, const std::string& path, long long ms);
  int totalSeconds() const;  // sum over every game in the library state
  // Most recent first, limited to `limit` entries.
  std::vector<RecentEntry> sortedRecent(int limit) const;
  const std::vector<RecentEntry>& recent() const { return recent_; }
  void setFile(std::string f) { file_ = std::move(f); }
  const std::string& file() const { return file_; }
  // UI language code ("en" / "pl"). Defaults to English for first runs.
  const std::string& language() const { return language_; }
  void setLanguage(std::string code) { language_ = std::move(code); }

  // ---- Last launcher view (B9): search text, sort order, open shelf ----
  const std::string& query() const { return query_; }
  void setQuery(std::string q) { query_ = std::move(q); }
  int sortMode() const { return sort_; }
  void setSortMode(int m) { sort_ = (m < 0 || m >= kLibrarySortCount) ? 0 : m; }
  const std::string& shelf() const { return shelf_; }   // collection name or ""
  void setShelf(std::string s) { shelf_ = std::move(s); }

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
  std::string query_;
  int sort_ = 0;
  std::string shelf_;
};

// Orders two library entries for the cover grid. Title orders compare
// case-insensitively; LastPlayed puts the most recently played game first
// (using LauncherState::find) and never-played games after, by title. The
// order is stable: equal keys fall back to id, then to 0.
int compareLibraryEntries(const LibraryEntry& a, const LibraryEntry& b, LibrarySort sort,
                          const LauncherState& state);

std::string nowTimestamp(); // local time "YYYY-MM-DD HH:MM"
// "YYYY-MM-DD HH:MM" -> "YYYY-MM-DD" (empty for anything shorter).
std::string shortTimestamp(const std::string& ts);

// ---- B17: collections export / import ----
// One JSON file holds every shelf:
//   {"format":"bravo-collections","version":1,"collections":[{"name":"..","ids":[".."]}]}
// Unknown format or version is rejected with a readable message. Import never
// deletes existing shelves: names that already exist are kept unless
// replaceExisting is true, in which case only matching names are replaced.
inline constexpr int kCollectionExportVersion = 1;

struct CollectionImportPlan {
  bool ok = false;
  std::string error;
  int total = 0;
  int added = 0;
  int replaced = 0;
  int kept = 0;
  int skipped = 0;
  std::vector<std::string> notes; // human-readable preview lines
};

std::string exportCollectionsJson(const LauncherState& state);
// Parses the file and describes what an import would change, without touching
// the state. `replaceExisting` declares consent for replacing shelves with the
// same name; it never deletes shelves that are absent from the file.
CollectionImportPlan planCollectionImport(const LauncherState& state,
                                          const std::string& text,
                                          bool replaceExisting);
// Applies the import after re-validating the text. On error the state is
// unchanged and `errorOut` explains why.
bool applyCollectionImport(LauncherState& state, const std::string& text,
                           bool replaceExisting, CollectionImportPlan& plan,
                           std::string& errorOut);

// B39: replacing a .brv whose manifest id changed gives the new package a new
// save slot. Returns a warning line when such a change is detected, else "".
std::string saveIdMismatchWarning(const std::string& oldId, const std::string& newId);

} // namespace bravo
