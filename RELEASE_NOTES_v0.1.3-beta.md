# Bravo Virtual Console - 0.1.3-beta

Bravo 0.1.3 adds the built-in **Water Polo - Road to Gold** game, a one-step
`.brv` import path on Windows and R36S, and the core sidequests that make the
launcher and the runtime more robust day to day.

Website: <https://bravo-emu.vercel.app>

Companion releases: **BravoGE 0.3.3-beta** and **Easy-Code 0.1.2-beta**.

## Downloads

| Platform | File | Notes |
| --- | --- | --- |
| Windows | `Bravo_Setup_0.1.3.exe` | Installer, shortcuts, `.brv` association, keeps saves on uninstall |
| Windows | `Bravo_Windows_portable_0.1.3.zip` | No install needed |
| R36S | `Bravo_R36S_0.1.3.zip` | ARM64 build + `install_bravo_r36s.sh`; see `INSTALL_R36S.md` inside |
| Source | `Bravo_Source_0.1.3.zip` | C++17 - CMake - SDL2 |

All four are in `releases/0.1.3/` in this repository and attached to the
GitHub prerelease `v0.1.3-beta`. Every package has its SHA-256 listed in
`website/releases/sha256.txt` (the site shows the same values).

## What's new in 0.1.3-beta

### Water Polo - Road to Gold (built-in example and shipped `.brv`)

A full one-screen sports game in EasyScript, playable from the launcher on
Windows and R36S:

- **7-a-side rules**: keeper in a red cap plus six field players in the water
  and a bench of reserves. Lineup screen with the full squad, card packs and
  per-player stats (speed, shot, pass, defence).
- **Fouls and cards**: ordinary fouls give a free throw, exclusion fouls
  send a player out for 20 seconds (exclusion zone), three exclusions mean a
  red card and a bench player comes in, penalty fouls give a direct shot from
  the 5 m line.
- **Match flow**: four 8-minute stop-clock quarters, 30 s attack clock that
  resets to 20 s after a corner or rebound, golden goal in career, isometric
  pool view with stands only, pause menu on ESC, quit menu with saves.
- **Career**: story intro, season opponents, card packs, EN/PL text through
  `language()`, records in `save_get`/`save_set` (`line0..line6`).
- 18 sound effects (whistle, goal, shot, splash, card, menu blips); the
  runtime has a single audio voice, so there is no background music loop.

### Importing `.brv` files

- **Windows double-click**: the installer registers the `.brv` file
  association. Double-clicking a package validates it, copies it into the
  library and opens the launcher with the new game in view. The launcher
  `I` key (pad X) searches Downloads, Desktop, the exe folder and the current
  folder for loose `.brv` files and asks before importing.
- **Command line**: `bravo --import file.brv` imports one package (exit code 1
  with a message on a broken file); `bravo --import-scan [folder]` scans a
  folder tree and copies every valid package, skipping duplicates and broken
  files with a reason.
- **R36S**: `Bravo.sh` runs the scan on every start over the port folder,
  `/roms/ports`, `/roms/roms`, `/roms/downloads` and `$HOME`, so any `.brv`
  copied onto the SD card is picked up. Imported packages land in the
  writable library folder (`%LOCALAPPDATA%\Bravo\games` on Windows when the
  install folder is read-only, `games/` next to the binary on R36S).
- Existing games with the same name are only replaced when the new file
  differs; saves stay keyed by game id.

### Core sidequests (B15-B39)

- `--check --json` machine-readable validation output, palette check in
  `--check`, package size warning.
- `--self-test` (screen, input, audio, saves) and launcher startup log.
- Package metadata (`author`, `description`, `version`) read and shown,
  light scan validation of every `.brv` in the library with a visible warning
  for broken files, last-played sort.
- Collection export/import between devices, on-screen keypad for collection
  names (L1/R1, D-pad, A, B), UTF-8 file names, FAT32 case-collision warning.

### Engine

- `setEscapeOpensMenu` hook: games defining `on_escape` get ESC as the Start
  button (used by Water Polo's pause menu); `update()` returning `false`
  requests a clean quit.
- `BRAVO_SHOT_SCRIPT` test harness for deterministic scripted captures.
