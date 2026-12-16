# Bravo Virtual Console - 0.1.1-beta

Bravo 0.1.1 is a beta polish release: fourteen sidequests (B1-B14) that make
the runtime sturdier on the R36S and on Windows, plus a real installer /
updater for the R36S.

Website: <https://bravo-emu.vercel.app>

## Downloads

| Platform | File | Notes |
| --- | --- | --- |
| Windows | `Bravo_Setup_0.1.1.exe` | Installer, shortcuts, keeps saves on uninstall |
| Windows | `Bravo_Windows_portable_0.1.1.zip` | No install needed |
| R36S | `Bravo_R36S_0.1.1.zip` | ARM64 build + `install_bravo_r36s.sh`; see `INSTALL_R36S.md` inside |
| Source | `Bravo_Source_0.1.1.zip` | C++17 - CMake - SDL2 |

All four are in `releases/0.1.1/` in this repository and attached to the
GitHub prerelease `v0.1.1-beta`. Every package has its SHA-256 listed in
`website/releases/sha256.txt` (the site shows the same values).

## What's new in 0.1.1-beta

### On the device (B1, B4, B5)

- **Debug overlay (B1):** `F3` toggles a small overlay in game with FPS,
  frame time and memory numbers; `BRAVO_DEBUG=1` starts with it on. The
  overlay is drawn in the runtime, so it looks the same on every port.
- **Screenshots on device (B4):** `F12` on Windows (and `L1+R1` on a
  handheld pad, edge-triggered so holding the shoulders saves one frame)
  writes `bravo_data/screenshots/shot_0001.ppm`, then `shot_0002.ppm`, ...
  and logs `Bravo: zrzut ekranu: <file>`.
- **Input mapping in a config file (B5):** `bravo_data/input.json` maps
  actions (`up`, `down`, `left`, `right`, `a`, `b`, `start`, `select`) to a
  list of key names. Unlisted actions keep the defaults; a malformed file
  prints `Bravo: <reason> - uzywam domyslnego mapowania klawiszy` and the
  defaults stay. `F3`, `F12`, `F11` and `Esc` always work.

### Saves and stability (B3, B7, B8, B14)

- **Save recovery (B3):** `saves.txt` is validated line by line. A damaged
  file is copied to `saves.txt.corrupt`, restored from `saves.txt.bak` and
  rewritten; good lines are kept when no backup exists. The runtime reports
  the recovery (`Bravo: zapisy: ...`).
- **Atomic writes (B7):** launcher state and saves are written to a temporary
  file and moved into place (`MoveFileExW` with `REPLACE_EXISTING |
  WRITE_THROUGH` on Windows, `rename` elsewhere), so a power cut cannot leave
  a half-written file.
- **Playtime accuracy (B8):** play sessions are measured in milliseconds,
  added to the per-game and per-library totals and saved immediately.
- **Game crash isolation (B14):** a game that crashes (access violation,
  divide by zero, illegal instruction, stack overflow on Windows/POSIX, or a
  C++ exception) no longer takes the launcher down. Bravo shows
  `GAME STOPPED WITH ERROR CODE N` (PL: `GRA ZATRZYMALA SIE - KOD BLEDU N`), prints it to stderr and returns to the library. Script errors report
  the script failure code instead.

### Launcher (B9, B10, B11, B12)

- **Remembered UI (B9):** search text, sort mode and the open shelf are saved
  in `bravo_data/launcher_state.json`. `T` cycles sorting: A-Z, Z-A, last
  played.
- **Empty library message (B10):** instead of a generic note the library
  shows the real `games/` folder path Bravo looked in (with `/` separators,
  because the 3x5 font has no backslash), in English and Polish.
- **Lazy cover loading and memory numbers (B11):** covers are decoded on
  demand with a cache of 12 instead of all at startup; evicted covers fall
  back to the pixel-art placeholder. `BRAVO_MEMORY=1` prints
  `Bravo: pamiec: gry=N z_png=N zdekodowane=a/b dekodowania=N awaryjne=N
  wysuniete=N png=... piksele=... rss=... MB`.
