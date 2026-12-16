cmake_minimum_required(VERSION 3.16)
project(Bravo VERSION 0.1.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

enable_testing()

# --- SDL2 via FetchContent ---
# SDL2 release-2.30.12, license: zlib (see README.md / THIRD_PARTY.md)
option(BRAVO_FETCH_SDL2 "Fetch SDL2 via FetchContent" ON)

find_package(SDL2 CONFIG QUIET)
if(NOT SDL2_FOUND)
  if(NOT BRAVO_FETCH_SDL2)
    message(FATAL_ERROR "SDL2 not found. Install SDL2 or enable BRAVO_FETCH_SDL2.")
  endif()
  include(FetchContent)
  FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-2.30.12
    GIT_SHALLOW TRUE
  )
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(SDL2)
  # Normalize target names: FetchContent provides SDL2::SDL2-static / SDL2
  if(TARGET SDL2::SDL2-static AND NOT TARGET SDL2::SDL2)
    add_library(SDL2::SDL2 ALIAS SDL2::SDL2-static)
  endif()
endif()

# --- miniz (ZIP) via FetchContent: MIT, single-file C library ---
include(FetchContent)
FetchContent_Declare(
  miniz
  GIT_REPOSITORY https://github.com/richgel999/miniz.git
  GIT_TAG 3.1.2
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(miniz)
if(TARGET miniz AND NOT TARGET bravo_miniz)
  add_library(bravo_miniz ALIAS miniz)
elseif(NOT TARGET bravo_miniz)
  # Fallback if upstream CMake target differs: build the amalgamated sources ourselves.
  add_library(bravo_miniz STATIC ${miniz_SOURCE_DIR}/miniz.c)
  target_include_directories(bravo_miniz PUBLIC ${miniz_SOURCE_DIR})
endif()

add_subdirectory(src/bravo_core)
add_subdirectory(src/bravo_platform_sdl)
add_subdirectory(src/bravo_app)
add_subdirectory(tools)
add_subdirectory(tests)
