# 05 — Architektura Bravo (Runtime / Emulator)

**Status:** propozycja architektury v0.1.  
**Zakres:** architektura runtime’u Bravo.

## 1. Zasady

- Oddzielić wspólną logikę Bravo od obsługi systemu gospodarza.
- Udostępnić jeden wspólny rdzeń runtime’u dla samodzielnego Bravo oraz dla trybu deweloperskiego uruchamianego z zewnętrznego edytora (BravoGE).
- EasyScript działa w VM, a nie jako kod natywny.
- Pakiety i zasoby są sprawdzane przed uruchomieniem.
- Każdy moduł ma mały zakres i testy możliwe do uruchomienia lokalnie.

## 2. Główne części runtime’u

```text
Bravo (runtime)
  ├── wczytywanie i walidacja .brv
  ├── lexer / parser / kompilator EasyScript
  ├── VM bytecode
  ├── API wirtualnej konsoli
  └── adapter platformy (SDL2 / system)
```

## 3. Moduły runtime’u

- **PackageReader:** odczytuje archiwum i manifest; sprawdza limity i ścieżki.
- **EasyScriptCompiler:** tokenizuje, parsuje, sprawdza nazwy i tworzy bytecode.
- **EasyVM:** wykonuje bytecode z limitami i diagnostyką.
- **GameAPI:** łączy wywołania EasyScript z grafiką, wejściem, dźwiękiem i zapisami.
- **Renderer:** rysuje na logicznym ekranie i skaluje obraz.
- **Input:** normalizuje klawiaturę i kontrolery do przycisków Bravo.
- **Audio:** zarządza miksowaniem i zasobami dźwiękowymi.
- **SaveStore:** izoluje zapisy poszczególnych gier.
- **PlatformSDL:** okno, wydarzenia, wejście, dźwięk i prezentacja obrazu przez SDL2.

Rdzeń parsera i VM nie powinien zależeć od Qt ani bezpośrednio od SDL2.

## 4. Przykładowy układ repozytorium kodu (Bravo)

```text
Bravo/
  CMakeLists.txt
  src/
    bravo_core/
    bravo_platform_sdl/
    bravo_app/
  include/
  tests/
  docs/
  prompts/
  third_party/
```

Zewnętrzne biblioteki muszą mieć zapisaną wersję i licencję. Wybrać bibliotekę ZIP przed implementacją obsługi `.brv`; nie pisać własnego parsera ZIP.

## 5. Przepływ danych

1. Bravo otrzymuje ścieżkę do `.brv` (lub projektu w trybie deweloperskim).
2. PackageReader waliduje wpisy i manifest.
3. Compiler waliduje wejściowy `.es` i tworzy bytecode.
4. Runtime przygotowuje paletę, sprite’y, mapy oraz dźwięk.
5. GameAPI dostarcza VM kontrolowane funkcje.
6. Adapter platformy zbiera wejście i prezentuje klatkę.
7. SaveStore obsługuje wyłącznie dozwolone zapisy gry.

## 6. Testy

- testy jednostkowe parsera, kompilatora i VM;
- testy graniczne dla błędnych ścieżek i wadliwych archiwów;
- testy zasobów, palet i map;
- testy API i klawiszy;
- test integracyjny uruchamiania wyeksportowanego `.brv`;
- profilowanie na Windowsie i konkretnym sprzęcie docelowym (w tym R36S).

## 7. Robocze decyzje technologiczne

- C++17 i CMake dla runtime’u;
- SDL2 dla warstwy platformowej;
- własny lexer, parser i VM EasyScript;
- brak JIT w pierwszej wersji;
- bibliotekę ZIP wybrać i zatwierdzić osobno, uwzględniając licencję, kompilację na Windowsie i Linuksie oraz testy bezpieczeństwa.
