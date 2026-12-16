#include "library.h"
#include "atomic_write.h"
#include "json.h"
#include "save_store.h"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <sstream>

namespace bravo {

std::string nowTimestamp() {
  std::time_t t = std::time(nullptr);
  std::tm tmv{};
#if defined(_WIN32)
  localtime_s(&tmv, &t);
#else
  localtime_r(&t, &tmv);
#endif
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d",
                tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min);
  return buf;
}

bool LauncherState::load(const std::string& file, std::string& errorOut) {
  file_ = file;
  recent_.clear();
  collections_.clear();
  language_ = "en";
  query_.clear();
  sort_ = 0;
  shelf_.clear();
  std::ifstream f(file);
  if (!f) return true; // first run
  std::stringstream ss;
  ss << f.rdbuf();
  JsonValue root;
  if (!parseJson(ss.str(), root, errorOut)) {
    errorOut = "launcher state: " + errorOut;
    return false;
  }
  if (auto* arr = root.get("recent")) {
    for (auto& it : arr->arr) {
      RecentEntry e;
      if (auto* v = it.get("id")) e.id = v->str;
      if (auto* v = it.get("path")) e.path = v->str;
      if (auto* v = it.get("last")) e.last = v->str;
      if (auto* v = it.get("plays")) e.plays = static_cast<int>(v->number);
      if (auto* v = it.get("seconds")) e.seconds = static_cast<int>(v->number);
      if (auto* v = it.get("ms")) e.ms = static_cast<int>(v->number);
      if (e.ms < 0 || e.ms > 999) e.ms = 0;
      if (!e.id.empty()) recent_.push_back(e);
    }
  }
  if (auto* v = root.get("language")) language_ = v->str;
  if (auto* v = root.get("query")) query_ = v->str;
  if (auto* v = root.get("sort")) setSortMode(static_cast<int>(v->number));
  if (auto* v = root.get("shelf")) shelf_ = v->str;
  if (auto* arr = root.get("collections")) {
    for (auto& it : arr->arr) {
      Collection c;
      if (auto* v = it.get("name")) c.name = sanitizeCollectionName(v->str);
      if (c.name.empty()) continue; // junk entry, never show an unnamed shelf
      if (auto* members = it.get("ids")) {
        for (auto& m : members->arr) {
          if (m.type != JsonValue::String || m.str.empty()) continue;
          if (static_cast<int>(c.ids.size()) >= kMaxCollectionGames) break;
          if (!c.contains(m.str)) c.ids.push_back(m.str);
        }
      }
      if (findCollection(c.name)) continue; // duplicate name in a hand-edited file
      if (static_cast<int>(collections_.size()) >= kMaxCollections) break;
      collections_.push_back(std::move(c));
    }
  }
  return true;
}

bool LauncherState::save(const std::string& file) const {
  // Built in memory, then written atomically (B7): a crash mid-save can never
  // leave a half-written launcher_state.json that wipes recents and shelves.
  std::ostringstream f;
  f << "{\"recent\":[";
  for (size_t i = 0; i < recent_.size(); ++i) {
    if (i) f << ",";
    f << "{\"id\":\"" << jsonEscape(recent_[i].id) << "\",\"path\":\""
      << jsonEscape(recent_[i].path) << "\",\"last\":\"" << jsonEscape(recent_[i].last)
      << "\",\"plays\":" << recent_[i].plays << ",\"seconds\":" << recent_[i].seconds
      << ",\"ms\":" << recent_[i].ms << "}";
  }
  f << "],\"language\":\"" << jsonEscape(language_) << "\"";
  f << ",\"query\":\"" << jsonEscape(query_) << "\",\"sort\":" << sort_
    << ",\"shelf\":\"" << jsonEscape(shelf_) << "\"";
  // Collections are appended inside the same object: one file, one write.
  f << ",\"collections\":[";
  for (size_t i = 0; i < collections_.size(); ++i) {
    if (i) f << ",";
    f << "{\"name\":\"" << jsonEscape(collections_[i].name) << "\",\"ids\":[";
    for (size_t k = 0; k < collections_[i].ids.size(); ++k) {
      if (k) f << ",";
      f << "\"" << jsonEscape(collections_[i].ids[k]) << "\"";
    }
    f << "]}";
  }
  f << "]}\n";
  return writeFileAtomic(file, f.str());
}

const RecentEntry* LauncherState::find(const std::string& id) const {
  for (auto& e : recent_) if (e.id == id) return &e;
  return nullptr;
}

