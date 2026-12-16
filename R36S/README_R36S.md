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
    star_dodger.brv
    brick_buster.brv
  assets/branding/      logo w naglowku launchera
  launcher_preview.png  zrzut launchera w trybie 640x480 (kompaktowym)
  gamecontrollerdb.txt  opcjonalne mapowanie pada
  INSTALL_R36S.md       instrukcja instalacji i diagnostyki
  SHA256SUMS            sumy SHA-256 plikow paczki (sprawdzane przez instalator)
  VERSION               wersja paczki (0.1.1-beta)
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
- Testy jednostkowe 14/14 przechodza takze dla binarki ARM64 pod
  `qemu-aarch64-static` (w tym nowy `sidequests_test`).
- Instalator `install_bravo_r36s.sh` jest przetestowany na drzewie testowym:
  install, verify, status, upgrade, rollback, uninstall oraz odrzucenie
  uszkodzonej paczki; zapisy, ustawienia i wlasne `.brv` zostaja po kazdym z nich.
- Logika mapowania pada R36S (surowy joystick: 0=B, 1=A, 8-11=D-pad, 12=Select,
  13=Start, osie 0/1) jest pokryta testem `gamepad_test`.
- Binarka ARM64 uruchomiona pod `qemu-aarch64-static` renderuje **bajt w bajt** te
  same klatki co wersja Windows (`tiny_garden`, `star_dodger`) oraz identyczny
  launcher 640x480.
- **Nie jest sprawdzone na fizycznym urzadzeniu**: sterownik video (kmsdrm),
  zachowanie pada w Twoim firmware i wydajnosc. To wymaga Twojego egzemplarza.
