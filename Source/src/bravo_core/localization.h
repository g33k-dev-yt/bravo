#pragma once
#include <string>
#include <vector>

namespace bravo {

// Launcher UI languages. English is the default (see docs/01_WYMAGANIA.md:
// the runtime is a product, so the UI must be understandable without Polish).
enum class Language { English = 0, Polish = 1 };

// Unknown/empty codes fall back to English instead of failing: a hand-edited
// launcher_state.json must never lock the user out of the UI.
Language languageFromCode(const std::string& code);
const char* languageCode(Language lang);  // "en" / "pl"
const char* languageName(Language lang);  // "ENGLISH" / "POLSKI"
Language nextLanguage(Language lang);     // cycles for the L key / Y button

// All text drawn by the launcher. One table (ui_strings.inc) defines every
// field together with its English and Polish text, so the two languages can
// never drift apart. Kept ASCII: the 3x5 font has no diacritics.
//
// Placeholder notes: countGames = one int; countShelf = members, visible;
// timesPlayed = one int; footerCount = games (%d), playtime (%s);
// deleteConfirm / addedTo / removedFrom = %s name; gameCrashed = %d code.
struct UiStrings {
#define X(name, en, pl) const char* name;
#include "ui_strings.inc"
#undef X
};

const UiStrings& uiStrings(Language lang);

// B10: the lines shown in the empty library, including the real games folder
// the runtime scanned. Order: headline, hint, "Bravo looks in:", folder path.
std::vector<std::string> emptyLibraryLines(Language lang, const std::string& folder);

} // namespace bravo
