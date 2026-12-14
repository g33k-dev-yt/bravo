#pragma once
#include <string>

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

// All text drawn by the launcher. Kept ASCII: the 3x5 font has no diacritics,
// so Polish strings are written without them (same as the previous UI).
struct UiStrings {
  const char* tagline;
  const char* libraryAll;
  const char* libraryRecent;
  const char* categoryAll;
  const char* categoryRecent;
  const char* categoryShortAll;
  const char* categoryShortRecent;
  const char* search;
  const char* games;
  const char* platform;
  const char* countGames;   // printf: one int
  const char* countShelf;   // printf: members, visible (shelf view)
  const char* emptyRecent1;
  const char* emptyRecent2;
  const char* emptyLibrary1;
  const char* emptyLibrary2;
  const char* format;
  const char* api;
  const char* screen;
  const char* file;
  const char* played;
  const char* last;
  const char* timeLabel;    // total playtime
  const char* screenValue;
  const char* play;
  const char* timesPlayed;  // printf: one int
  const char* neverPlayed;
  const char* hints;
  const char* hintsWide;    // desktop: adds the "/" search key
  const char* footerCount;  // printf: games, recent
  const char* aboutRuntime;
  const char* aboutStudio;
  const char* addGames1;
  const char* addGames2;
  const char* languageLabel;
  // Custom collections (user-made shelves in the sidebar).
  const char* collections;      // sidebar section heading
  const char* collectionPrefix; // grid label before the shelf name
  const char* noCollections;    // sidebar hint when there are none
  const char* newCollection;    // row label that starts the create flow
  const char* collectionHint;   // how to manage members
  const char* emptyCollection;   // shelf with no members yet
  const char* deleteConfirm;    // printf: name
  const char* deleteTitle;      // dialog title strip
  const char* addedTo;          // printf: name
  const char* removedFrom;      // printf: name
  const char* nameTaken;
  const char* nameEmpty;        // "TYPE A NAME FIRST"
  const char* collectionFull;   // shelf limit reached
  const char* saved;            // generic "saved" toast
  const char* needCollection;   // "open a collection first"
  const char* renameTitle;      // dialog title
  const char* dialogHints;      // "ENTER = OK   ESC = CANCEL"
  const char* deleteHints;      // "ENTER = DELETE   ESC = CANCEL"
};

const UiStrings& uiStrings(Language lang);

} // namespace bravo
