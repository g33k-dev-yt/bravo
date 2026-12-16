#include "launcher_log.h"
#include "atomic_write.h"
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace bravo {

std::string logSafeName(const std::string& path) {
  const size_t slash = path.find_last_of("/\\");
  std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
  // A drive prefix or ".." can never survive as a basename, but strip ":" too
  // so no path-like token leaks into the log.
  for (char& c : name) {
    if (c == '\r' || c == '\n' || c == '\t' || c == ':') c = '_';
  }
  if (name.empty()) name = "(brak nazwy)";
  return name;
}

std::string logTimestamp() {
  std::time_t t = std::time(nullptr);
  std::tm tmv{};
#if defined(_WIN32)
  localtime_s(&tmv, &t);
#else
  localtime_r(&t, &tmv);
#endif
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
                tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  return buf;
}

namespace {
std::string cleanMessage(const std::string& message) {
  std::string out;
  out.reserve(message.size());
  for (char c : message) {
    if (c == '\r' || c == '\n' || c == '\t') out += ' ';
    else if (static_cast<unsigned char>(c) < 0x20) out += ' ';
    else out += c;
    if (out.size() >= 600) break;
  }
  return out;
}
} // namespace

bool LauncherLog::log(const std::string& category, const std::string& message) {
  if (path_.empty()) return false;
  std::error_code ec;
  const std::filesystem::path p = std::filesystem::u8path(path_);
  if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path(), ec);

  std::string content;
  {
    std::ifstream in(p, std::ios::binary);
    if (in) {
      std::ostringstream ss;
      ss << in.rdbuf();
      content = ss.str();
    }
  }
  std::string line = logTimestamp() + " " + cleanMessage(category) + ": " +
                     cleanMessage(message) + "\n";
  content += line;
  while (content.size() > maxBytes_) {
    // Drop the oldest complete lines until the file fits again.
    const size_t nl = content.find('\n');
    if (nl == std::string::npos) {
      content = content.substr(content.size() - maxBytes_);
      break;
    }
    content.erase(0, nl + 1);
  }
  return writeFileAtomic(path_, content);
}

bool LauncherLog::trim() {
  if (path_.empty()) return false;
  std::ifstream in(std::filesystem::u8path(path_), std::ios::binary);
  if (!in) return true;
  std::string content;
  {
    std::ostringstream ss;
    ss << in.rdbuf();
    content = ss.str();
  }
  if (content.size() <= maxBytes_) return true;
  size_t cut = content.size() - maxBytes_;
  while (cut < content.size() && content[cut] != '\n') ++cut;
  if (cut < content.size()) ++cut;
  if (cut > content.size()) cut = content.size();
  return writeFileAtomic(path_, content.substr(cut));
}

} // namespace bravo
