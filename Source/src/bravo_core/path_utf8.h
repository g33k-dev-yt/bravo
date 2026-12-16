#pragma once
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace bravo {

// B37/B38: file names on disk are UTF-8 strings inside Bravo (manifest ids,
// launcher state, recent lists), while std::filesystem on Windows uses wide
// paths. These two helpers are the only place the conversion happens.
std::filesystem::path pathFromUtf8(const std::string& utf8);
std::string pathToUtf8(const std::filesystem::path& p);

// The launcher font (3x5) only knows ASCII: fold Polish letters (a with
// ogonek -> A, l with stroke -> L, ...) and replace unknown bytes with '?'.
// Also strips control characters so a hostile manifest cannot break the UI.
std::string asciiFold(const std::string& utf8);

// B37: shorten an over-long display name to at most maxChars characters.
std::string truncateForDisplay(const std::string& s, size_t maxChars);

// B38: FAT32 treats "Game.brv" and "game.brv" as the same file; on a
// case-sensitive disk both can exist and would fight over saves/collections.
// Returns one warning line per group of names that differ only by case.
std::vector<std::string> findCaseCollisions(const std::vector<std::string>& names);

} // namespace bravo
