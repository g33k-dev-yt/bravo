#include "library.h"
#include "json.h"
#include <algorithm>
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
      if (!e.id.empty()) recent_.push_back(e);
    }
  }
  if (auto* v = root.get("language")) language_ = v->str;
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
  std::ofstream f(file, std::ios::trunc);
  if (!f) return false;
  f << "{\"recent\":[";
  for (size_t i = 0; i < recent_.size(); ++i) {
    if (i) f << ",";
    f << "{\"id\":\"" << jsonEscape(recent_[i].id) << "\",\"path\":\""
      << jsonEscape(recent_[i].path) << "\",\"last\":\"" << jsonEscape(recent_[i].last)
      << "\",\"plays\":" << recent_[i].plays << ",\"seconds\":" << recent_[i].seconds << "}";
  }
  f << "],\"language\":\"" << jsonEscape(language_) << "\"";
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
  return static_cast<bool>(f);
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
  for (auto& e : recent_) {
    if (e.id == id) { e.seconds += seconds; return; }
  }
  // A game can be timed before it is recorded; keep the data rather than drop it.
  RecentEntry e;
  e.id = id;
  e.seconds = seconds;
  recent_.push_back(e);
}

void LauncherState::addPlaytimeByPath(const std::string& path, int seconds) {
  if (seconds <= 0) return;
  for (auto& e : recent_) {
    if (e.path == path) { e.seconds += seconds; return; }
  }
}

int LauncherState::totalSeconds() const {
  int total = 0;
  for (auto& e : recent_) total += e.seconds;
  return total;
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

} // namespace bravo
