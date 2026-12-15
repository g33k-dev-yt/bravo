# Bravo Virtual Console

A small fantasy console from **Moron Bytes Game Studio**: a 160×120 screen,
a 256-color palette, and games written in **EasyScript** (`.es`), packaged as
`.brv` files. This repo contains the emulator/launcher (C++17 + CMake + SDL2),
the Windows and R36S (ARM64) builds, example games (including a full chess with
a 3-level bot), docs, and the installer.

Branding: *Bravo — A Moron Bytes Game Studio Product*.

## Releases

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
- A folder without `bravo.project.json` is an error; a bad manifest or palette
  names the file; a missing palette, a half sprite pair or an unreadable asset
  is a warning on stderr and the game still starts.
- The window title ends with `— Bravo (dev)` (`.brv` packages show
  `<title> — Bravo`). Stdout notes: `Bravo: tryb deweloperski: ...`,
  `Bravo: paleta: ...`, `Bravo: sprite'y: ...`, `Bravo: mapy: N`,
  `Bravo: dzwieki: N`, `Bravo: zapisy: bravo_saves/<id>/saves.txt`.

Command-line tools (no window opens):

```bat
bravo --version                  :: Bravo 0.1.0 - A Moron Bytes Game Studio Product
bravo --check game.brv           :: validate a package
bravo --check path\to\project    :: validate a BravoGE project
bravo --check loose.es           :: validate a loose script
bravo --shot out.ppm game.brv --steps=N   :: headless PPM frame capture
```

`--check` validates the structure, palette, sprite sheet, tile maps, WAV files
(parsed without an audio device) and the EasyScript itself. Exit code 0 means
ready to run, 1 means at least one problem; errors keep the located format
`Bravo: <file>:<line>:<col> — <message>`. `--check` and `--shot` never write
save files.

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
  tools, tests (`dev_project_test`, `cli_test` run by CTest)
- `Windows/` — beta 1.0.0 Windows release folder (untouched by 0.1.0)
- `R36S/` — beta 1.0.0 R36S release folder (`INSTALL_R36S.md` has setup steps)
- `releases/0.1.0/` — the 0.1.0 Windows, R36S and source archives
- `installer/` — NSIS installer script (`bravo.nsi`; `BRAVO_EXE` /
  `BRAVO_README` defines point it at a fresh build)
- `Bravo_Emulator_Pack/` — authoritative project docs
- `website/` — project website (static, deployed to Vercel)

## Games

- **Simple Chess** — full rules (castling, en passant, promotion), 3 bot levels
  (negamax + alpha-beta + quiescence search with piece-square tables and pawn
  structure), 2-player and bot-vs-bot modes, EN/PL UI.
- **Tiny Garden, Star Dodger, Brick Buster** — small bilingual demos.

Console facts: 160×120 framebuffer, 256-color indexed palette, `.brv` ZIP
packages, `instr_limit` in the manifest declares a game's per-frame budget.
