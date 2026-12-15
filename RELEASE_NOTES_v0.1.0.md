# Bravo Virtual Console — 0.1.0

A tiny fantasy console: **160×120**, **256 colors**, games written in
**EasyScript** and shipped as `.brv` packages. Version 0.1.0 adds the
development mode for **BravoGE** projects and the command-line checks that
make the runtime usable from an editor, a script or CI.

Website: <https://bravo-emu.vercel.app>

## Downloads

| Platform | File | Notes |
| --- | --- | --- |
| Windows | `Bravo_Setup_0.1.0.exe` | Installer, shortcuts, keeps saves on uninstall |
| Windows | `Bravo_Windows_portable_0.1.0.zip` | No install needed |
| R36S | `Bravo_R36S_0.1.0.zip` | ARM64 build of 0.1.0; see `INSTALL_R36S.md` inside |
| Source | `Bravo_Source_0.1.0.zip` | C++17 · CMake · SDL2 |

All four are in `releases/0.1.0/` in this repository and attached to the
GitHub release `v0.1.0`.

## What's new in 0.1.0

### Development mode: run a BravoGE project folder directly

No `.brv` export needed while working on a game:

```bat
bravo path\to\project            :: folder with bravo.project.json
bravo path\to\project\src\main.es  :: a script inside the project
bravo --dev path\to\project      :: the same, stated explicitly
```

- Bravo walks up from the script (up to eight parent folders) to the nearest
  `bravo.project.json`, validates the manifest (format `bravoge-project`,
  version 1, safe entry / palette / sprite paths) and turns the project into
  the **same in-memory `GamePackage`** a `.brv` produces. The VM, the GameAPI,
  the renderer and the screen do not know where the game came from.
- Read from the project: palette (`assets.palette`, default
  `assets/palette.json`), sprite sheet (`assets/sprites.png` +
  `assets/sprites.json`), tile maps (`assets/maps/*.json`), sounds
  (`assets/audio/**/*.wav`, recursive, member names relative to the project
  root - `play("assets/audio/win")` works exactly as in a package).
- Saves always go to `bravo_saves/<id>/saves.txt` in the Bravo data folder. A
  development run uses its own slot **`dev.<slug>`**, so it never touches the
  saves of the exported game. A loose `.es` outside any project gets
  `dev.loose-<stem>-<hash>` (stable FNV-1a hash of its path).
- A folder without `bravo.project.json` is reported as an error; an invalid
  manifest or palette names the file; a missing palette, a half sprite pair or
  an unreadable asset becomes a warning on stderr and the game still starts.
- The window title ends with `— Bravo (dev)` for project and loose runs
  (`<title> — Bravo` for `.brv` packages).
- Diagnostics on stdout (and therefore in BravoGE's Log tab):
  `Bravo: tryb deweloperski: projekt "<name>" (<folder>)`, `Bravo: paleta: N
  kolorow (...)`, `Bravo: sprite'y: ...`, `Bravo: mapy: N`, `Bravo: dzwieki:
  N`, `Bravo: zapisy: bravo_saves/<id>/saves.txt`.

### `--check`: validate without opening a window

```bat
bravo --check game.brv
bravo --check path\to\project
bravo --check path\to\project\src\main.es
bravo --check loose.es
```

Checks the package / project structure, palette, sprite sheet, tile maps, WAV
files (parsed without an audio device) and the EasyScript itself (lexer,
parser, top-level code). Exit code **0** = ready to run, **1** = at least one
problem. Located errors keep the runtime format the editor already
understands:

```text
Bravo: C:\Games\space\src\main.es:3:9 — nieznany znak '?'
```

and a failed check ends with `Bravo: sprawdzono "<title>" - N problem(ow)`
(a clean one with `brak bledow, gra gotowa do uruchomienia`). `--check` never
writes save files.

### `--version`

`bravo --version` (or `-v`) prints
`Bravo 0.1.0 - A Moron Bytes Game Studio Product`.

### Runtime behaviour

- `log("...")` lines are now printed **live** to stdout as
  `Bravo: log: <text>`, so BravoGE shows them in the Log tab while the game
  runs (also in `--check` and `--shot`).
- Sound slots are registered even when no audio device opens
  (`Bravo: dzwiek niedostepny (...) - gra bez dzwieku` on stdout): `play()`
  finds its sound and stays silent instead of reporting an unknown sound. A
  bad WAV file is reported per member: `Bravo: dzwiek "<member>":
  nieprawidlowy plik WAV`.
- The framebuffer is cleared to the palette's index 0 for every kind of game;
  a loose script now also gets a save store; sprite and map problems are
  reported on stderr with the member name.
- **Windows executable:** `bravo.exe` is a console-subsystem program, so
  `--check`, `--version` and `--shot` print straight to the shell and return a
  real exit code (scriptable, pipe-friendly). When the launcher or a game is
  started by double-clicking, Bravo hides the console window Windows gave it
  and shows only the game; a console shared with a terminal is left alone.
- `--shot out.ppm <game> [--steps=N]` accepts a `.brv`, a project folder or a
  loose script, with sprites, maps and palette attached.

## BravoGE 0.1.0

Released the same day: **BravoGE — A Moron Bytes Game Studio Product** 0.1.0
with the EasyScript editor (syntax colouring, smart indentation, Ctrl+/
comments) and live preview in the real Bravo runtime (Run / Stop, Log and
Problems). Its preview uses the development mode described above.
<https://github.com/g33k-dev-yt/bravoge/releases/tag/v0.1.0>

## What's in the box (unchanged games)

- **Simple Chess** — full rules (castling, en passant, promotion), three bot
  levels built on negamax + alpha-beta + quiescence search, 2-player and
  bot-vs-bot modes.
- **Tiny Garden**, **Star Dodger**, **Brick Buster** — small bilingual games.
- Launcher with cover grid, collections, search, playtime tracking and
  keyboard / mouse / gamepad input. English and Polish UI everywhere.

## Checks run for this release

- Windows build (LLVM-MinGW, Ninja, Release): CTest **13/13 suites pass**,
  including the new `dev_project_test` (manifest validation, project discovery
  around a script, project folder → `GamePackage`, dev save slots) and
  `cli_test`, which runs the real `bravo.exe` for `--version`, `--check` and
  `--shot` on a `.brv`, a project folder, a script inside it and a loose
  script, plus the error paths (missing manifest, missing file, broken script
  with file:line:column, bad WAV).
- R36S ARM64 cross-build (`aarch64-linux-gnu-g++`): the same **13/13 suites
  pass** under `qemu-aarch64`.
- Headless comparison: a project folder in development mode and the same files
  packed as `.brv` give **pixel-identical frames** for Tiny Garden, Star Dodger
  and Brick Buster (palette, sprite sheet and tile map included).
- A real run (headless SDL drivers) of a loose script printed
  `Bravo: log: ...` live and wrote `bravo_saves/dev.loose-.../saves.txt`;
  `--check` and `--shot` wrote no save files.

Known limits: R36S performance and controls are still verified under qemu, not
on physical hardware.

## Notes

- Saves live in `bravo_saves\` and launcher settings in
  `bravo_data\launcher_state.json`, both next to the executable.
- A game can declare its own per-frame instruction budget in `manifest.json`
  (`"instr_limit"`); Simple Chess uses 12,000,000 so the search never hits the
  console's default safety cap.
