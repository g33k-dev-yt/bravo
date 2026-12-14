# 00 — Wizja Bravo (Runtime / Emulator)

**Status:** projekt roboczy v0.1  
**Zakres:** runtime / emulator **Bravo Virtual Console**.

## Wizja

Bravo to lekki, przewidywalny runtime własnej wirtualnej konsoli 2D. Uruchamia gry spakowane jako `.brv` (napisane w EasyScript z zestawem zasobów) w kontrolowanym, bezpiecznym środowisku na wspieranych systemach.

Gra stworzona dla Bravo ma działać możliwie tak samo na różnych platformach, a ten sam rdzeń Bravo jest wykorzystywany zarówno w samodzielnym uruchomieniu, jak i w trybie podglądu deweloperskiego.

## Dla kogo?

- dla graczy i twórców, którzy chcą uruchamiać gry `.brv` bez konfiguracji skomplikowanego środowiska;
- dla osób, które lubią ograniczenia i charakter fantasy console;
- dla twórcy projektu, który chce rozwijać runtime z pomocą narzędzi AI.

## Obietnica projektu

**Łatwo uruchomić, przewidywalne działanie, bezpieczny sandbox.**

Nie obiecujemy, że w pierwszym wydaniu Bravo uruchomi każdą możliwą grę ani że będzie działać na każdym urządzeniu. Najpierw tworzymy mały, spójny i testowalny runtime.

## Zasady

1. Samodzielna gra i podgląd deweloperski mają działać w tym samym runtime’ie Bravo.
2. Specyfikacja jest wspólna dla każdej platformy.
3. Błędy i ograniczenia są jasno komunikowane.
4. Nowe funkcje dodaje się etapami; najpierw działające minimum, potem wygoda.
5. Nie dodajemy dostępu do systemu operacyjnego bez wyraźnej potrzeby i bezpiecznego API.
6. Nie nazywamy Bravo emulatorem innej konsoli — to runtime własnej wirtualnej konsoli.

## Poza wizją pierwszej wersji

- emulowanie istniejących konsol (Game Boy, NES, PICO-8 itp.);
- grafika 3D i zaawansowany silnik fizyczny;
- JIT lub kompilacja gier do kodu natywnego;
- gwarantowana obsługa wszystkich modeli i systemów przenośnych konsol.