- **One EN/PL string table (B12):** every launcher string lives in
  `src/bravo_core/ui_strings.inc`; `localization_test` walks the table and
  checks ASCII, placeholder parity and that both languages are complete.

### Tools and timing (B2, B6, B13)

- **`--check` on a folder of `.brv` files (B2):** `bravo --check folder`
  validates each package (`Bravo: [i/n] <file>`) and ends with
  `Bravo: sprawdzono folder "<folder>" - N gier: ok X, z bledami Y`.
  Folders with `bravo.project.json` or `manifest.json` are still treated as a
  single project/package; an empty folder is reported and exits 1.
- **Startup timing (B6):** `BRAVO_TIMING=1` prints
  `Bravo: start <scope>: <mark> X ms | ... | total X ms` for the CLI and for
  the launcher and game paths (window, library, first frame).
- **Deterministic `--shot` (B13):** `--shot` seeds the RNG from the
  package/host seed, so the same game with the same `--steps` produces a
  byte-identical PPM on every run (checked in `cli_test` by SHA-256).

### R36S installer

`installer/r36s/install_bravo_r36s.sh` (also in the R36S zip and `R36S/`) is
a POSIX sh script for the R36S (busybox ash):

```sh
sh install_bravo_r36s.sh install      # /roms/ports/BRAVO + Bravo.sh
sh install_bravo_r36s.sh upgrade      # replace program files, keep user data
sh install_bravo_r36s.sh verify       # every installed file vs SHA256SUMS
sh install_bravo_r36s.sh rollback     # restore the previous version
sh install_bravo_r36s.sh status       # version, saves, own games, backups
sh install_bravo_r36s.sh uninstall    # remove program files only
```

- Files are checked against the package `SHA256SUMS` before copying and again
  after copying into a staging folder (catches a bad SD card). A failed check
  leaves the installed version untouched.
- `upgrade` backs up the managed files it is about to replace and keeps the
  last three backups for `rollback`; any failure during apply restores the
  backup automatically.
- `upgrade`, `rollback` and `uninstall` never delete or overwrite
  `bravo_saves/`, `bravo_data/` (launcher state, collections, input.json),
  `conf/` or your own `.brv` files. Options: `--source DIR`, `--root DIR`,
  `--ports DIR`.
- The release folder ships `VERSION` (`0.1.1-beta`) and `SHA256SUMS`; the
  manifest, state and backups live in `/roms/ports/BRAVO/.bravo-install/`.

## Verification

- Unit tests: 14/14 CTest targets pass on Windows; the same targets pass for
  the ARM64 binary under `qemu-aarch64-static` in WSL Debian (including the
  new `sidequests_test`).
- CLI checks: `bravo --version` prints `Bravo 0.1.1 - A Moron Bytes Game
  Studio Product`; `--check R36S/games` reports 4 games, 4 ok, 0 with errors;
  `--shot` on `star_dodger.brv --steps=45` twice gives the same SHA-256.
- Headless launcher run (`SDL_VIDEODRIVER=dummy`) confirms `BRAVO_TIMING=1`
  marks and `BRAVO_MEMORY=1` counters, and the empty-library screen shows the
  real path in EN and PL.
- Installer: tested on a scratch root in WSL Debian (install, verify, status,
  upgrade, rollback, uninstall, and a tampered package rejected); saves,
  settings and a user `.brv` survived every step.
- **Not verified:** physical R36S hardware (kmsdrm, pad mapping in a specific
  firmware, performance) - needs your device. Windows installer was built
  with NSIS 3 but not run through a full install/uninstall cycle in this
  session.

## Known limitations

- The launcher sidebar search placeholder is wider than the 3x5 font can draw
  and truncates with an ellipsis (cosmetic, pre-existing).
- The website download links point to the 0.1.1-beta packages after the site
  is refreshed; old 0.1.0 links stay on the release history.
- No code signing; Windows SmartScreen may show the usual warning for a new
  unsigned installer.
