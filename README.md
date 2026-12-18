# Bravo Virtual Console

A small fantasy console from **Moron Bytes Game Studio**: a 160×120 screen,
a 256-color palette, and games written in **EasyScript** (`.es`), packaged as
`.brv` files. This repo contains the emulator/launcher (C++17 + CMake + SDL2),
the Windows and R36S (ARM64) builds, example games (including a full chess with
a 3-level bot), docs, and the installer.

Branding: *Bravo — A Moron Bytes Game Studio Product*.

## Releases

**0.1.3-beta** - current release: Water Polo, `.brv` import, core sidequests

- `releases/0.1.3/Bravo_Setup_0.1.3.exe` - Windows installer
- `releases/0.1.3/Bravo_Windows_portable_0.1.3.zip` - portable Windows build
- `releases/0.1.3/Bravo_R36S_0.1.3.zip` - R36S handheld build (ARM64) + installer
- `releases/0.1.3/Bravo_Source_0.1.3.zip` - source snapshot

On GitHub these are attached to the `v0.1.3-beta` prerelease tag; see
[RELEASE_NOTES_v0.1.3-beta.md](RELEASE_NOTES_v0.1.3-beta.md) for what changed:
the built-in **Water Polo - Road to Gold** game (7-a-side: keeper + 6 field
players and a bench, career with story, card packs, fouls, 20 s exclusions,
yellow/red cards, penalties, 30 s attack clock, 4 quarters), `.brv`
double-click import on Windows and `--import` / import key on R36S, and the
sidequest core work (palette check in `--check`, `--check --json`,
`--self-test`, launcher log, `.brv` metadata, collection export/import,
light scan validation, size warning, UTF-8 file names).

**0.1.2-beta** - Easy-Script sidequests E1-E14

- `releases/0.1.2/Bravo_Setup_0.1.2.exe` - Windows installer
- `releases/0.1.2/Bravo_Windows_portable_0.1.2.zip` - portable Windows build
- `releases/0.1.2/Bravo_R36S_0.1.2.zip` - R36S handheld build (ARM64) + installer
- `releases/0.1.2/Bravo_Source_0.1.2.zip` - source snapshot

Tag `v0.1.2-beta`, notes in [RELEASE_NOTES_v0.1.2-beta.md](RELEASE_NOTES_v0.1.2-beta.md).
Companion releases: **BravoGE 0.3.2-beta** and **Easy-Code 0.1.1-beta**.

**0.1.1-beta** - previous release, sidequests B1-B14 + R36S installer

- `releases/0.1.1/Bravo_Setup_0.1.1.exe` - Windows installer
- `releases/0.1.1/Bravo_Windows_portable_0.1.1.zip` - portable Windows build
- `releases/0.1.1/Bravo_R36S_0.1.1.zip` - R36S handheld build (ARM64) + installer
- `releases/0.1.1/Bravo_Source_0.1.1.zip` - source snapshot

See [RELEASE_NOTES_v0.1.1-beta.md](RELEASE_NOTES_v0.1.1-beta.md) (debug
overlay, screenshots, input mapping, save recovery, crash isolation, lazy
covers, `--check` on a folder of `.brv`, deterministic `--shot`, R36S
installer).

**0.1.0** — website: <https://bravo-emu.vercel.app>

- `releases/0.1.0/Bravo_Setup_0.1.0.exe` — Windows installer
- `releases/0.1.0/Bravo_Windows_portable_0.1.0.zip` — portable Windows build
- `releases/0.1.0/Bravo_R36S_0.1.0.zip` — R36S handheld build (ARM64)
- `releases/0.1.0/Bravo_Source_0.1.0.zip` — source snapshot

On GitHub these are attached to the `v0.1.0` release tag; see
[RELEASE_NOTES_v0.1.0.md](RELEASE_NOTES_v0.1.0.md) for what changed
(development mode for BravoGE projects, `--check`, `--version`, live `log()`,
sound and save handling).

**beta 1.0.0** — previous release, still in `Windows/`, `R36S/` and
`releases/` with the `beta_1.0.0` names (GitHub tag `v1.0.0-beta`).

## Development mode and command line

Bravo 0.1.0 runs a **BravoGE** project folder directly, without exporting a
`.brv` first:

```bat
bravo path\to\project            :: folder with bravo.project.json
bravo path\to\project\src\main.es  :: a script inside the project
bravo --dev path\to\project      :: the same, stated explicitly
```

