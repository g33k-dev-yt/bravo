# Command-line tools that only depend on bravo_core (no SDL2).
add_executable(bravo_reference reference_main.cpp)
target_link_libraries(bravo_reference PRIVATE bravo_core)
target_compile_definitions(bravo_reference PRIVATE BRAVO_VERSION="${PROJECT_VERSION}")
target_compile_features(bravo_reference PRIVATE cxx_std_17)
