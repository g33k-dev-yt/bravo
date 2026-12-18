# Bravo na R36S

**Bravo - A Moron Bytes Game Studio Product**

Port Bravo na R36S (Linux ARM64, 640x480). Instrukcja instalacji krok po kroku jest
w pliku **[INSTALL_R36S.md](INSTALL_R36S.md)** - zacznij od niej.

## Zawartosc folderu

```
BRAVO/
  bravo                 binarka ARM64 (aarch64), SDL2 + miniz
  Bravo.sh              launcher dla EmulationStation / PortMaster
  games/
    tiny_garden.brv
    waterpolo.brv
    star_dodger.brv
    brick_buster.brv
    simple_chess.brv
  assets/branding/      logo w naglowku launchera
  launcher_preview.png  zrzut launchera w trybie 640x480 (kompaktowym)
  gamecontrollerdb.txt  opcjonalne mapowanie pada
  INSTALL_R36S.md       instrukcja instalacji i diagnostyki
  SHA256SUMS            sumy SHA-256 plikow paczki (sprawdzane przez instalator)
  VERSION               wersja paczki (0.1.3-beta)
  install_bravo_r36s.sh instalator / aktualizator (install, upgrade, verify,
                        rollback, status, uninstall)
```

## Szybki start

Instalatorem (zalecane - sprawdza SHA-256, robi kopie zapasowa i rollback):

```sh
cd /roms/ports/BRAVO
sh install_bravo_r36s.sh install      # pierwsza instalacja
sh install_bravo_r36s.sh upgrade      # aktualizacja z nowszej paczki
sh install_bravo_r36s.sh verify       # zgodnosc plikow z manifestem
sh install_bravo_r36s.sh status       # wersja, zapisy, wlasne gry, kopie
sh install_bravo_r36s.sh rollback     # powrot do poprzedniej wersji
sh install_bravo_r36s.sh uninstall    # usuwa program, zostawia zapisy i gry
```

Skrypt moze lezec w folderze paczki (`--source DIR`) i instalowac do
`/roms/ports` (`--root DIR` do testow na innym drzewie, `--ports DIR` gdy porty
sa gdzie indziej). `upgrade`, `rollback` i `uninstall` nigdy nie usuwaja
`bravo_saves/`, `bravo_data/` (kolekcje, ustawienia), `conf/` ani Twoich
wlasnych plikow `.brv`.

Recznie:

1. Skopiuj caly folder jako `/roms/ports/BRAVO/`.
2. Skopiuj `Bravo.sh` jako `/roms/ports/Bravo.sh` i nadaj prawa wykonywania.
3. Restart EmulationStation, uruchom z menu **Ports**.

Jezyk interfejsu: domyslnie **angielski**; w launcherze **Y** przelacza ENGLISH/POLSKI
i zapisuje wybor. Szczegoly, warianty instalacji, sterowanie, rozwiazywanie problemow
i zrodla: [INSTALL_R36S.md](INSTALL_R36S.md).

## Co nowego w 0.1.3-beta

- **Water Polo (pilka wodna 7 na 7)**: wbudowana gra z kariera i fabula,
  budowaniem skladu z kart (7 w skladzie: bramkarz w czerwonej czapce + 6 w polu,
  i lawka rezerwowych), pakietami kart, faulami, wykluczeniami 20 s,
  zoltymi/czerwonymi kartkami (po 3 wykluczeniach zmiana z lawki), rzutami
  karnymi, zegarem ataku 30 s, 4 kwartami i zlota bramka w karierze; widok
  izometryczny, EN/PL, sterowanie D-pad + A/B/Start.
- **Import .brv z karty**: `Bravo.sh` przy kazdym starcie szuka plikow `.brv`
  w folderze portu, `/roms/ports`, `/roms/roms`, `/roms/downloads` i `$HOME`
  i kopiuje nowe poprawne paczki do biblioteki (`bravo --import-scan folder`).
  W launcherze X (pad) szuka luźnych `.brv` i pyta przed importem.
- **Rdzen 0.1.3 (B15-B39)**: `--check --json`, `--self-test` (ekran, wejscie,
  dzwiek, zapis), ostrzezenie o rozmiarze paczki, kontrola palety w `--check`,
  metadane paczki (autor, opis, wersja), sortowanie po ostatnim uruchomieniu,
  eksport/import kolekcji, lekki skan uszkodzonych paczek, log launchera,
  nazwy plikow UTF-8 i ostrzezenie o kolizji wielkosci liter (FAT32).
- **Klawiatura ekranowa** do nazw kolekcji: L1/R1, D-pad, A = zatwierdz, B = kasuj.

## Co nowego w 0.1.2-beta

