# Bravo na R36S — jak zainstalować (instrukcja z researchu)

**Bravo — A Moron Bytes Game Studio Product**

Ta instrukcja jest napisana na podstawie publicznych źródeł o R36S (linki na końcu).
Rozróżniam to, co **sprawdzone w repo** (nasza binarka ARM64 się buduje, testy przechodzą),
od tego, co **musi sprawdzić użytkownik na własnym egzemplarzu**.

---

## 1. Najpierw ustal, jaki masz egzemplarz

R36S występuje w wielu wersjach sprzętowych — „klon” nie znaczy gorszy, ale zmienia
dobór firmware'u i panelu LCD. Zanim cokolwiek wgrasz:

1. Wyjmij kartę **TF1** (systemową) i włóż do czytnika.
2. Na partycji `BOOT` sprawdź plik `.dtb`. Jego nazwa wskazuje wersję płytki/panelu,
   np. `rk3326-evb-lp3-v12-linux.dtb`, `rf3536k4ka.dtb`, `rf3536k3ka.dtb`.
3. Nazwa partycji z grami: `EASYROMS` = zwykle oryginał, `EMUELEC`/`EEROMS` = klon.
4. DTB możesz wgrać do narzędzia „ArkOS4Clone DTB Identification Tool” lub
   „Which Screen Do I Have?” — wskaże panel.

Zły wybór panelu przy flashowaniu = czarny ekran po instalacji. To najczęstsza pułapka.

## 2. Backup i karty

- Zanim cokolwiek zmienisz: **pełny obraz** karty TF1 i TF2 (np. Rufus / Win32DiskImager
  w trybie odczytu), nie tylko kopiowanie plików — obrazy zachowują ukryte partycje.
- Karty z pudełka są najsłabszym elementem zestawu. Wymień na markowe (Samsung Evo Plus,
  SanDisk) — to najczęstsza przyczyna „przestało bootować” i utraty save'ów.
- Jeśli Windows proponuje sformatowanie partycji po włożeniu karty — **anuluj**.
- Zalecany układ: **dwie karty** (TF1 = system, TF2 = gry/saves). Łatwiej odzyskać
  system bez ruszania biblioteki gier.

## 3. Firmware — co jest aktualne (stan: 2026)

| Firmware | Do czego |
| --- | --- |
| **dArkOSRE-R36** | Główny wybór dla oryginalnego R36S i wielu klonów; po wgraniu wybierasz swój wariant płytki/panelu |
| **ArkOS4Clone** | Dla jawnie wspieranych klonów; workflow oparty o analizę `.dtb` |
| ArkOS-R3XS | Legencyjny; repozytorium zarchiwizowane 9.06.2026 — działa, ale bez wsparcia |
| ROCKNIX | Alternatywa dla wspieranych urządzeń; ma nowsze biblioteki (m.in. SDL) |
| P4ELEC / AmberELEC | Wyspecjalizowane warianty (panel 4 / klony AmberELEC) |

Zasada: **nie zgaduj**. Jeśli Twojej płytki/panelu nie ma na liście wspieranych —
zostań na tym, co działa, i zrób backup.

## 4. Instalacja Bravo — dwa warianty

Binarka: `R36S/bravo` (Linux ARM64, aarch64). Podgląd zawartości:

```
/roms/ports/
├── Bravo.sh              <- launcher (skopiuj z R36S/Bravo.sh)
└── BRAVO/
    ├── bravo             <- binarka ARM64
    ├── games/
    │   ├── simple_chess.brv
    │   ├── tiny_garden.brv
    │   ├── waterpolo.brv
    │   ├── star_dodger.brv
    │   └── brick_buster.brv
    ├── assets/branding/bravo_text_logo.png   (opcjonalne logo)
    └── bravo_data/launcher_state.json        (tworzy sie samo: jezyk, kolekcje)
    bravo_data/screenshots/               zrzuty ekranu (L1+R1 w grze)
    bravo_data/input.json                 (opcjonalne wlasne mapowanie klawiszy)
    bravo_saves/                          zapisy gier (saves.txt + .bak)
    conf/                                 XDG_CONFIG_HOME/XDG_DATA_HOME portu
    .bravo-install/                       manifest, kopie zapasowe, stan
```

Gry w wydaniu (wszystkie dwujęzyczne, EN/PL):