void LauncherState::markPlayed(const std::string& id, const std::string& path,
                               const std::string& when) {
  for (auto& e : recent_) {
    if (e.id == id) {
      e.last = when;
      e.plays += 1;
      e.path = path;
      return;
    }
  }
  RecentEntry e;
  e.id = id; e.path = path; e.last = when; e.plays = 1;
  recent_.push_back(e);
}

void LauncherState::addPlaytime(const std::string& id, int seconds) {
  if (seconds <= 0) return;
  addPlaytimeMs(id, "", static_cast<long long>(seconds) * 1000);
}

void LauncherState::addPlaytimeByPath(const std::string& path, int seconds) {
  if (seconds <= 0) return;
  addPlaytimeMs("", path, static_cast<long long>(seconds) * 1000);
}

void LauncherState::addPlaytimeMs(const std::string& id, const std::string& path,
                                  long long ms) {
  if (ms <= 0) return;
  auto credit = [ms](RecentEntry& e, long long& carry) {
    carry += ms + e.ms;
    e.seconds += static_cast<int>(carry / 1000);
    e.ms = static_cast<int>(carry % 1000);
  };
  for (auto& e : recent_) {
    if ((!id.empty() && e.id == id) || (!path.empty() && e.path == path)) {
      long long carry = 0;
      credit(e, carry);
      return;
    }
  }
  if (path.empty()) {
    // A game can be timed before it is recorded; keep the data rather than drop it.
    RecentEntry e;
    e.id = id;
    long long carry = 0;
    credit(e, carry);
    recent_.push_back(e);
    return;
  }
  // Timed by path only for a game the state has never seen: ignore, as before.
}

int LauncherState::totalSeconds() const {
  int total = 0;
  for (auto& e : recent_) total += e.seconds;
  return total;
}

LibrarySort nextLibrarySort(LibrarySort s) {
  switch (s) {
    case LibrarySort::TitleAZ: return LibrarySort::TitleZA;
    case LibrarySort::TitleZA: return LibrarySort::LastPlayed;
    default: return LibrarySort::TitleAZ;
  }
}

namespace {
std::string lowerTitle(const std::string& s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) out += static_cast<char>(std::tolower(c));
  return out;
}
} // namespace

int compareLibraryEntries(const LibraryEntry& a, const LibraryEntry& b, LibrarySort sort,
                          const LauncherState& state) {
  if (sort == LibrarySort::LastPlayed) {
    const RecentEntry* ra = state.find(a.id);
    const RecentEntry* rb = state.find(b.id);
    const std::string la = (ra && ra->plays > 0) ? ra->last : std::string();
    const std::string lb = (rb && rb->plays > 0) ? rb->last : std::string();
    if (la != lb) {
      if (la.empty()) return 1;   // never played goes after played games
      if (lb.empty()) return -1;
      return la > lb ? -1 : 1;    // most recent first ("YYYY-MM-DD HH:MM" sorts as text)
    }
  }
  const std::string ta = lowerTitle(a.title), tb = lowerTitle(b.title);
  if (ta != tb) {
    if (sort == LibrarySort::TitleZA) return ta < tb ? 1 : -1;
    return ta < tb ? -1 : 1;
  }
  if (a.id != b.id) return a.id < b.id ? -1 : 1;
  return 0;
}

std::string formatPlaytime(int seconds) {
  if (seconds < 0) seconds = 0;
  char buf[32];
  if (seconds < 60) {
    std::snprintf(buf, sizeof(buf), "%dS", seconds);
  } else if (seconds < 3600) {
    std::snprintf(buf, sizeof(buf), "%dM %02dS", seconds / 60, seconds % 60);
  } else {
    std::snprintf(buf, sizeof(buf), "%dH %02dM", seconds / 3600, (seconds % 3600) / 60);
  }
  return buf;
}

std::vector<RecentEntry> LauncherState::sortedRecent(int limit) const {
  std::vector<RecentEntry> out = recent_;
  std::sort(out.begin(), out.end(), [](const RecentEntry& a, const RecentEntry& b) {
    return a.last > b.last;
  });
  if (limit >= 0 && static_cast<int>(out.size()) > limit) out.resize(static_cast<size_t>(limit));
  return out;
}

// ---- collections ----

bool Collection::contains(const std::string& id) const {
  for (auto& s : ids) if (s == id) return true;
  return false;
}

