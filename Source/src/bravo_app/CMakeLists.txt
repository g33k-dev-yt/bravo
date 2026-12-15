add_executable(bravo
  main.cpp
  game_runner.cpp
  game_loader.cpp
  launcher.cpp
)
target_link_libraries(bravo PRIVATE bravo_core bravo_platform_sdl SDL2::SDL2)
target_compile_definitions(bravo PRIVATE BRAVO_VERSION="${PROJECT_VERSION}")
if(TARGET SDL2::SDL2main)
  target_link_libraries(bravo PRIVATE SDL2::SDL2main)
endif()
target_compile_features(bravo PRIVATE cxx_std_17)
# On Linux SDL's main shim expects a normal main(); we provide SDL_main,
# so tell SDL we handle main ourselves.
if(NOT WIN32)
  target_compile_definitions(bravo PRIVATE SDL_MAIN_HANDLED)
endif()
# Windows: bravo.exe stays a console-subsystem program so `--check`, `--version`
# and `--shot` print straight to the shell, return a real exit code and can be
# scripted. When the launcher or a game is opened by double-clicking, main.cpp
# hides the console window it was given (only when no shell owns it).
