# Tests rely on assert(); Release builds define NDEBUG which would compile every
# check away, turning the suite into a no-op. Keep assertions on here.
add_compile_options(-UNDEBUG)

add_executable(bravo_core_test test_framebuffer.cpp)
target_link_libraries(bravo_core_test PRIVATE bravo_core)
add_test(NAME bravo_core_test COMMAND bravo_core_test)

add_executable(easyscript_test test_easyscript.cpp)
target_link_libraries(easyscript_test PRIVATE bravo_core)
add_test(NAME easyscript_test COMMAND easyscript_test)

# Bravo 0.1.2-beta Easy-Script sidequests: E1/E11/E14 generated docs stale check
# and table coverage.
add_executable(reference_test test_reference.cpp)
target_link_libraries(reference_test PRIVATE bravo_core)
target_compile_definitions(reference_test PRIVATE
  BRAVO_VERSION="${PROJECT_VERSION}"
  BRAVO_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME reference_test COMMAND reference_test)

# Bravo 0.1.2-beta Easy-Script sidequests: E2/E4/E5/E6/E7/E8/E9/E10/E12/E13.
add_executable(easyscript_sidequests_test test_easyscript_sidequests.cpp)
target_link_libraries(easyscript_sidequests_test PRIVATE bravo_core)
target_compile_definitions(easyscript_sidequests_test PRIVATE
  BRAVO_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME easyscript_sidequests_test COMMAND easyscript_sidequests_test)

add_executable(package_test test_package.cpp)
target_link_libraries(package_test PRIVATE bravo_core)
add_test(NAME package_test COMMAND package_test)

add_executable(package_zip_test test_package_zip.cpp)
target_link_libraries(package_zip_test PRIVATE bravo_platform_sdl bravo_miniz)
add_test(NAME package_zip_test COMMAND package_zip_test)

add_executable(saves_audio_test test_saves_audio.cpp)
target_link_libraries(saves_audio_test PRIVATE bravo_platform_sdl bravo_miniz)
add_test(NAME saves_audio_test COMMAND saves_audio_test)

add_executable(assets_test test_assets.cpp)
target_link_libraries(assets_test PRIVATE bravo_platform_sdl bravo_miniz)
add_test(NAME assets_test COMMAND assets_test)

add_executable(gamepad_test test_gamepad.cpp)
target_include_directories(gamepad_test PRIVATE ${CMAKE_SOURCE_DIR}/src/bravo_platform_sdl)
target_link_libraries(gamepad_test PRIVATE bravo_core)
add_test(NAME gamepad_test COMMAND gamepad_test)

add_executable(expansions_test test_expansions.cpp)
target_link_libraries(expansions_test PRIVATE bravo_core)
add_test(NAME expansions_test COMMAND expansions_test)

add_executable(localization_test test_localization.cpp)
target_link_libraries(localization_test PRIVATE bravo_core)
add_test(NAME localization_test COMMAND localization_test)


add_executable(import_test test_import.cpp)
target_link_libraries(import_test PRIVATE bravo_platform_sdl bravo_miniz)
target_compile_definitions(import_test PRIVATE BRAVO_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME import_test COMMAND import_test)
add_executable(library_test test_library.cpp)
target_link_libraries(library_test PRIVATE bravo_core)
add_test(NAME library_test COMMAND library_test)

# Bravo 0.1.1-beta sidequests: atomic writes, save recovery, playtime, view
# persistence, input mapping, lazy cover cache, debug overlay, PPM screenshots,
# startup timer and the crash barrier.
add_executable(sidequests_test test_sidequests.cpp)
target_link_libraries(sidequests_test PRIVATE bravo_core bravo_platform_sdl bravo_miniz)
add_test(NAME sidequests_test COMMAND sidequests_test)

add_executable(logo_test test_logo.cpp)
target_link_libraries(logo_test PRIVATE bravo_platform_sdl bravo_miniz)
target_compile_definitions(logo_test PRIVATE
  BRAVO_LOGO_PATH="${CMAKE_SOURCE_DIR}/assets/branding/bravo_text_logo.png")
add_test(NAME logo_test COMMAND logo_test)

# Development mode in bravo_core: bravo.project.json, project discovery around
# a script, project folder -> GamePackage, dev save slots.
add_executable(dev_project_test test_dev_project.cpp)
target_link_libraries(dev_project_test PRIVATE bravo_core)
add_test(NAME dev_project_test COMMAND dev_project_test)

# User-facing CLI: runs the real bravo.exe for --version, --check and --shot on
# a .brv, a BravoGE project folder, a script inside it and a loose script.
add_test(NAME cli_test
  COMMAND ${CMAKE_COMMAND}
    -DBRAVO_EXE=$<TARGET_FILE:bravo>
    -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
    -DWORK_DIR=${CMAKE_BINARY_DIR}/cli_test
    -P ${CMAKE_CURRENT_SOURCE_DIR}/cli_smoke.cmake)
