// .brv import (double-click association on Windows, --import on R36S):
// validates the package, copies it into the library, keeps an identical copy
// untouched, replaces a changed package and rejects broken files cleanly.
#include "game_library.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

static std::string readAll(const fs::path& p) {
  std::ifstream f(p, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

int main() {
  const fs::path root = fs::temp_directory_path() / "bravo_import_test";
  std::error_code ec;
  fs::remove_all(root, ec);
  fs::create_directories(root / "src" / "sub" / "deeper");
  fs::create_directories(root / "lib");

  const fs::path src = fs::path(BRAVO_SOURCE_DIR) / "games" / "simple_chess.brv";
  assert(fs::exists(src));

  // valid package in a nested folder is imported under its own file name
  const fs::path nested = root / "src" / "sub" / "deeper" / "Simple Chess (copy).brv";
  fs::copy_file(src, nested);
  std::string out, err;
  assert(bravo::importBrvFileTo(nested.string(), (root / "lib").string(), out, err));
  assert(err.empty());
  assert(fs::exists(fs::path(out)));
  assert(fs::path(out).filename() == nested.filename());
  assert(readAll(out) == readAll(src));

  // importing the same file again is a no-op success
  std::string out2, err2;
  assert(bravo::importBrvFileTo(nested.string(), (root / "lib").string(), out2, err2));
  assert(out2 == out);
  assert(!fs::exists(root / "lib" / (nested.filename().string() + ".import")));

  // a different package with the same name replaces the old copy
  fs::path other = root / "other" / "Simple Chess (copy).brv";
  fs::create_directories(other.parent_path());
  fs::copy_file(fs::path(BRAVO_SOURCE_DIR) / "games" / "tiny_garden.brv", other);
  std::string out3, err3;
  assert(bravo::importBrvFileTo(other.string(), (root / "lib").string(), out3, err3));
  assert(readAll(out3) == readAll(other));

  // broken / non-brv / missing files fail with a message and leave the library alone
  std::string bad = (root / "lib" / "broken.brv").string();
  { std::ofstream f(bad); f << "not a zip"; }
  std::string o4, e4;
  const int before = static_cast<int>(fs::file_size(root / "lib" / "Simple Chess (copy).brv", ec));
  assert(!bravo::importBrvFileTo(bad, (root / "lib").string(), o4, e4));
  assert(!e4.empty());
  assert(static_cast<int>(fs::file_size(out, ec)) == before);
  std::string e5;
  assert(!bravo::importBrvFileTo((root / "missing.brv").string(), (root / "lib").string(), o4, e5));
  assert(!e5.empty());
  std::string txt = (root / "readme.txt").string();
  { std::ofstream f(txt); f << "x"; }
  std::string e6;
  assert(!bravo::importBrvFileTo(txt, (root / "lib").string(), o4, e6));
  assert(!e6.empty());

  // importGamesFolder + userGamesFolder return writable paths
  assert(!bravo::importGamesFolder().empty());
  assert(!bravo::userGamesFolder().empty());

  fs::remove_all(root, ec);
  std::printf("import_test: OK\n");
  return 0;
}
