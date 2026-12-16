#pragma once
#include <cstddef>
#include <string>

namespace bravo {

// B19: launcher log. One small text file (bravo_data/bravo.log) with the
// important events: library scan, skipped/broken packages, game launches,
// exit codes. It is capped at kLauncherLogMaxBytes (32 KiB) - when the cap is
// reached the oldest complete lines are dropped, so it never grows without
// bound. Never store full paths or other personal data: use logSafeName().
inline constexpr size_t kLauncherLogMaxBytes = 32 * 1024;

// Basename of a UTF-8 path with any directory component stripped. This is what
// gets written to the log, never the user's home directory.
std::string logSafeName(const std::string& path);

// Local time "YYYY-MM-DD HH:MM:SS".
std::string logTimestamp();

class LauncherLog {
public:
  explicit LauncherLog(std::string path = {}, size_t maxBytes = kLauncherLogMaxBytes)
      : path_(std::move(path)), maxBytes_(maxBytes) {}
  void setPath(std::string path) { path_ = std::move(path); }
  const std::string& path() const { return path_; }
  size_t maxBytes() const { return maxBytes_; }

  // Appends "timestamp category: message\n" and trims the file to maxBytes.
  // Newlines in the message are folded to spaces. False on IO failure.
  bool log(const std::string& category, const std::string& message);

  // Rewrites the file so it holds at most maxBytes bytes of complete lines.
  bool trim();

private:
  std::string path_;
  size_t maxBytes_;
};

} // namespace bravo
