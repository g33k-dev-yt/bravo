add_library(bravo_platform_sdl STATIC
  sdl_window.cpp
  zip_reader.cpp
  package_loader.cpp
  sdl_audio.cpp
  png_loader.cpp
  game_library.cpp
  ui_canvas.cpp
  memory_info.cpp
)
target_include_directories(bravo_platform_sdl PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/include
)
target_link_libraries(bravo_platform_sdl PUBLIC bravo_core SDL2::SDL2 bravo_miniz)
if(WIN32)
  target_link_libraries(bravo_platform_sdl PUBLIC psapi)
endif()
target_compile_features(bravo_platform_sdl PUBLIC cxx_std_17)
