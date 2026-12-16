# Bravo Virtual Console - 0.1.2-beta

Bravo 0.1.2 is the Easy-Script polish release: fourteen sidequests (E1-E14)
that make the language reference generated from the runtime, errors located
with typo hints, limits report clean errors instead of crashing, scripts
format deterministically, randomness is seeded and saves are versioned.

Website: <https://bravo-emu.vercel.app>

Companion releases: **BravoGE 0.3.2-beta** (same unknown-function wording and
"did you mean" hint as the runtime, refreshed bundled Easy-Code) and
**Easy-Code 0.1.1-beta** (same lint wording and formatter rules).

## Downloads

| Platform | File | Notes |
| --- | --- | --- |
| Windows | `Bravo_Setup_0.1.2.exe` | Installer, shortcuts, keeps saves on uninstall |
| Windows | `Bravo_Windows_portable_0.1.2.zip` | No install needed |
| R36S | `Bravo_R36S_0.1.2.zip` | ARM64 build + `install_bravo_r36s.sh`; see `INSTALL_R36S.md` inside |
| Source | `Bravo_Source_0.1.2.zip` | C++17 - CMake - SDL2 |

All four are in `releases/0.1.2/` in this repository and attached to the
GitHub prerelease `v0.1.2-beta`. Every package has its SHA-256 listed in
`website/releases/sha256.txt` (the site shows the same values).

## What's new in 0.1.2-beta

### EasyScript reference, grammar and audit (E1, E11, E14)

- **Generated reference (E1):** `bravo_reference` writes
  `Source/docs/EASYSCRIPT_REFERENCE.md`, `BUILTIN_AUDIT.md` and
  `EASYSCRIPT_GRAMMAR.md` straight from the runtime tables (`lexer.cpp`,
  `game_api.cpp`, `input.h`, `parser.cpp`, `grammar.h`). The committed copies
  must match the generator byte for byte: `bravo_reference --check docs`
  reports drift and `reference_test` fails the build if the docs are stale.
  Use `bravo_reference --write docs` to refresh them.
- **Grammar derived from the parser (E11):** operator precedence, unary and
  compound-assignment tokens, the keyword list and every parser/VM limit are
  printed from the same tables `parser.cpp` reads, so the doc cannot drift
  from the parser.
- **Built-in naming audit (E14):** all 20 built-ins have a complete spec row
  (signature, category, return value, summary, naming verdict) in
  `BUILTIN_AUDIT.md`. Three names are documented as kept for compatibility:
  `camera` (noun as setter), `play` / `stop_audio` (asymmetric pair) and
  `language` (getter without `get_`). No name was renamed, so existing
  scripts keep working.

### Errors and positions (E2, E3, E8)

- **Located errors everywhere:** lexer, parser and runtime errors use
  `Bravo: <file>:<line>:<col> — <message>` with the exact 1-based position of
  the offending token. Frame callback errors keep the location first:
  `<file>:<line>:<col> — blad wykonania w draw(): <message>`.
- **Typo hints:** unknown variables, unknown functions, unknown built-ins,
  buttons, sounds, sprites and maps suggest the closest real name when it is
  at edit distance 2 or less: `. Czy chodzilo o "player_x"?` (ASCII Polish,
  same threshold and tie-break in Bravo, BravoGE and Easy-Code).
- **Operators and limits point at the statement:** the instruction-limit
  error reports the statement whose loop ran out of budget, not whichever
  expression token happened to trip it.
- **Clear limit errors:** division/modulo by zero, wrong argument counts,
  out-of-range array indexes, non-array `for..in`, type mismatches and
  oversized strings all name the value types involved.
- **Drift tests (E3):** BravoGE's linter and Easy-Code parse the keyword and
  built-in tables from the Bravo runtime sources; changing a name or the
  wording without updating both fails their tests.

### Formatter (E6)

- **`bravo --format <file>`** prints the canonical form. **`--write`** replaces
  the file atomically and prints `Bravo: zapisano <path>`.
- The rules are the same as **Format document** in Easy-Code: 4-space indent
  driven by `{`/`}`, `}` dedents before its line, spaces around binary
  operators, unary signs attached, `name(` for calls and `if (`/`while (` for
  keywords, `, ` and no spaces inside brackets, `;` attached to the previous
  statement, comments and strings untouched, CRLF normalised to LF, runs of
  blank lines collapsed, final newline. Formatting is idempotent and all four
  `examples/` scripts are already formatted.
