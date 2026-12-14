# 06 — Plan rozwoju (Runtime Bravo)

**Status:** orientacyjny plan v0.1 dla części emulatora / runtime’u Bravo. Kolejne etapy zaczynają się po sprawdzeniu kryteriów poprzedniego.

## Etap 0 — Uzgodnienie specyfikacji

- Przejrzeć wizję, wymagania, API, EasyScript i `.brv`.
- Wybrać minimalny przykładowy program gry.
- Zanotować decyzje nierozstrzygnięte.
- Nie dodawać funkcji do kodu AI bez sprawdzenia, czy są w specyfikacji.

**Gotowe, gdy:** przykładowy skrypt, API i pakiet mają jedną spójną, zatwierdzoną wersję dokumentacji.

## Etap 1 — Pusty runtime Windows

- Utworzyć CMake i strukturę modułów.
- Zbudować aplikację Bravo.
- Otworzyć okno SDL2.
- Wyświetlić jednokolorowe wirtualne płótno.

**Gotowe, gdy:** projekt buduje się zgodnie z instrukcją i poprawnie zamyka.

## Etap 2 — Grafika i wejście

- Płótno 160 × 120.
- Skalowanie bez rozmycia.
- Rysowanie koloru, piksela i prostokąta.
- Mapowanie klawiatury na wirtualne przyciski.

**Gotowe, gdy:** przykładowe testy rysowania i wejścia przechodzą.

## Etap 3 — EasyScript i VM

- Lexer, parser, diagnostyka.
- Prosty bytecode i VM.
- Callbacks `init`, `update` i `draw`.
- Minimalne API gry oraz limity wykonania.

**Gotowe, gdy:** Bravo uruchamia przykładowy skrypt, reaguje na wejście i bezpiecznie raportuje błędną składnię.

## Etap 4 — Pakiet gry `.brv`

- Wybrać bibliotekę ZIP.
- Zaimplementować manifest i walidację `.brv`.
- Wczytywać skrypt i podstawowe zasoby.
- Dodać testowe, poprawne i celowo błędne archiwa.

**Gotowe, gdy:** Bravo odrzuca uszkodzone i nieobsługiwane pakiety oraz uruchamia poprawny pakiet.

## Etap 5 — Dźwięk, zapisy i tryb deweloperski

- Dodać obsługę dźwięku (`play`, `stop_audio`) i izolowanego magazynu zapisów (`save_get`, `save_set`).
- Dodać tryb uruchamiania projektu deweloperskiego oraz komunikaty diagnostyczne (do współpracy z BravoGE).

**Gotowe, gdy:** zapisy działają w katalogu danych Bravo poza `.brv`, dźwięk odtwarza się poprawnie, a runtime potrafi uruchamiać projekty w trybie deweloperskim.

## Etap 6 — Port na R36S

- Zanotować dokładny model, system, wersję i architekturę konsoli.
- Zbudować Bravo dla zgodnego Linuksa i ARM.
- Sprawdzić ekran, sterowanie, dźwięk, ścieżkę zapisów i sposób uruchomienia.
- Profilować grę przykładową i poprawić wąskie gardła.

**Gotowe, gdy:** określona konfiguracja R36S przechodzi spisany zestaw testów. Nie oznacza to automatycznej obsługi każdej konfiguracji R36S.

## Zasada zakończenia etapu

Etap nie jest ukończony tylko dlatego, że AI wygenerowało pliki. Musi się zbudować, przejść określone testy i mieć zaktualizowaną dokumentację. Każda poprawka powinna mówić, co rzeczywiście uruchomiono.