| Gra | Co to |
| --- | --- |
| `simple_chess.brv` | pełne szachy: 3 poziomy bota (łatwy/średni/trudny), wybór koloru, podpowiedź bić, undo; bot liczy ruchy do przodu i dolicza wymiany; sterowanie d-padem i A/B |
| `tiny_garden.brv` | relaksacyjna gra o podlewaniu grządek |
| `waterpolo.brv` | piłka wodna 7 na 7: kariera z fabułą, budowanie składu z kart, pakiety, faule, wykluczenia 20 s, żółte/czerwone kartki, rzuty karne, zegar ataku 30 s; widok izometryczny, sterowanie d-padem i A/B |
| `star_dodger.brv` | unikanie spadających gwiazd |
| `brick_buster.brv` | klasyczna zbijaczka klocków |

### Instalator (najprostszy sposob)

W paczce jest `install_bravo_r36s.sh` - dziala na R36S (busybox sh) i na PC
(Debian/WSL). Sprawdza SHA-256 plikow paczki, kopiuje je przez katalog
roboczy, sprawdza jeszcze raz SHA-256 (lapie uszkodzona karte), robi kopie
zapasowa podmienianych plikow i dopiero wtedy podmienia pliki. Trzy ostatnie
kopie zapasowe sluza do `rollback`.

```sh
# z folderu rozpakowanej paczki:
sh install_bravo_r36s.sh --source . install     # pierwsza instalacja
# pozniej, z nowsza paczka:
sh install_bravo_r36s.sh --source /sciezka/do/nowej/paczki upgrade
sh install_bravo_r36s.sh verify                 # pliki zgodne z manifestem?
sh install_bravo_r36s.sh status                 # wersja, zapisy, wlasne gry, kopie
sh install_bravo_r36s.sh rollback               # powrot do poprzedniej wersji
sh install_bravo_r36s.sh uninstall              # usuwa program, zostawia dane
```

Domyslnie instaluje do `/roms/ports` (launcher `/roms/ports/Bravo.sh`, program
`/roms/ports/BRAVO/`). Opcje: `--source DIR` (folder paczki), `--ports DIR`
(inny katalog portow), `--root DIR` (drzewo testowe, np. `--root /tmp/r36s`).
`upgrade`, `rollback` i `uninstall` **nigdy** nie usuwaja `bravo_saves/`,
`bravo_data/` (kolekcje, ustawienia), `conf/` ani Twoich wlasnych `.brv`.
Manifest instalacji i kopie zapasowe leza w `/roms/ports/BRAVO/.bravo-install/`.

Po instalacji zrestartuj EmulationStation: **Options -> Quit -> Restart
Emulation System** i uruchom **Ports -> Bravo**.

### Wariant A — „Ports” w EmulationStation (zalecany)

1. Skopiuj `R36S/bravo` do `/roms/ports/BRAVO/bravo`.
2. Skopiuj gry `.brv` do `/roms/ports/BRAVO/games/`.
3. Skopiuj `R36S/Bravo.sh` do `/roms/ports/Bravo.sh` i nadaj prawa:
   `chmod +x /roms/ports/Bravo.sh /roms/ports/BRAVO/bravo`.
4. Zrestartuj frontend: **Options → Quit → Restart Emulation System**.
5. Uruchom z menu **Ports**. Wyjście: **przytrzymaj Select + Start przez ok. 0,5 s**
   (wbudowane w Bravo, nie wymaga PortMastera ani `gptokeyb`).

Skrypt używa `control.txt` z PortMastera, jeśli go znajdzie (wtedy dostajesz mapowanie
pada i obsługę wyjścia), a jeśli nie — działa samodzielnie.

### Wariant B — własna pozycja w menu (bez PortMastera)

EmulationStation czyta systemy z `/etc/emulationstation/es_systems.cfg`. Możesz dodać
własny system wskazujący na katalog z plikami `.exec` (rozszerzenie wybrane po to, by ES
rozpoznawał „romy”):

1. Skopiuj binarkę jako `/roms/native/bravo.exec` (`chmod +x`).
2. Dodaj do `es_systems.cfg` wpis systemu `native` z rozszerzeniem `.exec`.
3. Zrestartuj ES.

To wariant bardziej „systemowy”; jeśli nie chcesz grzebać w configach — użyj wariantu A.

### Wariant C — uruchomienie z SSH (do testów)

