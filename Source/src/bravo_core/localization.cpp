#include "localization.h"
#include <cctype>

namespace bravo {
namespace {

const UiStrings kEnglish{
    "A MORON BYTES GAME STUDIO PRODUCT",
    "LIBRARY / ALL GAMES",
    "LIBRARY / RECENT",
    "ALL GAMES",
    "RECENT",
    "ALL",
    "RECENT",
    "SEARCH...",
    "GAMES",
    "PLATFORM: BRAVO VIRTUAL CONSOLE",
    "GAMES: %d",
    "SHELF: %d / %d",
    "NO RECENT GAMES YET.",
    "PLAY SOMETHING AND IT LANDS HERE.",
    "NO GAMES IN THE \"GAMES\" FOLDER.",
    "DROP A .BRV IN AND PRESS R.",
    "FORMAT",
    "API",
    "SCREEN",
    "FILE",
    "PLAYED",
    "LAST",
    "TIME",
    "160 X 120",
    "ENTER / A = PLAY",
    "%d TIMES",
    "NEVER PLAYED",
    "ARROWS: SELECT   ENTER: PLAY   L: LANGUAGE   R: RESCAN   F11: FULLSCREEN   ESC: QUIT",
    "ARROWS: SELECT   ENTER: PLAY   /: SEARCH   L: LANGUAGE   R: RESCAN   ESC: QUIT",
    "GAMES: %d / TIME: %s",
    "VIRTUAL CONSOLE RUNTIME",
    "A MORON BYTES GAME STUDIO",
    "ADD GAMES (.BRV) TO THE",
    "\"GAMES\" FOLDER, THEN PRESS R.",
    "LANGUAGE",
    "COLLECTIONS",
    "COLLECTION: ",
    "NONE YET - PRESS N",
    "+ NEW COLLECTION",
    "ENTER: OPEN   C: ADD/REMOVE   X: RENAME   DEL: REMOVE",
    "THIS COLLECTION IS EMPTY - PRESS C ON A GAME TO ADD IT.",
    "DELETE \"%s\"?",
    "DELETE COLLECTION",
    "ADDED TO %s",
    "REMOVED FROM %s",
    "THAT NAME IS TAKEN",
    "TYPE A NAME FIRST",
    "COLLECTION LIMIT REACHED",
    "SAVED",
    "OPEN A COLLECTION FIRST",
    "RENAME COLLECTION",
    "ENTER = OK   ESC = CANCEL",
    "ENTER = DELETE   ESC = CANCEL",
};

const UiStrings kPolish{
    "A MORON BYTES GAME STUDIO PRODUCT",
    "BIBLIOTEKA / WSZYSTKIE GRY",
    "BIBLIOTEKA / OSTATNIO GRANE",
    "WSZYSTKIE GRY",
    "OSTATNIO GRANE",
    "WSZYSTKIE",
    "OSTATNIE",
    "SZUKAJ...",
    "GRY",
    "PLATFORMA: BRAVO VIRTUAL CONSOLE",
    "GRY: %d",
    "POLKA: %d / %d",
    "BRAK OSTATNICH GIER.",
    "ZAGRAJ W COS, ABY TU TRAFILO.",
    "BRAK GIER W FOLDERZE \"GAMES\".",
    "WGRAJ PLIK .BRV I NACISNIJ R.",
    "FORMAT",
    "API",
    "EKRAN",
    "PLIK",
    "GRANE",
    "OSTATNIO",
    "CZAS",
    "160 X 120",
    "ENTER / A = GRAJ",
    "%d RAZY",
    "JESZCZE NIGDY",
    "STRZALKI: WYBOR   ENTER: GRAJ   L: JEZYK   R: SKANUJ   F11: FULLSCREEN   ESC: WYJSCIE",
    "STRZALKI: WYBOR   ENTER: GRAJ   /: SZUKAJ   L: JEZYK   R: SKANUJ   ESC: WYJSCIE",
    "GRY: %d / CZAS: %s",
    "RUNTIME WIRTUALNEJ KONSOLI",
    "A MORON BYTES GAME STUDIO",
    "DODAJ GRY (.BRV) DO FOLDERU",
    "\"GAMES\" I NACISNIJ R.",
    "JEZYK",
    "KOLEKCJE",
    "KOLEKCJA: ",
    "BRAK - NACISNIJ N",
    "+ NOWA KOLEKCJA",
    "ENTER: OTWORZ   C: DODAJ/USUN   X: ZMIEN NAZWE   DEL: USUN",
    "TA KOLEKCJA JEST PUSTA - NACISNIJ C NA GRZE, BY JA DODAC.",
    "USUNAC \"%s\"?",
    "USUN KOLEKCJE",
    "DODANO DO %s",
    "USUNIETO Z %s",
    "TA NAZWA JEST ZAJETA",
    "NAJPIERW WPISZ NAZWE",
    "OSIAGNIETO LIMIT KOLEKCJI",
    "ZAPISANO",
    "NAJPIERW OTWORZ KOLEKCJE",
    "ZMIEN NAZWE KOLEKCJI",
    "ENTER = OK   ESC = ANULUJ",
    "ENTER = USUN   ESC = ANULUJ",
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

} // namespace bravo
