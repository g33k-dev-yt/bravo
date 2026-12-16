#include "atomic_write.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <system_error>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace bravo {

bool writeFileAtomic(const std::string& path, const std::string& content,
                     std::string* errorOut) {
  namespace fs = std::filesystem;
  const std::string tmp = path + ".tmp";
  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f) {
      if (errorOut) *errorOut = "nie mozna zapisac pliku tymczasowego: " + tmp;
      return false;
    }
    f.write(content.data(), static_cast<std::streamsize>(content.size()));
    f.flush();
    if (!f) {
      if (errorOut) *errorOut = "blad zapisu: " + tmp;
      f.close();
      std::error_code ec;
      fs::remove(tmp, ec);
      return false;
    }
  }
#if defined(_WIN32)
  // Convert UTF-8 -> UTF-16 so non-ASCII paths work.
  auto toWide = [](const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), w.data(), n);
    return w;
  };
  const std::wstring wtmp = toWide(tmp), wpath = toWide(path);
  if (!MoveFileExW(wtmp.c_str(), wpath.c_str(),
                   MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
    if (errorOut) *errorOut = "nie mozna podmienic pliku: " + path;
    DeleteFileW(wtmp.c_str());
    return false;
  }
  return true;
#else
  // rename(2) atomically replaces an existing target on POSIX filesystems.
  if (std::rename(tmp.c_str(), path.c_str()) != 0) {
    std::error_code ec;
    fs::remove(tmp, ec);
    if (errorOut) *errorOut = "nie mozna podmienic pliku: " + path;
    return false;
  }
  return true;
#endif
}

} // namespace bravo
