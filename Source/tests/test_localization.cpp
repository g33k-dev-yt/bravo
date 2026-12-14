// Launcher localization: English is the default, codes fall back safely.
#include "localization.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>

int main() {
  using namespace bravo;

  // Code parsing: unknown or empty input must never break the UI.
  assert(languageFromCode("") == Language::English);
  assert(languageFromCode("en") == Language::English);
  assert(languageFromCode("EN") == Language::English);
  assert(languageFromCode("pl") == Language::Polish);
  assert(languageFromCode("PL") == Language::Polish);
  assert(languageFromCode("polski") == Language::Polish);
  assert(languageFromCode("klingon") == Language::English);

  assert(std::string(languageCode(Language::English)) == "en");
  assert(std::string(languageCode(Language::Polish)) == "pl");
  assert(nextLanguage(Language::English) == Language::Polish);
  assert(nextLanguage(Language::Polish) == Language::English);

  const UiStrings& en = uiStrings(Language::English);
  const UiStrings& pl = uiStrings(Language::Polish);
  assert(&en == &uiStrings(Language::English));

  // Every field is present: a missing string would render as blank UI.
  const char* enFields[] = {
      en.tagline, en.libraryAll, en.libraryRecent, en.categoryAll, en.categoryRecent,
      en.categoryShortAll, en.categoryShortRecent, en.search, en.games, en.platform,
      en.countGames, en.emptyRecent1, en.emptyRecent2, en.emptyLibrary1, en.emptyLibrary2,
      en.format, en.api, en.screen, en.file, en.played, en.last, en.timeLabel, en.screenValue,
      en.play, en.timesPlayed, en.neverPlayed, en.hints, en.hintsWide, en.footerCount,
      en.aboutRuntime,
      en.aboutStudio,
      en.addGames1, en.addGames2, en.languageLabel, en.collections, en.collectionPrefix,
      en.noCollections, en.newCollection, en.collectionHint, en.emptyCollection,
      en.deleteConfirm, en.deleteTitle, en.addedTo, en.removedFrom, en.nameTaken,
      en.nameEmpty, en.collectionFull, en.saved, en.needCollection, en.renameTitle,
      en.dialogHints, en.deleteHints, en.countShelf,
  };
  const char* plFields[] = {
      pl.tagline, pl.libraryAll, pl.libraryRecent, pl.categoryAll, pl.categoryRecent,
      pl.categoryShortAll, pl.categoryShortRecent, pl.search, pl.games, pl.platform,
      pl.countGames, pl.emptyRecent1, pl.emptyRecent2, pl.emptyLibrary1, pl.emptyLibrary2,
      pl.format, pl.api, pl.screen, pl.file, pl.played, pl.last, pl.timeLabel, pl.screenValue,
      pl.play, pl.timesPlayed, pl.neverPlayed, pl.hints, pl.hintsWide, pl.footerCount,
      pl.aboutRuntime,
      pl.aboutStudio,
      pl.addGames1, pl.addGames2, pl.languageLabel, pl.collections, pl.collectionPrefix,
      pl.noCollections, pl.newCollection, pl.collectionHint, pl.emptyCollection,
      pl.deleteConfirm, pl.deleteTitle, pl.addedTo, pl.removedFrom, pl.nameTaken,
      pl.nameEmpty, pl.collectionFull, pl.saved, pl.needCollection, pl.renameTitle,
      pl.dialogHints, pl.deleteHints, pl.countShelf,
  };
  for (const char* s : enFields) assert(s && *s);
  for (const char* s : plFields) assert(s && *s);

  // The desktop hint adds the search key; the compact one stays free of it.
  assert(std::strstr(en.hintsWide, "/") != nullptr);
  assert(std::strstr(pl.hintsWide, "SZUKAJ") != nullptr);
  assert(std::strstr(en.hints, "/") == nullptr);
  assert(std::strstr(pl.hints, "SZUKAJ") == nullptr);

  // The two tables must actually differ, and printf placeholders must survive.
  assert(std::strcmp(en.play, pl.play) != 0);
  assert(std::strstr(en.play, "PLAY") != nullptr);
  assert(std::strstr(pl.play, "GRAJ") != nullptr);
  assert(std::strstr(en.countGames, "%d") != nullptr);
  assert(std::strstr(en.countShelf, "%d") != nullptr);
  assert(std::strstr(pl.countShelf, "%d") != nullptr);
  assert(std::strstr(en.deleteConfirm, "%s") != nullptr);
  assert(std::strstr(pl.deleteConfirm, "%s") != nullptr);
  assert(std::strstr(en.addedTo, "%s") != nullptr);
  assert(std::strstr(pl.removedFrom, "%s") != nullptr);
  assert(std::strstr(pl.timesPlayed, "%d") != nullptr);
  // Footer: game count + formatted playtime (a string, so %s).
  assert(std::strstr(en.footerCount, "%d") != nullptr);
  assert(std::strstr(en.footerCount, "%s") != nullptr);
  assert(std::strstr(pl.footerCount, "%d") != nullptr);
  assert(std::strstr(pl.footerCount, "%s") != nullptr);
  assert(std::strstr(en.timeLabel, "TIME") != nullptr);
  assert(std::strstr(pl.timeLabel, "CZAS") != nullptr);

  // The font is ASCII-only: no byte outside printable ASCII may reach it.
  for (const char* s : plFields)
    for (const char* p = s; *p; ++p)
      assert(static_cast<unsigned char>(*p) >= 32 && static_cast<unsigned char>(*p) < 127);

  std::cout << "localization_test: PASS\n";
  return 0;
}
