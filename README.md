# Bravo Virtual Console

A small fantasy console from **Moron Bytes Game Studio**: a 160×120 screen,
a 256-color palette, and games written in **EasyScript** (`.es`), packaged as
`.brv` files. This repo contains the emulator/launcher (C++17 + CMake + SDL2),
the Windows and R36S (ARM64) builds, example games (including a full chess with
a 3-level bot), docs, and the installer.

Branding: *Bravo — A Moron Bytes Game Studio Product*.

## Releases

**beta 1.0.0** — website: <https://bravo-emu.vercel.app>

- `Bravo_Setup_beta_1.0.0.exe` — Windows installer
- `Bravo_Windows_portable_beta_1.0.0.zip` — portable Windows build
- `Bravo_R36S_beta_1.0.0.zip` — R36S handheld build (ARM64)
- `Bravo_Source_beta_1.0.0.zip` — source snapshot

On GitHub these are attached to the `v1.0.0-beta` release tag.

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

- `Source/` — emulator core (`bravo_core` has no SDL/miniz deps), SDL platform layer, launcher, example games, tools
- `Windows/` — Windows release folder
- `R36S/` — R36S release folder (`INSTALL_R36S.md` has setup steps)
- `installer/` — NSIS installer script (`bravo.nsi`)
- `Bravo_Emulator_Pack/` — authoritative project docs
- `website/` — project website (static, deployable to Vercel)

## Games

- **Simple Chess** — full rules (castling, en passant, promotion), 3 bot levels
  (negamax + alpha-beta + quiescence search with piece-square tables and pawn
  structure), 2-player and bot-vs-bot modes, EN/PL UI.
- **Tiny Garden, Star Dodger, Brick Buster** — small bilingual demos.

Console facts: 160×120 framebuffer, 256-color indexed palette, `.brv` ZIP
packages, `instr_limit` in the manifest declares a game's per-frame budget.
