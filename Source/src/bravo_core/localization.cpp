#include "localization.h"
#include <cctype>

namespace bravo {
namespace {

// Both tables are generated from ui_strings.inc in the same field order.
const UiStrings kEnglish{
#define X(name, en, pl) en,
#include "ui_strings.inc"
#undef X
};

const UiStrings kPolish{
#define X(name, en, pl) pl,
#include "ui_strings.inc"
#undef X
};

} // namespace

Language languageFromCode(const std::string& code) {
  std::string lower;
  for (char c : code) lower += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  if (lower == "pl" || lower == "pol" || lower == "polski") return Language::Polish;
  return Language::English; // "en", unknown codes and empty input
}

const char* languageCode(Language lang) {
  return lang == Language::Polish ? "pl" : "en";
}

const char* languageName(Language lang) {
  return lang == Language::Polish ? "POLSKI" : "ENGLISH";
}

Language nextLanguage(Language lang) {
  return lang == Language::English ? Language::Polish : Language::English;
}

const UiStrings& uiStrings(Language lang) {
  return lang == Language::Polish ? kPolish : kEnglish;
}

std::vector<std::string> emptyLibraryLines(Language lang, const std::string& folder) {
  const UiStrings& t = uiStrings(lang);
  return {t.emptyLibrary1, t.emptyLibrary2, t.emptyLibraryWhere, folder};
}

} // namespace bravo
