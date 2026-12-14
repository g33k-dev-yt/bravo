# Bravo — pakiet dokumentacji i promptów (Emulator / Runtime)

**Wersja:** 0.1 — projekt roboczy  
**Zakres tej paczki:** wyłącznie **Bravo** (runtime / emulator wirtualnej konsoli, kompilator i VM EasyScript, obsługa `.brv`).  
**Status:** specyfikacja do wspólnego rozwijania; nie jest to jeszcze kod runtime’u.

## Czym jest Bravo?

- **Bravo** — runtime, nazywany też emulatorem naszej własnej wirtualnej konsoli (**Bravo Virtual Console**). Nie emuluje Game Boya, NES-a ani innej istniejącej konsoli.
- **EasyScript** — język programowania gier (pliki `.es`), kompilowany i uruchamiany w VM Bravo.
- **`.brv`** — proponowany format spakowanej gry uruchamianej przez Bravo.
- **R36S** — jeden z planowanych sprzętów testowych dla osobnego, zweryfikowanego portu Bravo.

*(Dokumentacja środowiska do tworzenia gier **BravoGE** znajduje się w osobnej paczce `BravoGE_Engine_Pack`.)*

## Od czego zacząć?

1. `docs/00_WIZJA.md`
2. `docs/01_WYMAGANIA.md`
3. `docs/02_SPECYFIKACJA_BRAVO.md`
4. `docs/03_EASYSCRIPT.md`
5. `docs/04_FORMAT_GRY_BRV.md`
6. `docs/05_ARCHITEKTURA.md`
7. `docs/06_PLAN_ROZWOJU.md`

Potem przeczytaj plan główny: `Bravo_Emulator_Plan.md` oraz prompty w katalogu `prompts/`.

## Źródło prawdy

Szczegóły techniczne opisują pliki w `docs/`. Jeśli dokumenty są sprzeczne, nie zgaduj: zgłoś konflikt i uzgodnij zmianę. Po zmianie specyfikacji zaktualizuj odpowiedni dokument oraz testy.

## Wstępne decyzje v0.1 (Bravo)

- Pierwszy cel programistyczny: Windows.
- Runtime: C++17, CMake i SDL2 — założenia do potwierdzenia podczas prototypu.
- Wirtualny ekran gry: 160 × 120 pikseli, 16 kolorów z palety gry.
- Symulacja: docelowo stały krok 60 aktualizacji na sekundę.
- Gra `.brv` zawiera EasyScript i zasoby; runtime Bravo uruchamia ją na wspólnej specyfikacji.
- R36S jest celem do sprawdzenia na konkretnym egzemplarzu i jego systemie. Nie zakładamy zgodności z każdym systemem zainstalowanym na każdej R36S.
