# Bravo — plan runtime’u / emulatora

**Wersja:** 0.1 — projekt roboczy  
**Specyfikacja szczegółowa:** `docs/02_SPECYFIKACJA_BRAVO.md`  
**Architektura:** `docs/05_ARCHITEKTURA.md`

## 1. Cel

Bravo uruchamia gry stworzone dla własnej, prostej wirtualnej konsoli. Gra jest pakietem `.brv`; Bravo wczytuje jego manifest, EasyScript i zasoby, a następnie uruchamia program w kontrolowanym środowisku.

Słowo „emulator” oznacza tu program odtwarzający zachowanie **Bravo Virtual Console**. Nie chodzi o emulowanie istniejącej konsoli ani jej gier.

Docelowa korzyść: użytkownik tworzy grę w BravoGE, a ten sam pakiet `.brv` może uruchomić kompatybilna wersja Bravo na Windowsie i — po przygotowaniu oraz sprawdzeniu portu — R36S.

## 2. Cele

1. Uruchamiać gry oparte na wspólnej, wersjonowanej specyfikacji.
2. Zachowywać możliwie takie samo zachowanie gry na różnych systemach.
3. Działać płynnie na słabszym sprzęcie, w tym na kwalifikowanym egzemplarzu R36S.
4. Zapewnić proste uruchamianie, czytelne komunikaty błędów i bezpieczne zapisy.
5. Udostępniać BravoGE ten sam runtime, którego używa samodzielna wersja Bravo.

## 3. Poza zakresem pierwszej wersji

- Emulowanie Game Boya, NES-a, PICO-8 lub innej istniejącej konsoli.
- Uruchamianie dowolnych plików `.exe` wewnątrz gier `.brv`.
- Dostęp EasyScript do powłoki systemowej, sieci i dowolnych plików użytkownika.
- Gwarancja działania na każdym wariancie systemu i firmware R36S.
- JIT lub kompilacja gry do kodu natywnego.

## 4. Zakładany przebieg uruchomienia

1. Użytkownik otwiera plik `.brv` albo wybiera go w BravoGE.
2. Bravo sprawdza strukturę archiwum, manifest, wersję formatu i limity zasobów.
3. Bravo wczytuje skrypt wejściowy oraz zasoby.
4. EasyScript jest sprawdzany i kompilowany do wewnętrznego bytecode’u.
5. Bravo inicjalizuje ekran, sterowanie, dźwięk i magazyn zapisów.
6. Runtime wywołuje `init()`, potem cyklicznie `update(dt)` i `draw()`.
7. Po wyjściu zamyka grę i zwalnia zasoby.

Szczegóły cyklu gry oraz API znajdują się w `docs/02_SPECYFIKACJA_BRAVO.md`.

## 5. Warstwy programu

### Pakiet i walidacja
Otwiera `.brv`, waliduje manifest oraz ścieżki. Pakiet nie może nadpisywać plików systemowych ani wymuszać zapisu poza katalogiem danych Bravo.

### EasyScript i VM
Lexer, parser i kompilator zamieniają `.es` na wewnętrzny bytecode. VM uruchamia go z limitami wykonania. Kod gry nie wykonuje bezpośrednio funkcji systemu operacyjnego.

### Usługi wirtualnej konsoli
Udostępniają ekran, rysowanie, przyciski, dźwięk, losowość i kontrolowane zapisy.

### Backend platformy
Obsługuje okno lub ekran, zdarzenia wejściowe, dźwięk i ścieżki zapisu danego systemu. Wstępne narzędzia: C++17, CMake i SDL2.

### Interfejs uruchamiania
Umożliwia uruchomienie gry, zatrzymanie jej i wyświetlenie błędów. BravoGE powinno korzystać z tego samego rdzenia Bravo, a nie z odmiennego, „podobnego” podglądu.

## 6. Obraz, symulacja i sterowanie

Wstępne parametry v0.1:

- logiczny ekran: **160 × 120 pikseli**;
- paleta: **16 kolorów** zdefiniowanych w projekcie gry;
- skala obrazu: bez rozmywania pikseli; preferowane całkowite powiększenie i letterboxing;
- logika gry: stały krok symulacji, docelowo 60 aktualizacji na sekundę;
- renderowanie: oddzielone od kroku symulacji;
- sterowanie: wirtualne przyciski `up`, `down`, `left`, `right`, `a`, `b`, `start`, `select`.

Parametry są decyzjami projektowymi v0.1, które należy potwierdzić prototypem i testami sprzętowymi. Pełne API znajduje się w `docs/02_SPECYFIKACJA_BRAVO.md`.

## 7. Wydajność i bezpieczeństwo

- Nie alokować niepotrzebnej pamięci w każdej klatce.
- Używać framebufferu o stałych wymiarach logicznych i skalować go do okna lub ekranu.
- Ograniczać maksymalną liczbę zaległych aktualizacji po spowolnieniu programu.
- Chronić runtime przed zbyt dużymi pakietami, błędnymi ścieżkami i nieskończonymi pętlami EasyScript.
- Limity plików i instrukcji w dokumentacji są wartościami początkowymi; należy je zweryfikować testami.
- Wydajność deklarować na podstawie pomiarów, nie założeń.

## 8. Platformy

**Pierwszy prototyp:** Windows 10/11 x64.  
**Kolejne testy:** Linux desktop.  
**Cel sprzętowy:** R36S z ustalonym modelem i systemem.

R36S używa Linuksa, ale sposób uruchamiania programu, architektura binarna, dostępne biblioteki i konfiguracja wejścia zależą od zainstalowanego systemu. Przed portem należy zanotować system, wersję, architekturę i sposób startu własnych aplikacji.

## 9. Testy i kryteria ukończenia

- poprawne uruchomienie prawidłowej gry `.brv`;
- czytelne odrzucanie uszkodzonych pakietów i nieobsługiwanych wersji;
- testy VM, parsera, limitów i API;
- testy obrazu o stałych parametrach oraz skalowania;
- testy sterowania klawiaturą i kontrolerem;
- test zapisu, który nie wymaga bezpośredniego dostępu gry do plików systemowych;
- testy wydajności na docelowej konsoli przed deklarowaniem jej obsługi.

## 10. Etapy

1. Utworzyć projekt, kompilację i test uruchamiający pustą aplikację Bravo na Windowsie.
2. Wyświetlić wirtualny ekran 160 × 120 i odczytać przyciski.
3. Wykonać parser, VM i minimalne API EasyScript.
4. Wczytywać i walidować pakiet `.brv`.
5. Dodać dźwięk, zapisy i diagnostykę.
6. Podłączyć podgląd BravoGE do tego samego runtime’u.
7. Zweryfikować port na konkretnym systemie R36S.

## 11. Prompt AI

Prompt do implementacji runtime’u: `prompts/PROMPT_BRAVO.md`.  
Zasady wspólne i szablon zadania: `prompts/PROMPT_GLOWNY.md` oraz `prompts/SZABLON_ZADANIA.md`.