```sh
ssh ark@<IP_R36S>            # domyślnie ark/ark; zmień hasło: passwd
cd /roms/ports/BRAVO
./bravo --shot test.ppm games/tiny_garden.brv --steps=60   # zrzut bez okna
./bravo games/tiny_garden.brv                              # launcher + gra
```

Tryb `--shot` nie potrzebuje okna ani karty dźwiękowej — nadaje się do sprawdzenia,
czy binarka w ogóle startuje i renderuje, nawet gdy ES zajmuje ekran.

## 5. Sterowanie

### Launcher (biblioteka)

| R36S | Bravo |
| --- | --- |
| D-pad / lewa gałka | wybór gry (lewo/prawo na krawędzi siatki przełącza kategorię) |
| A / Start | uruchom wybraną grę |
| B | cofnij (zdejmij filtr, potem wyjdź) |
| **Y** | **język interfejsu: ENGLISH (domyślny) / POLSKI** |
| **L1** | dodaj/usuń wybraną grę w otwartej kolekcji |
| L1 + R1 (w grze) | zrzut ekranu do `bravo_data/screenshots/shot_NNNN.ppm` |
| **R1** | nowa kolekcja |
| Select + Start (przytrzymaj ~0,5 s) | wyjście z launchera / portu |
| L1 + R1 | zrzut ekranu do `bravo_data/screenshots/shot_NNNN.ppm` |
| F3 (klawiatura USB) | debug overlay: FPS, instrukcje, pamiec |

Język zmienia się też klikiem w znaczek `EN`/`PL` w prawym górnym rogu (jeśli masz
podłączoną mysz) i zapisuje się w `bravo_data/launcher_state.json`. Wyszukiwanie
(`/` na klawiaturze USB) jest opcjonalne — bez klawiatury gra się z D-pada.

### Kolekcje na padzie

Na 640×480 launcher działa w trybie kompaktowym (bez sidebara), więc własne półki
są kategoriami: w lewo/prawo na krawędzi siatki przechodzisz `ALL → RECENT → twoje
kolekcje`. Nową półkę tworzysz **R1**, nazwę wpisujesz na klawiaturze USB lub
ekranowej (Enter zatwierdza, B anuluje — B nie kasuje liter, Backspace kasuje).
W otwartej kolekcji **L1** dodaje lub usuwa zaznaczoną grę: na okładkach widać
`*` (należy do półki) i `+` (reszta biblioteki, żeby zawsze było co dodać).
Półki zapisują się w `bravo_data/launcher_state.json` i przeżywają restart;
gry usunięte z `games/` znikają z półek automatycznie.

Nazwy kolekcji są sanityzowane do wielkich liter A–Z, cyfr i spacji (max 16
znaków) — czcionka launchera jest 3×5 i nie ma małych liter. Limit to 12 półek
po 64 gry.

Launcher mierzy też czas gry: w panelu szczegółów `TIME` to łączny czas danej gry,
a w stopce `TIME` — suma dla całej biblioteki. Czas dolicza się po powrocie z gry.

### Gra

| R36S | Bravo |
| --- | --- |
| D-pad / lewa gałka | kierunki |
| A | `a` (akcja/podlej/paletka) |
| B | `b` (reset) |
| Start | `start` (pauza / start gry) |
| Select | `select` |
| Select + Start (przytrzymaj ~0,5 s) | wyjście z gry / portu (wbudowane) |
| L1 + R1 | zrzut ekranu do `bravo_data/screenshots/shot_NNNN.ppm` |
| F3 (klawiatura USB) | debug overlay: FPS, instrukcje, pamiec |

Ważne: na R36S **wszystko jest zwykłym joystickiem** (indeksy 0=B, 1=A, 8..11=dpad,
12=Select, 13=Start). SDL_GameController zadziała tylko wtedy, gdy istnieje mapowanie.
Dlatego Bravo ma **fallback na surowy joystick** — pad działa nawet bez
`gamecontrollerdb.txt`. Plik `gamecontrollerdb.txt` jest tylko opcją.

## 6. Ekran i dźwięk

- Panel ma **640×480** i to jedyna rozdzielczość — launcher sam wykrywa ekran
  i przełącza się w tryb kompaktowy (bez sidebara), a gra skaluje 160×120 całkowitoliczbowo.