- The nearest `bravo.project.json` (the folder itself or up to eight parents
  of the script) is validated: format `bravoge-project`, version 1, safe
  `entry` / `assets.palette` / `assets.sprites_dir` paths.
- The project is turned into the same in-memory `GamePackage` a `.brv`
  produces, so the VM, GameAPI, renderer and screen are shared. Bravo reads
  the palette (`assets.palette`, default `assets/palette.json`), the sprite
  sheet (`assets/sprites.png` + `assets/sprites.json`), tile maps
  (`assets/maps/*.json`) and sounds (`assets/audio/**/*.wav`, recursive;
  `play("assets/audio/win")` uses the path relative to the project root).
- Saves always live in `bravo_saves/<id>/saves.txt` in the Bravo data folder.
  A development run gets its own slot `dev.<slug>`, separate from the exported
  game's saves; a loose `.es` outside a project gets
  `dev.loose-<stem>-<hash>` (stable FNV-1a of its path).
- A folder without `bravo.project.json` is an error, unless it has a
  `manifest.json` (a gallery/package-style folder: `examples/tiny_garden`,
  `star_dodger`, `brick_buster`, `simple_chess`); a bad manifest or palette
  names the file; a missing palette, a half sprite pair or an unreadable asset
  is a warning on stderr and the game still starts.
- The window title ends with `— Bravo (dev)` (`.brv` packages show
  `<title> — Bravo`). Stdout notes: `Bravo: tryb deweloperski: ...`,
  `Bravo: paleta: ...`, `Bravo: sprite'y: ...`, `Bravo: mapy: N`,
  `Bravo: dzwieki: N`, `Bravo: zapisy: bravo_saves/<id>/saves.txt`.

Command-line tools (no window opens):

```bat
bravo --version                  :: Bravo 0.1.3 - A Moron Bytes Game Studio Product
bravo --check game.brv           :: validate a package
bravo --check path\to\project    :: validate a BravoGE project
bravo --check path\to\folder     :: validate every .brv in a folder (B2)
bravo --check examples\tiny_garden  :: validate a manifest.json folder game (E4)
bravo --check loose.es           :: validate a loose script
bravo --shot out.ppm game.brv --steps=N   :: headless, deterministic PPM frame capture
bravo --format script.es         :: print the canonical EasyScript formatting (E6)
bravo --format script.es --write :: rewrite the file atomically (Bravo: zapisano ...)
```

Environment variables: `BRAVO_TIMING=1` prints startup timings
(`Bravo: start launcher: ...`), `BRAVO_MEMORY=1` prints cover cache and memory
numbers (`Bravo: pamiec: ...`), `BRAVO_DEBUG=1` starts a game with the F3
overlay on, `BRAVO_LANG=pl|en` picks the CLI message language,
`BRAVO_INSTR_LIMIT=N` overrides the per-call instruction budget,
`BRAVO_PROFILE=1` prints the VM profile after `--shot`
(`Bravo: profile: instr=... evals=... stmts=... calls=... builtins=...
max_depth=...`), `BRAVO_SEED=N` fixes the `--shot` random seed (default 77).

`--check` validates the structure, palette, sprite sheet, tile maps, WAV files
(parsed without an audio device) and the EasyScript itself. Exit code 0 means
ready to run, 1 means at least one problem; errors use the located format
`Bravo: <file>:<line>:<col> — <message>` with an optional
`. Czy chodzilo o "name"?` hint for typos (edit distance <= 2). `--check` and
`--shot` never write save files.

The EasyScript reference, grammar and built-in audit are generated from the
runtime tables into `Source/docs/` by `bravo_reference` (`--write docs`,
`--check docs`); `reference_test` fails when the committed copies are stale.
Parser and VM limits (nesting 128, array literal 10000, call args/params 32,
recursion 256, 1,000,000 instructions per call, 1,000,000-character strings)
report normal script errors with the limit value instead of crashing.

`log("...")` lines are printed live as `Bravo: log: <text>` on stdout. Sound
slots are registered even when no audio device opens (`Bravo: dzwiek
niedostepny (...) - gra bez dzwieku`), and a bad WAV is reported as `Bravo:
dzwiek "<member>": nieprawidlowy plik WAV`.

On Windows `bravo.exe` is a console-subsystem program so the CLI flags print
and return exit codes straight to the shell; when a game or the launcher is
opened by double-clicking, Bravo hides the console window it was given.

