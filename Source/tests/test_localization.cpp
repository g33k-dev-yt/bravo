// Launcher localization (B12): one table drives both languages. The two
// language structs are built from ui_strings.inc, so this test walks the same
// single source instead of maintaining field lists by hand.
#include "localization.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {
// Every conversion specifier in a printf-style string, in order (%d, %s, ...).
std::string placeholders(const char* s) {
  std::string out;
  for (const char* p = s; *p; ++p) {
    if (*p == '%' && p[1]) {
      out += p[1];
      ++p;
    }
  }
  return out;
}
bool asciiOnly(const char* s) {
  for (const char* p = s; *p; ++p) {
    const unsigned char c = static_cast<unsigned char>(*p);
    if (c < 32 || c >= 127) return false;
  }
  return true;
}
} // namespace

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
  assert(&pl == &uiStrings(Language::Polish));

  // Walk the single table: every field exists in both languages, is non-empty,
  // is printable ASCII (the 3x5 font) and has the same printf placeholders.
  struct Field {
    const char* name;
    const char* en;
    const char* pl;
  };
  const Field fields[] = {
#define X(name, enText, plText) {#name, enText, plText},
#include "ui_strings.inc"
#undef X
  };
  const int count = static_cast<int>(sizeof(fields) / sizeof(fields[0]));
  assert(count >= 50); // the whole launcher UI, not a hand-picked subset
  int differing = 0;
  for (const Field& f : fields) {
    assert(f.name && *f.name);
    assert(f.en && *f.en);
    assert(f.pl && *f.pl);
    assert(asciiOnly(f.en));
    assert(asciiOnly(f.pl));
    assert(placeholders(f.en) == placeholders(f.pl));
    if (std::strcmp(f.en, f.pl) != 0) ++differing;
  }
  assert(differing > 30); // Polish is a real translation, not a copy

  // Spot checks the UI depends on.
  assert(std::strcmp(en.play, pl.play) != 0);
  assert(std::strstr(en.play, "PLAY") != nullptr);
  assert(std::strstr(pl.play, "GRAJ") != nullptr);
  assert(std::strstr(en.hintsWide, "/") != nullptr);
  assert(std::strstr(pl.hintsWide, "SZUKAJ") != nullptr);
  assert(std::strstr(en.hints, "/") == nullptr);
  assert(std::strstr(pl.hints, "SZUKAJ") == nullptr);
  assert(std::strstr(en.countGames, "%d") != nullptr);
  assert(std::strstr(en.countShelf, "%d") != nullptr);
  assert(std::strstr(pl.countShelf, "%d") != nullptr);
  assert(std::strstr(en.deleteConfirm, "%s") != nullptr);
  assert(std::strstr(pl.deleteConfirm, "%s") != nullptr);
  assert(std::strstr(en.addedTo, "%s") != nullptr);
  assert(std::strstr(pl.removedFrom, "%s") != nullptr);
  assert(std::strstr(pl.timesPlayed, "%d") != nullptr);
  assert(std::strstr(en.footerCount, "%s") != nullptr);
  assert(std::strstr(pl.footerCount, "%s") != nullptr);
  assert(std::strstr(en.timeLabel, "TIME") != nullptr);
  assert(std::strstr(pl.timeLabel, "CZAS") != nullptr);

  // B10: the empty-library help carries the real folder path in both languages.
  {
    const std::string folder = "C:\\Games\\Bravo\\games";
    const auto enLines = emptyLibraryLines(Language::English, folder);
    const auto plLines = emptyLibraryLines(Language::Polish, folder);
    assert(enLines.size() == 4 && plLines.size() == 4);
    assert(enLines[3] == folder && plLines[3] == folder);
    assert(enLines[2].find("LOOKS IN") != std::string::npos);
    assert(plLines[2].find("SZUKA") != std::string::npos);
    assert(enLines[0] != plLines[0]);
  }

  std::cout << "localization_test: PASS (" << count << " fields, " << differing
            << " translated)\n";
  return 0;
}
