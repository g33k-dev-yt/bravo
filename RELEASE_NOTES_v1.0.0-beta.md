# Bravo Virtual Console — beta 1.0.0

A tiny fantasy console: **160×120**, **256 colors**, games written in
**EasyScript** and shipped as `.brv` packages.

Website: <https://bravo-emu.vercel.app>

## Downloads

| Platform | File | Notes |
| --- | --- | --- |
| Windows | `Bravo_Setup_beta_1.0.0.exe` | Installer, shortcuts, keeps saves on uninstall |
| Windows | `Bravo_Windows_portable_beta_1.0.0.zip` | No install needed |
| R36S | `Bravo_R36S_beta_1.0.0.zip` | ARM64; see `INSTALL_R36S.md` inside |
| Source | `Bravo_Source_beta_1.0.0.zip` | C++17 · CMake · SDL2 |

## What's in the box

- **Simple Chess** — full rules (castling, en passant, promotion), three bot
  levels built on negamax + alpha-beta + quiescence search, piece-square
  tables, pawn structure, killer moves. 2-player and bot-vs-bot modes.
- **Tiny Garden**, **Star Dodger**, **Brick Buster** — small bilingual games.
- Launcher with cover grid, custom collections, search, playtime tracking and
  full keyboard / mouse / gamepad input.
- English and Polish UI everywhere.

## Notes

- Saves live in `bravo_saves\` and launcher settings in
  `bravo_data\launcher_state.json`, both next to the executable.
- A game can declare its own per-frame instruction budget in
  `manifest.json` (`"instr_limit"`); Simple Chess uses 12,000,000 so the
  search never hits the console's default safety cap.
- R36S builds are cross-compiled with `aarch64-linux-gnu-g++`; the CLI is
  `bravo <game.brv>` or launch via the included `Bravo.sh`.

Known limits: R36S performance is verified under qemu, not on physical
hardware. Bundled art is the built-in 8-bit sprite set.
