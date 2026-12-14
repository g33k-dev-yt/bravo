# Third-party dependencies — Bravo

| Library | Version | License | How it's obtained |
|---|---|---|---|
| SDL2 (libsdl-org/SDL) | release-2.30.12 | zlib License | CMake FetchContent (git tag), built statically (`SDL_SHARED=OFF`) |
| miniz (richgel999/miniz) | 3.1.2 | MIT License | CMake FetchContent (git tag); ZIP read/write for `.brv`, used only in `bravo_platform_sdl` |

ZIP choice rationale (docs/05_ARCHITEKTURA.md §5): single-file C library, MIT,
plain C (gcc/clang/MSVC), no other dependencies; suitable for Windows + Linux ARM64 (R36S).
`bravo_core` does not link miniz — ZIP access stays in the platform layer.
