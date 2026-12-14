# 04 — Format gry `.brv`

**Wersja proponowana:** format 1  
**Status:** projekt roboczy; limity i szczegóły zależą od wybranej biblioteki ZIP.

## 1. Kontener

`.brv` to archiwum ZIP z innym rozszerzeniem. Nie zawiera plików wykonywalnych dla Windowsa ani Linuksa. Bravo odczytuje pliki pakietu, weryfikuje je i uruchamia skrypt EasyScript.

Proponowana struktura:

```text
manifest.json
src/main.es
assets/palette.json
assets/sprites.png
assets/sprites.json
assets/maps/
assets/audio/
```

Puste katalogi nie są wymagane. Pakiet ZIP nie powinien mieć dodatkowego katalogu nadrzędnego.

## 2. Manifest

Przykładowy manifest JSON:

```json
{
  "format_version": 1,
  "api_version": 1,
  "id": "example.tiny-garden",
  "title": "Tiny Garden",
  "entry": "src/main.es",
  "screen": {
    "width": 160,
    "height": 120
  },
  "palette": "assets/palette.json"
}
```

Reguły:
- manifest jest wymagany i kodowany jako UTF-8;
- `format_version` określa format kontenera;
- `api_version` określa oczekiwane API Bravo;
- `id` jest stabilnym identyfikatorem używanym do nazw zapisów;
- `title` jest nazwą widoczną dla gracza;
- `entry` wskazuje plik EasyScript;
- dla API 1 ekran ma rozmiar 160 × 120;
- ścieżki w manifeście są względne wobec katalogu głównego archiwum.

Brak wymaganego pola, nieobsługiwana wersja lub błędna ścieżka powinny dawać czytelny błąd i zatrzymać ładowanie.

## 3. Zasoby

### Paleta
`assets/palette.json` zawiera 16 kolorów w określonym, wersjonowanym formacie. Wartości wybiera i zapisuje BravoGE. Nieprawidłowa liczba kolorów lub zły zapis koloru powoduje błąd walidacji.

### Sprite’y
`assets/sprites.png` zawiera arkusz sprite’ów, a `assets/sprites.json` przypisuje czytelne nazwy do prostokątów w arkuszu.

Przykładowy kształt metadanych:

```json
{
  "sheet": "assets/sprites.png",
  "transparent_index": 0,
  "sprites": {
    "hero": {
      "x": 0,
      "y": 0,
      "w": 8,
      "h": 8
    }
  }
}
```

Dokładne wymagania PNG, indeksowania kolorów i metadanych trzeba ustalić w implementacji importerów.

### Mapy
Każda mapa przechowuje nazwę, rozmiar w kafelkach i komórki wskazujące sprite’y lub kafelki. Wstępny rozmiar kafelka: 8 × 8 pikseli. BravoGE i Bravo muszą interpretować mapę identycznie.

### Dźwięk
Pierwszy importer może obsługiwać WAV. Dokładne częstotliwości próbkowania, liczba kanałów i format próbek należy wybrać przed implementacją odtwarzacza.

## 4. Walidacja i bezpieczeństwo

- Nie wypakowywać plików do dowolnej ścieżki wybranej przez pakiet.
- Odrzucać ścieżki absolutne, `..`, niebezpieczne separatory i duplikaty nazw po normalizacji.
- Odrzucać wpisy ZIP będące linkami lub odwołaniami do zewnętrznych zasobów.
- Ograniczać liczbę plików, rozmiar pojedynczego zasobu i łączny rozmiar danych po rozpakowaniu.
- Sprawdzać poprawność CRC, manifestu, obrazów, dźwięku i skryptu.
- Nigdy nie wykonywać plików binarnych z pakietu.

Wstępne limity robocze do testowania: 64 MiB dla archiwum, 128 MiB łącznie po rozpakowaniu i 32 MiB na pojedynczy plik. Nie są obietnicą wydajności; dostosować je testami, szczególnie na R36S.

## 5. Zapisy gracza

Zapisy są przechowywane poza `.brv`, w kontrolowanym katalogu danych Bravo, według identyfikatora gry. Eksport i ponowna instalacja gry nie powinny niechcący nadpisywać danych zapisu. Gra korzysta z dedykowanego API Bravo, nie z dowolnego dostępu do plików.

## 6. Zgodność

- Nowa wersja formatu musi mieć zdefiniowane zachowanie dla starszych plików.
- Nieznana wersja formatu lub API musi być odrzucona z jasnym komunikatem.
- Format ma być odczytywany tak samo na Windowsie i Linuksie.
- W pakiecie przechowujemy źródłowy EasyScript; bytecode może być utworzony podczas ładowania.
- Przykładowy `.brv` powinien być testem integracyjnym dla BravoGE i Bravo.