Development mode is what **BravoGE** 0.1.0
(<https://github.com/g33k-dev-yt/bravoge>) uses for its live preview: Run / F5
starts `bravo.exe <project>/src/main.es` from the project folder and shows the
runtime's output and located errors in its Log and Problems panels.

## Playing (0.1.3)

- Launcher: `T` cycles sorting (A-Z / Z-A / last played), search, sort and the
  open shelf are remembered in `bravo_data/launcher_state.json`, an empty
  library shows the real `games\` path it looked in.
- In game: `F3` toggles the debug overlay (FPS, instructions, memory), `F12`
  (or `L1+R1` on a pad) saves `bravo_data/screenshots/shot_NNNN.ppm`.
  A game crash is isolated: Bravo shows the error code and returns to the
  launcher.
- `bravo_data/input.json` remaps keyboard keys per button (up, down, left,
  right, a, b, start, select -> list of key names); a bad file is reported and
  the defaults stay. See `Windows/README.txt` for the format and key names.
- Saves are written atomically (`saves.txt` via temp file), `.bak` is kept, a
  damaged `saves.txt` is copied to `saves.txt.corrupt` and recovered from the
  backup. Playtime is measured in milliseconds and saved immediately. Since
  0.1.2 the file is versioned (`!bravo-save v2`, tabs/newlines/backslashes
  escaped); v1 files still load.
- Covers are decoded lazily (cache of 12) instead of all at once.
- Importing games: double-click a `.brv` file on Windows (installer registers
  the file association) - Bravo validates it, copies it into the library and
  opens the launcher. From a shell: `bravo --import file.brv` and
  `bravo --import-scan folder` (R36S `Bravo.sh` runs the scan on every start).
  In the launcher `I` (pad X) looks for loose `.brv` files in Downloads,
  Desktop, the exe folder and the current folder and asks before importing.
  When the exe folder is read-only (Program Files), imported games go to
  `%LOCALAPPDATA%\Bravo\games`; R36S scans `/roms/ports`, `/roms/roms`,
  `/roms/downloads` and the home folder.

## Build

Windows (Ninja + LLVM-MinGW or any C++17 toolchain):

```bat
cd Source
cmake -B build -G Ninja
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

R36S (cross-compile in WSL Debian):

```bash
cd Source
cmake --preset r36s   # or: cmake -B build-r36s --toolchain cmake/aarch64-linux-gnu.cmake
cmake --build build-r36s -j4
```

## Layout

- `Source/` — emulator core (`bravo_core` has no SDL/miniz deps; includes the
  development-project loader), SDL platform layer, launcher, example games,
  tools, tests (`dev_project_test`, `cli_test`, `reference_test`,
  `easyscript_sidequests_test` run by CTest), generated EasyScript docs in
  `Source/docs/`
- `Windows/` - Windows release folder (0.1.3 binaries and README)
- `R36S/` - R36S release folder (0.1.3 ARM64 binary, `Bravo.sh`, installer,
  `SHA256SUMS`, `VERSION`; `INSTALL_R36S.md` has setup steps)
- `releases/0.1.0/`, `releases/0.1.1/`, `releases/0.1.2/`, `releases/0.1.3/` - release archives
- `installer/` - NSIS installer script (`bravo.nsi`; `BRAVO_EXE` /
  `BRAVO_README` defines point it at a fresh build) and the R36S installer
  (`installer/r36s/install_bravo_r36s.sh`: install, upgrade, verify, rollback,
  status, uninstall; SHA-256 checked, keeps saves/settings/own `.brv`)
- `Bravo_Emulator_Pack/` — authoritative project docs
- `website/` — project website (static, deployed to Vercel)

## Games

- **Water Polo — Road to Gold** — 7-a-side water polo (red-capped keeper,
  6 field players and a bench of substitutes): career season with story, card
  packs and squad building, fouls, 20 s exclusions, yellow/red cards and
  penalties, 30 s attack clock, 4 quarters and a golden goal on career ties.
  Isometric pool, EN/PL UI, keyboard and gamepad.
- **Simple Chess** — full rules (castling, en passant, promotion), 3 bot levels
  (negamax + alpha-beta + quiescence search with piece-square tables and pawn
  structure), 2-player and bot-vs-bot modes, EN/PL UI.
- **Tiny Garden, Star Dodger, Brick Buster** — small bilingual demos.

Console facts: 160×120 framebuffer, 256-color indexed palette, `.brv` ZIP
packages, `instr_limit` in the manifest declares a game's per-frame budget.