- Paleta: **256 kolorów** (8 bitów na piksel), czyli maksimum, jakie ten sprzęt
  obsługuje bez kosztu — R36S i tak wysyła 160×120 jako teksturę RGBA do GPU.
  Grafiki gier są indeksowane, więc eksport z Aseprite (tryb Indexed + `palette.json`
  z `assets/` gry) wchodzi do Bravo bez konwersji.
- Video: `SDL_VIDEODRIVER=kmsdrm` (domyślnie w skrypcie). Jeśli obraz nie wstaje,
  spróbuj `SDL_VIDEODRIVER=fbdev` albo usuń zmienną (SDL wybierze sam).
- Dźwięk: ALSA. Brak karty = gra działa bez dźwięku (to zamierzone, nie błąd).
- Wyjście przez przytrzymanie **Select + Start** (~0,5 s) zamyka aplikację; jest
  wbudowane w Bravo, więc port nie zależy od `gptokeyb`. Port nie blokuje frontendu.

## 7. Diagnostyka

Log jest w `/roms/ports/BRAVO/bravo-log.txt` (skrypt przekierowuje tam stout/stderr).
Najczęstsze problemy:

| Objaw | Przyczyna / co zrobić |
| --- | --- |
| Czarny ekran po wyborze portu | ES trzyma DRM; sprawdź `SDL_VIDEODRIVER`, uruchom przez `Bravo.sh` (a nie binarkę bezpośrednio) |
| Brak reakcji na pad | sprawdź `ls /dev/input/js*`, ewentualnie ustaw `SDL_GAMECONTROLLERCONFIG` |
| „brak map w pakiecie” / gra nie startuje | użyj aktualnych `.brv` z tego wydania (format BRV v1) |
| Gra startuje, ale brak save'ów | katalog `conf/` musi być zapisywalny — nie uruchamiaj z karty tylko do odczytu |
| Po aktualizacji OS port zniknął | `/roms/ports` leży na karcie gier (TF2); sprawdź, czy nie sformatowano TF2 |

## 8. Co jest sprawdzone, a co nie

Sprawdzone lokalnie (na Windowsie):

- binarka ARM64 `R36S/bravo` **buduje się** cross-kompilatorem (`aarch64-linux-gnu-g++`),
- testy jednostkowe (14/14) przechodza dla ARM64 pod `qemu-aarch64-static`,
  w tym `sidequests_test`; tryb `--shot` (zrzut PPM) i `--check` dzialaja,
- `install_bravo_r36s.sh` przechodzi test na drzewie plikow: install, verify,
  status, upgrade, rollback, uninstall; odrzuca uszkodzona paczke (zly SHA-256)
  i nie rusza zapisow, ustawien, kolekcji ani wlasnych `.brv`,
- `--shot` jest deterministyczny (ten sam plik i `--steps` daja identyczny SHA-256),
- logika mapowania pada R36S jest pokryta testem `gamepad_test`,
- launcher renderuje **identyczną klatkę** na Windows i na ARM64 (qemu): ten sam
  MD5 zrzutu 640×480 w trybie kompaktowym z otwartą kolekcją.

**Niesprawdzone** (wymaga Twojego egzemplarza): faktyczne uruchomienie pod ArkOS/ROCKNIX,
zachowanie `kmsdrm`, mapowanie pada w Twoim firmware i wydajność. Nie twierdzę, że
„działa na R36S”, dopóki nie potwierdzisz tego na sprzęcie.

## Źródła

- Programming the R36S (mapowanie przycisków, 640×480, instalacja jako system ES):
  https://github.com/dov/r36s-programming
- R36S Setup Guide 2026 (wersje sprzętowe, DTB, panele, firmware):
  https://techtactician.com/r36s-handheld-full-starter-guide/
- Instalacja ArkOS/dArkOS (tutorial):
  https://www.teamxnl.com/installing-arkos-r36s-r36h-pro-tutorial/
- Build for R36S (cross-compile ARM64 + szablon `.sh` portu z PortMaster):
  https://16rom.com/en/blog/build-for-r36s-arm64-crosscompile/
- PortMaster na R36S (ścieżki `/roms/ports`, `/roms/tools`, wyjście Select+Start):
  https://2bluebox.com/blogs/r36s/r36s-portmaster-guide
- Przykład natywnego portu ARM64 z wyjściem Select+Start:
  https://github.com/Periko21/mkxp-z-r36s