std::string sanitizeCollectionName(const std::string& name) {
  std::string out;
  for (char ch : name) {
    const unsigned char c = static_cast<unsigned char>(ch);
    char u = static_cast<char>(ch);
    if (u >= 'a' && u <= 'z') u = static_cast<char>(u - 'a' + 'A');
    const bool alnum = (u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9');
    // The 3x5 font has no lowercase and few glyphs, so separators are folded
    // to "_" instead of being dropped: "MY GAMES!" -> "MY_GAMES".
    const bool sep = u == ' ' || u == '-' || u == '_' || u == '.' || u == '!';
    if (!alnum && !sep) continue;
    if (c > 127) continue; // keep names ASCII, the font has nothing else
    if (sep) {
      if (out.empty() || out.back() == '_') continue; // no leading/double "_"
      out += '_';
      continue;
    }
    if (static_cast<int>(out.size()) >= kMaxCollectionName) continue;
    out += u;
  }
  while (!out.empty() && out.back() == '_') out.pop_back();
  return out;
}

Collection* LauncherState::findCollection(const std::string& name) {
  for (auto& c : collections_) if (c.name == name) return &c;
  return nullptr;
}

const Collection* LauncherState::findCollection(const std::string& name) const {
  for (auto& c : collections_) if (c.name == name) return &c;
  return nullptr;
}

Collection* LauncherState::addCollection(const std::string& name) {
  const std::string clean = sanitizeCollectionName(name);
  if (clean.empty()) return nullptr;
  if (findCollection(clean)) return nullptr;
  if (static_cast<int>(collections_.size()) >= kMaxCollections) return nullptr;
  Collection c;
  c.name = clean;
  collections_.push_back(std::move(c));
  return &collections_.back();
}

bool LauncherState::renameCollection(const std::string& from, const std::string& to) {
  const std::string clean = sanitizeCollectionName(to);
  if (clean.empty() || clean == from) return false;
  if (findCollection(clean)) return false; // name already used
  Collection* c = findCollection(from);
  if (!c) return false;
  c->name = clean;
  return true;
}

bool LauncherState::removeCollection(const std::string& name) {
  for (size_t i = 0; i < collections_.size(); ++i) {
    if (collections_[i].name == name) {
      collections_.erase(collections_.begin() + static_cast<long>(i));
      return true;
    }
  }
  return false;
}

bool LauncherState::addToCollection(const std::string& name, const std::string& id) {
  Collection* c = findCollection(name);
  if (!c || id.empty()) return false;
  if (c->contains(id)) return false;
  if (static_cast<int>(c->ids.size()) >= kMaxCollectionGames) return false;
  c->ids.push_back(id);
  return true;
}

bool LauncherState::removeFromCollection(const std::string& name, const std::string& id) {
  Collection* c = findCollection(name);
  if (!c) return false;
  for (size_t i = 0; i < c->ids.size(); ++i) {
    if (c->ids[i] == id) {
      c->ids.erase(c->ids.begin() + static_cast<long>(i));
      return true;
    }
  }
  return false;
}

int LauncherState::pruneCollections(const std::vector<std::string>& knownIds) {
  int removed = 0;
  auto known = [&](const std::string& id) {
    for (auto& k : knownIds) if (k == id) return true;
    return false;
  };
  for (auto& c : collections_) {
    std::vector<std::string> keep;
    for (auto& id : c.ids) {
      if (known(id)) keep.push_back(id);
      else removed += 1;
    }
    c.ids = std::move(keep);
  }
  // Keep shelves the player made even when empty: an empty collection is a
  // deliberate "not filled yet", and silently deleting it loses their work.
  return removed;
}

// ---------------------------------------------------------------------------
// B17: collections export / import
// ---------------------------------------------------------------------------

std::string shortTimestamp(const std::string& ts) {
  if (ts.size() >= 10) return ts.substr(0, 10);
  return {};
}

std::string exportCollectionsJson(const LauncherState& state) {
  std::ostringstream f;
  f << "{\"format\":\"bravo-collections\",\"version\":" << kCollectionExportVersion
    << ",\"collections\":[";
  for (size_t i = 0; i < state.collections().size(); ++i) {
    if (i) f << ",";
    f << "{\"name\":\"" << jsonEscape(state.collections()[i].name) << "\",\"ids\":[";
    for (size_t k = 0; k < state.collections()[i].ids.size(); ++k) {
      if (k) f << ",";
      f << "\"" << jsonEscape(state.collections()[i].ids[k]) << "\"";
    }
    f << "]}";
  }
  f << "]}\n";
  return f.str();
}

namespace {
bool parseCollectionFile(const std::string& text, std::vector<Collection>& out,
                         std::string& errorOut) {
  out.clear();
  JsonValue root;
  if (!parseJson(text, root, errorOut)) {
    errorOut = "kolekcje: nieprawidlowy plik JSON (" + errorOut + ")";
    return false;
  }
  if (root.type != JsonValue::Object) {
    errorOut = "kolekcje: oczekiwano obiektu z formatem pliku";
    return false;
  }
  auto* fmt = root.get("format");
  if (!fmt || !fmt->isString() || fmt->str != "bravo-collections") {
    errorOut = "kolekcje: to nie jest plik kolekcji Bravo (brak formatu bravo-collections)";
    return false;
  }
  auto* ver = root.get("version");
  if (!ver || !ver->isNumber()) {
    errorOut = "kolekcje: brak wersji pliku (oczekiwano 1)";
    return false;
  }
  const int v = static_cast<int>(ver->number);
  if (v != kCollectionExportVersion) {
    errorOut = "kolekcje: nieobslugiwana wersja pliku " + std::to_string(v) +
               " (oczekiwano " + std::to_string(kCollectionExportVersion) + ")";
    return false;
  }
  auto* arr = root.get("collections");
  if (!arr || arr->type != JsonValue::Array) {
    errorOut = "kolekcje: brak listy collections";
    return false;
  }
  for (auto& it : arr->arr) {
    Collection c;
    if (auto* n = it.get("name")) c.name = sanitizeCollectionName(n->str);
    if (c.name.empty()) continue;
    bool dup = false;
    for (const auto& prev : out) if (prev.name == c.name) dup = true;
    if (dup) continue;
    if (auto* ids = it.get("ids")) {
      for (auto& m : ids->arr) {
        if (m.type != JsonValue::String || m.str.empty()) continue;
        if (static_cast<int>(c.ids.size()) >= kMaxCollectionGames) break;
        if (!c.contains(m.str)) c.ids.push_back(m.str);
      }
    }
    out.push_back(std::move(c));
  }
  return true;
}
} // namespace

CollectionImportPlan planCollectionImport(const LauncherState& state,
                                          const std::string& text,
                                          bool replaceExisting) {
  CollectionImportPlan plan;
  std::vector<Collection> incoming;
  if (!parseCollectionFile(text, incoming, plan.error)) return plan;
  plan.ok = true;
  plan.total = static_cast<int>(incoming.size());
  int projected = state.collectionCount();
  for (const auto& c : incoming) {
    const Collection* existing = state.findCollection(c.name);
    if (existing) {
      if (replaceExisting) {
        bool differs = existing->ids != c.ids;
        if (differs) {
          ++plan.replaced;
          plan.notes.push_back("REPLACE " + c.name + " (" +
                               std::to_string(c.ids.size()) + " gier)");
        } else {
          ++plan.kept;
          plan.notes.push_back("KEEP " + c.name + " (bez zmian)");
        }
      } else {
        ++plan.kept;
        plan.notes.push_back("KEEP " + c.name + " (juz istnieje)");
      }
      continue;
    }
    if (projected >= kMaxCollections) {
      ++plan.skipped;
      plan.notes.push_back("SKIP " + c.name + " (limit kolekcji)");
      continue;
    }
    ++plan.added;
    ++projected;
    plan.notes.push_back("ADD " + c.name + " (" + std::to_string(c.ids.size()) + " gier)");
  }
  return plan;
}

bool applyCollectionImport(LauncherState& state, const std::string& text,
                           bool replaceExisting, CollectionImportPlan& plan,
                           std::string& errorOut) {
  plan = planCollectionImport(state, text, replaceExisting);
  if (!plan.ok) {
    errorOut = plan.error;
    return false;
  }
  std::vector<Collection> incoming;
  std::string ignored;
  parseCollectionFile(text, incoming, ignored);
  for (const auto& c : incoming) {
    Collection* existing = state.findCollection(c.name);
    if (existing) {
      if (replaceExisting) {
        existing->ids = c.ids; // only same-name shelves are replaced
      }
      continue;
    }
    Collection* added = state.addCollection(c.name);
    if (!added) continue; // limit reached
    added->ids = c.ids;
  }
  return true;
}

std::string saveIdMismatchWarning(const std::string& oldId, const std::string& newId) {
  if (oldId.empty() || newId.empty() || oldId == newId) return {};
  return "id gry zmienilo sie z \"" + oldId + "\" na \"" + newId +
         "\": nowa wersja uzyje nowego folderu zapisow (stare zapisy zostaja w bravo_saves/" +
         sanitizeSaveId(oldId) + ")";
}

} // namespace bravo
