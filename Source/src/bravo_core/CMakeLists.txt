add_library(bravo_core STATIC
  framebuffer.cpp
  palette.cpp
  lexer.cpp
  parser.cpp
  vm.cpp
  game_api.cpp
  json.cpp
  package.cpp
  dev_project.cpp
  save_store.cpp
  assets.cpp
  library.cpp
  localization.cpp
  atomic_write.cpp
  cover_cache.cpp
  input_map.cpp
  debug_overlay.cpp
  screenshot.cpp
  startup_timer.cpp
  crash_guard.cpp
  easyscript_docs.cpp
  suggest.cpp
  random_gen.cpp
  format_es.cpp
  launcher_log.cpp
  platform_status.cpp
  path_utf8.cpp
  palette_check.cpp
)
target_include_directories(bravo_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/include
)
target_compile_features(bravo_core PUBLIC cxx_std_17)
# bravo_core MUST NOT depend on SDL2 (see docs/05_ARCHITEKTURA.md)
