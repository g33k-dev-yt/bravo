# 02 — Specyfikacja Bravo Virtual Console

**Wersja:** propozycja API 1 / Bravo v0.1  
**Status:** robocza; zmiany specyfikacji muszą być odzwierciedlone w runtime’ie, BravoGE i testach.

## 1. Zasada

Bravo jest runtime’em własnej wirtualnej konsoli. Gra `.brv` korzysta tylko ze specyfikowanego API; nie otrzymuje dostępu do dowolnych plików, sieci, procesów ani powłoki systemowej.

## 2. Parametry wirtualnego ekranu

- szerokość: 160 pikseli;
- wysokość: 120 pikseli;
- kolory: indeksy 0–15 z palety gry;
- współrzędne: początek w lewym górnym rogu; dodatnie X w prawo, dodatnie Y w dół;
- renderowanie: sprite’y skalowane bez rozmywania; obraz mieści się w oknie z zachowaniem proporcji;
- rysowanie poza ekranem jest przycinane.

Wartości są stałe dla pierwszej wersji API. Zmiana rozdzielczości w późniejszej wersji wymaga wersjonowania lub kompatybilnego rozszerzenia.

## 3. Cykl gry

- `init()` — opcjonalne; wywołane raz przed rozpoczęciem gry.
- `update(dt)` — wymagane; logika gry aktualizowana ze stałym krokiem, docelowo 60 razy na sekundę.
- `draw()` — wymagane; rysuje bieżącą klatkę.
- `shutdown()` — opcjonalne; wywołane przy kontrolowanym zamykaniu.

`dt` oznacza sekundy od jednej aktualizacji do następnej; przy stałym kroku docelowo wynosi `1 / 60`. Renderowanie może odbywać się inną częstotliwością. Bravo ogranicza liczbę aktualizacji nadrabianych po dużym spowolnieniu.

Na początku każdej klatki Bravo czyści stan transformacji kamery do wartości domyślnej. Wyczyść ekran jawnie przez `clear()`.

## 4. Wirtualne przyciski

Nazwy: `up`, `down`, `left`, `right`, `a`, `b`, `start`, `select`.

| Funkcja | Znaczenie |
|---|---|
| `button(name)` | przycisk jest wciśnięty |
| `button_pressed(name)` | przycisk został wciśnięty w bieżącym kroku symulacji |
| `button_released(name)` | przycisk został zwolniony w bieżącym kroku symulacji |

Domyślne mapowanie klawiatury w Bravo na Windowsie powinno być widoczne w ustawieniach lub pomocy. R36S ma mapować fizyczne przyciski na tę samą wirtualną listę. Mapowanie fizycznych przycisków nie zmienia API gry.

Nieznana nazwa przycisku powinna dać błąd EasyScript, a nie cicho zwracać losowy stan.

## 5. API graficzne EasyScript

Kolor jest indeksem palety `0..15`. Nieprawidłowa wartość zgłasza błąd API.

| Funkcja | Opis |
|---|---|
| `clear(color)` | wypełnia całe płótno |
| `pixel(x, y, color)` | rysuje piksel |
| `rect(x, y, w, h, color)` | rysuje wypełniony prostokąt |
| `outline(x, y, w, h, color)` | rysuje obrys prostokąta |
| `line(x1, y1, x2, y2, color)` | rysuje linię |
| `text(x, y, value, color)` | rysuje tekst w wbudowanym kroju pikselowym |
| `sprite(id, x, y, flip_x, flip_y)` | rysuje nazwany sprite; argumenty odbicia są opcjonalne |
| `map_draw(id, x, y)` | rysuje nazwaną mapę |
| `camera(x, y)` | ustawia przesunięcie widoku używane przez sprite’y, mapy i geometrię |

Kolejność rysowania jest kolejnością wywołań. Przezroczysty kolor sprite’a wynika z metadanych zasobu; domyślnie jest to indeks 0. `clear()` zawsze wypełnia ekran podanym kolorem.

Pozycje sprite’ów i map podlegają przesunięciu kamery. Implementacja kamery musi być spójna na wszystkich platformach.

## 6. Pozostałe planowane API

Do dodania i przetestowania w kolejnych etapach:
- `play(sound_id)` — odtworzenie efektu dźwiękowego;
- `stop_audio()` — zatrzymanie dźwięku;
- `random(min, max)` / `random_seed(seed)` — kontrolowana losowość;
- `save_get(key, default_value)` i `save_set(key, value)` — ograniczone zapisy gry;
- `log(value)` — komunikat deweloperski widoczny w podglądzie.

Nie implementować tych funkcji po cichu inaczej, niż opisuje ich zaakceptowana specyfikacja. W pierwszym prototypie nie muszą jeszcze działać wszystkie pozycje tej listy.

## 7. Zasady wykonania i bezpieczeństwo

- EasyScript nie może uruchamiać poleceń systemu operacyjnego.
- Gra ma dostęp wyłącznie do własnych zasobów z `.brv` oraz do kontrolowanego API Bravo.
- Zapisy gry trafiają do katalogu danych Bravo, poza archiwum `.brv`.
- Pętle i funkcje gry podlegają limitowi instrukcji lub innemu sprawdzonemu zabezpieczeniu.
- Błędy wskazują plik, wiersz i kolumnę, jeśli parser może je ustalić.

Wstępne limity archiwum i zasobów opisuje `docs/04_FORMAT_GRY_BRV.md`; wymagają pomiarów i aktualizacji po testach.
