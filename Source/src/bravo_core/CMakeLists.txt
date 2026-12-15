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
)
target_include_directories(bravo_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/include
)
target_compile_features(bravo_core PUBLIC cxx_std_17)
# bravo_core MUST NOT depend on SDL2 (see docs/05_ARCHITEKTURA.md)