- **EasyScript 0.1.2 (E1-E14)**: wygenerowany z runtime dokumentacja jezyka,
  gramatyka i audyt nazw wbudowanych (`Source/docs`), bledy z dokladna
  lokalizacja i podpowiedzia literowki (`. Czy chodzilo o "nazwa"?`).
- **`bravo --format <plik> [--write]`**: kanoniczne formatowanie skryptow
  (te same reguly co Format document w Easy-Code), idempotentne.
- **`--check` galerii**: foldery z `manifest.json` (`examples/*`) przechodza
  walidacje jak pelnoprawne gry; limit instrukcji jest liczony na wywolanie.
- **Limity zamiast awarii**: glebokosc wyrazen i blokow po 128 poziomow,
  tablice do 10000 elementow, 32 argumenty/parametry, rekurencja 256,
  teksty do 1 000 000 znakow - kazde przekroczenie to zwykly blad skryptu.
- **`BRAVO_PROFILE=1`**: po `--shot` wypisuje profil VM (`Bravo: profile:
  instr=... evals=... stmts=... calls=... builtins=... max_depth=...`).
- **`BRAVO_SEED=N`**: ziarno losowosci `--shot` (domyslnie 77); ten sam seed
  daje identyczna sekwencje na Windows i ARM64.
- **Zapisy v2**: `!bravo-save v2` z escapowaniem tabulatorow, nowych linii,
  CR i backslashy; pliki v1 nadal sie wczytuja, nieznana wersja jest
  odtwarzana jak uszkodzona kopia (`.corrupt` + `.bak`).
- **Gry w paczce**: te same dwujezyczne `.brv` co w wydaniu Windows
  (`tiny_garden`, `star_dodger`, `brick_buster`, `simple_chess`, `waterpolo`).

## Co nowego w 0.1.1-beta

- **F3** (klawiatura USB): debug overlay w grze (FPS, instrukcje, pamiec);
  `BRAVO_DEBUG=1` wlacza go od startu.
- **L1+R1** w grze: zrzut ekranu do `bravo_data/screenshots/shot_NNNN.ppm`
  (na Windowsie dodatkowo F12). Komunikat na stderr: `Bravo: zrzut ekranu: ...`.
- **Wlasne mapowanie klawiszy**: `bravo_data/input.json` (akcja -> lista nazw
  klawiszy, jak w `Windows/README.txt`); zly plik nie blokuje gry.
- **Sortowanie T** (klawiatura) i pamiec wyszukiwania, sortowania oraz otwartej
  polki miedzy uruchomieniami.
- **Pusta biblioteka**: komunikat z prawdziwa sciezka folderu `games/`.
- **Odpornosc zapisow**: zapis atomowy, kopia `saves.txt.bak`, uszkodzony plik
  trafia do `saves.txt.corrupt` i jest odtwarzany z kopii.
- **Izolacja awarii gry**: blad gry wraca do launchera z kodem bledu zamiast
  zamykac calego Bravo.
- **Szybszy start i mniej pamieci**: okladki dekodowane leniwie (limit 12),
  `BRAVO_TIMING=1` pokazuje czasy startu, `BRAVO_MEMORY=1` liczby pamieci.
- **`--check folder`**: sprawdza wszystkie pliki `.brv` w folderze naraz.
- **`--shot` deterministyczny**: ten sam plik + `--steps` daje identyczny PPM.

## Stan weryfikacji

- Binarka ARM64 buduje sie cross-kompilatorem `aarch64-linux-gnu-g++` (Debian/WSL).
- Testy jednostkowe (17 zestawow) przechodza takze dla binarki ARM64 pod
  `qemu-aarch64-static` (w tym `reference_test` i `easyscript_sidequests_test`;
  `cli_test` uruchamia binarke Windows wiec nie wchodzi do skryptu ARM64).
- Instalator `install_bravo_r36s.sh` jest przetestowany na drzewie testowym:
  install, verify, status, upgrade, rollback, uninstall oraz odrzucenie
  uszkodzonej paczki; zapisy, ustawienia i wlasne `.brv` zostaja po kazdym z nich.
- Logika mapowania pada R36S (surowy joystick: 0=B, 1=A, 8-11=D-pad, 12=Select,
  13=Start, osie 0/1) jest pokryta testem `gamepad_test`.
- Binarka ARM64 uruchomiona pod `qemu-aarch64-static` renderuje **bajt w bajt** te
  same klatki co wersja Windows (`tiny_garden`, `star_dodger`, `brick_buster`,
  ten sam plik `.brv` i ten sam `--steps`) oraz identyczny launcher 640x480.
- **Nie jest sprawdzone na fizycznym urzadzeniu**: sterownik video (kmsdrm),
  zachowanie pada w Twoim firmware i wydajnosc. To wymaga Twojego egzemplarza.