- The formatter closes the input file before replacing it, so `--write` also
  works on Windows where an open file cannot be moved.

### Examples gallery and instruction budget (E4, E5)

- **Gallery (E4):** `examples/tiny_garden`, `star_dodger`, `brick_buster` and
  `simple_chess` each have a `manifest.json` (plus `src/main.es` and their
  assets) and load straight as folder games:
  `bravo --check examples/<name>` passes for all four. The loader reads
  `manifest.json` when a folder has no `bravo.project.json`.
- **Budget test (E5):** the instruction budget is per call, so a busy
  callback keeps running across frames while a runaway loop stops with
  `przekroczono limit instrukcji (N); mozliwa nieskonczona petla`. The
  manifest `instr_limit` (1000..40000000, default 1,000,000) and
  `BRAVO_INSTR_LIMIT=N` still override the VM default.

### Lexer, limits and VM profile (E7, E9, E10)

- **Lexer edge cases (E7):** tested unterminated strings, a backslash at the
  end of a line, non-ASCII characters (rejected with
  `nieznany znak: dozwolone jest tylko ASCII (kod N)`), CRLF, tabs, comments
  at EOF, `#` inside strings, `;` separators, numbers, maximal-munch
  operators and a stray `!`.
- **Limits instead of crashes (E10):** expression nesting and block nesting
  are counted separately and each stops at 128; array literals at 10000
  items, calls at 32 arguments, functions at 32 parameters, user call depth
  at 256, concatenated strings at 1,000,000 characters. Every case is a
  normal parse/runtime error with the limit value, not a stack overflow.
- **VM profile (E9):** the VM keeps cheap counters (instructions, expression
  evaluations, statements, calls, built-in calls, maximum call depth). Setting
  `BRAVO_PROFILE=1` prints one line after a `--shot` run:
  `Bravo: profile: instr=... evals=... stmts=... calls=... builtins=...
  max_depth=...`. `isBuiltinName()` is cached instead of rebuilding the name
  list on every call.

### Seeded randomness and versioned saves (E12, E13)

- **Seeded randomness (E12):** a single `RandomGen` drives `random()`,
  `random_seed()` and `--shot`. The same seed always produces the same
  sequence (`random_seed(n)` restarts it, and `--shot` uses seed 77 unless
  `BRAVO_SEED=<decimal u32>` is set). A broken `BRAVO_SEED` is ignored.
- **Save format v2 (E13):** `saves.txt` starts with `!bravo-save v2` and
  escapes tabs, newlines, carriage returns and backslashes in string values,
  so player names and other text survive a round trip. Version 1 files still
  load unchanged, and a file with an unknown version is treated as damaged:
  the good lines are kept, the file is copied to `saves.txt.corrupt` and the
  backup `saves.txt.bak` is restored when present.

## Tests

- Bravo: 16/16 CTest targets on Windows x64 (`bravo_core_test`,
  `easyscript_test`, `reference_test`, `easyscript_sidequests_test`,
  `package_test`, `package_zip_test`, `saves_audio_test`, `assets_test`,
  `gamepad_test`, `expansions_test`, `localization_test`, `library_test`,
  `sidequests_test`, `logo_test`, `dev_project_test`, `cli_test`).
- Bravo ARM64 (R36S cross-build, `qemu-aarch64-static`): 15/15 core and
  sidequest tests pass (the CLI test drives the Windows executable and is not
  part of the ARM64 script).
- BravoGE 0.3.2: 13/13 CTest targets pass. Easy-Code 0.1.1: 5/5 tests pass.
- Not verified on a physical R36S (no device available) or on a Linux/macOS
  desktop.

## Compatibility

- Scripts written for 0.1.x keep working; no EasyScript keyword, built-in or
  operator changed.
- Save files from 0.1.0/0.1.1 load; the first save rewrites them in v2.
- Error text now uses the em dash separator ` — ` location form on all
  paths; tools that parse Bravo output should accept the
  `<file>:<line>:<col> — <message>` shape. BravoGE 0.3.2-beta and Easy-Code
  0.1.1-beta accept both the old wrapper-first and the new location-first
  shapes.
