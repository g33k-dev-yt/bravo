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
```

## Szybki start

1. Skopiuj caly folder jako `/roms/ports/BRAVO/`.
2. Skopiuj `Bravo.sh` jako `/roms/ports/Bravo.sh` i nadaj prawa wykonywania.
3. Restart EmulationStation, uruchom z menu **Ports**.

Jezyk interfejsu: domyslnie **angielski**; w launcherze **Y** przelacza ENGLISH/POLSKI
i zapisuje wybor. Szczegoly, warianty instalacji, sterowanie, rozwiazywanie problemow
i zrodla: [INSTALL_R36S.md](INSTALL_R36S.md).

## Stan weryfikacji

- Binarka ARM64 buduje sie cross-kompilatorem `aarch64-linux-gnu-g++` (Debian/WSL).
- Logika mapowania pada R36S (surowy joystick: 0=B, 1=A, 8-11=D-pad, 12=Select,
  13=Start, osie 0/1) jest pokryta testem `gamepad_test`.
- Binarka ARM64 uruchomiona pod `qemu-aarch64-static` renderuje **bajt w bajt** te
  same klatki co wersja Windows (`tiny_garden`, `star_dodger`) oraz identyczny
  launcher 640x480.
- **Nie jest sprawdzone na fizycznym urzadzeniu**: sterownik video (kmsdrm),
  zachowanie pada w Twoim firmware i wydajnosc. To wymaga Twojego egzemplarza.
