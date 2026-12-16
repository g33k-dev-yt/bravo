# Bravo

![Bravo logo](assets/branding/bravo_text_logo.png)

**Bravo — A Moron Bytes Game Studio Product** (studio: **Moron Bytes Game Studio**)

Runtime (emulator) własnej wirtualnej konsoli **Bravo Virtual Console**.
Bravo nie emuluje Game Boya, NES-a, PICO-8 ani żadnej innej istniejącej konsoli.

> Logo: wrzuć plik graficzny BRAVO do `assets/branding/bravo_text_logo.png`
> (katalog jest przygotowany; zob. `assets/branding/README.md`).

> **As of release 0.1.2-beta:** the current description (development mode
> `bravo <project>` / `--dev`, the `--check`, `--version`, `--shot` and
> `--format` tools, live `log()` lines, saves and the generated EasyScript
> docs in `docs/`) is in [README.md](../README.md) at the repository root.
> The stage notes below predate 0.1.0.

## Stan projektu

- **Etap 1 – szkielet:** C++17 + CMake + SDL2, `bravo_core` (ekran 160×120, paleta 16 kolorów, tło `#171A21`), okno SDL2 „Bravo — Moron Bytes Game Studio”, skalowanie całkowite bez rozmycia, zamknięcie X/`Esc`. ✅ zbudowane, test `bravo_core_test` przechodzi.
- **Etap 2 – grafika i wejście:** `pixel/rect/outline/line/text` (font 3×5), wirtualne przyciski `up/down/left/right/a/b/start/select` z klawiatury (strzałki/WASD, Z/X, Enter, Shift). ✅ testy przechodzą.
- **Etap 3 – EasyScript i VM:** lexer, parser, VM (funkcje, `if/while/for`, tablice, limity instrukcji/rekurencji), API `clear/rect/text/button/...`, błędy z lokalizacją. ✅ testy przechodzą.
- **Etap 4 – pakiet `.brv`:** ZIP (miniz), `manifest.json` + walidacja ścieżek/limitów, paleta 16 kolorów z pakietu, przykładowa gra `examples/tiny_garden` (Tiny Garden) pakowana przez `tools/pack_brv.py`. ✅ testy przechodzą.
- **Etap 5 – dźwięk, zapisy, zasoby:** WAV (`play/stop_audio`, SDL_audio), zapisy `save_get/save_set` w `bravo_saves/<id>/saves.txt`, `random_seed`; sprite'y z `sprites.png` (PNG indexed, jak eksport z Aseprite) + `sprites.json` (`sprite(id,x,y,flip_x,flip_y)`, kamera), mapy JSON (`map_draw`, kafelki 8×8). ✅ testy przechodzą.
- **Etap 6 – R36S:** gamepad SDL_GameController → wirtualne przyciski (D-pad + gałka + A/B/Start/Select), fullscreen `F11`, launcher `run_tiny_garden.sh`. Binarka ARM64 w `R36S/` — nadal wymaga testu na sprzęcie (patrz `R36S/README_R36S.md`).
- **Wydania:** `bravo.exe` (Windows, MinGW) oraz binarka ARM64 Linux w katalogach `Windows/` i `R36S/` obok `Source/`. Port R36S jest zbudowaną binarką — **wymaga testu na konkretnym systemie konsoli** (patrz `R36S/README_R36S.md`).
- `bravo_core` **nie zależy od SDL2 ani miniz**. SDL2/miniz są tylko w `bravo_platform_sdl`.

Uruchomienie gry: `bravo tiny_garden.brv` (albo sam `bravo` = pusty ekran, albo `bravo gra.es`).

## Budowanie na Windowsie (MinGW)

Wymagania: CMake ≥ 3.16, kompilator C++17 (na tej maszynie: LLVM-MinGW `g++`), Git (CMake pobierze SDL2 przez FetchContent przy pierwszym skonfigurowaniu).

```powershell
cd Source
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
.\build\src\bravo_app\bravo.exe
```

Uwaga: na tej maszynie `make` z MinGW może wymagać generatora `Ninja` lub `MinGW Makefiles` zależnie od instalacji — powyższe polecenie działa z LLVM-MinGW (ma `mingw32-make`). Jeśli `MinGW Makefiles` nie zadziała, spróbuj `-G Ninja` (jeśli masz Ninję).

## Zależności

| Zależność | Wersja | Licencja | Sposób dostarczenia |
|---|---|---|---|
| SDL2 (`libsdl-org/SDL`) | `release-2.30.12` | zlib License | CMake FetchContent (git), budowana statycznie |

Pełna lista: zob. `THIRD_PARTY.md`.

## Struktura

```
Source/
  CMakeLists.txt
  src/bravo_core/          # rdzeń, bez SDL2: framebuffer 160x120, paleta
  src/bravo_platform_sdl/  # adapter okna i prezentacji SDL2
  src/bravo_app/           # punkt wejścia aplikacji `bravo`
  include/                 # przyszłe nagłówki publiczne
  assets/branding/         # logo bravo_text_logo.png
  tests/                   # testy CTest (bravo_core)
```
