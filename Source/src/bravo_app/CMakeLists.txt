add_executable(bravo
  main.cpp
  game_runner.cpp
  launcher.cpp
)
target_link_libraries(bravo PRIVATE bravo_core bravo_platform_sdl SDL2::SDL2)
if(TARGET SDL2::SDL2main)
  target_link_libraries(bravo PRIVATE SDL2::SDL2main)
endif()
target_compile_features(bravo PRIVATE cxx_std_17)
# On Linux SDL's main shim expects a normal main(); we provide SDL_main,
# so tell SDL we handle main ourselves.
if(NOT WIN32)
  target_compile_definitions(bravo PRIVATE SDL_MAIN_HANDLED)
endif()
if(WIN32)
  set_target_properties(bravo PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
