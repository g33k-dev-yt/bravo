# 01 — Wymagania projektu (Runtime Bravo)

**Status:** projekt roboczy v0.1  
**Zakres:** runtime / emulator Bravo oraz wykonywanie EasyScript.  
**Priorytety:** P0 = wymagane do pierwszego działającego wydania, P1 = następne ulepszenia, P2 = przyszłość.

## Wymagania funkcjonalne

### Runtime Bravo

- **BR-F-001 / P0:** uruchamia poprawnie zbudowany pakiet `.brv`.
- **BR-F-002 / P0:** sprawdza manifest, format i wersję API przed startem gry.
- **BR-F-003 / P0:** wyświetla ekran logiczny 160 × 120 z prawidłowym skalowaniem.
- **BR-F-004 / P0:** obsługuje wejściowe przyciski wirtualnej konsoli.
- **BR-F-005 / P0:** raportuje błąd skryptu z nazwą pliku, wierszem i kolumną, jeśli są dostępne.
- **BR-F-006 / P0:** ogranicza wykonywanie EasyScript i nie udostępnia mu dowolnego dostępu do systemu.
- **BR-F-007 / P1:** obsługuje efekty dźwiękowe, zapisy i port na zakwalifikowany system R36S.

### EasyScript (kompilator i VM w Bravo)

- **ES-F-001 / P0:** obsługuje globalne zmienne, funkcje, warunki, pętle, wyrażenia i wywołania API Bravo.
- **ES-F-002 / P0:** uruchamia `init()`, `update(dt)` i `draw()` zgodnie z dokumentacją.
- **ES-F-003 / P0:** pokazuje błędy składni i błędy uruchomienia w czytelnej formie.
- **ES-F-004 / P1:** obsługuje wygodne listy, operacje na zasobach i dodatkowe narzędzia języka.

## Wymagania niefunkcjonalne

- **NF-001:** projekt rozwijany najpierw na Windowsie.
- **NF-002:** zachowanie gry wynika ze wspólnej specyfikacji, a nie z systemu gospodarza.
- **NF-003:** runtime nie powinien wykonywać niepotrzebnej pracy ani alokacji w każdej klatce.
- **NF-004:** docelowe 60 aktualizacji na sekundę jest celem pomiarowym, nie gwarancją bez testu sprzętu.
- **NF-005:** błędny pakiet nie może powodować zapisu poza katalogami Bravo.
- **NF-006:** kod i dokumentacja muszą odróżniać funkcje działające od planowanych.
- **NF-007:** projekt musi mieć testy dla parsera, VM i walidacji manifestu/pakietu.

## Kryteria pierwszego prototypu

Prototyp można uznać za działający, gdy:
1. Bravo uruchamia się w Windowsie.
2. Wyświetla okno z wirtualnym ekranem.
3. Potrafi narysować piksel lub prostokąt.
4. Potrafi wykonać prosty skrypt EasyScript i odczytać przycisk.
5. Pokazuje czytelny błąd, gdy skrypt jest nieprawidłowy.
6. Testy parsera i VM można uruchomić z projektu.

Obsługa pełnego pakietu `.brv`, dźwięk, zapisy i port na R36S mogą być późniejszymi etapami.
