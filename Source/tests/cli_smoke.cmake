# CLI smoke test for bravo.exe (run by ctest as cli_test).
# Called with: -DBRAVO_EXE=<bravo.exe> -DSOURCE_DIR=<Source> -DWORK_DIR=<build>/cli_test
# Covers --version, --check and --shot on a .brv, a BravoGE project folder, a
# script inside the project and a loose script, plus the error paths.

if(NOT EXISTS "${BRAVO_EXE}")
  message(FATAL_ERROR "BRAVO_EXE not found: ${BRAVO_EXE}")
endif()
if(NOT IS_DIRECTORY "${SOURCE_DIR}/examples/tiny_garden")
  message(FATAL_ERROR "fixture project missing: ${SOURCE_DIR}/examples/tiny_garden")
endif()

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

function(run_bravo out_var err_var rc_var)
  execute_process(COMMAND "${BRAVO_EXE}" ${ARGN}
                  WORKING_DIRECTORY "${WORK_DIR}"
                  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc
                  OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_STRIP_TRAILING_WHITESPACE)
  set(${out_var} "${out}" PARENT_SCOPE)
  set(${err_var} "${err}" PARENT_SCOPE)
  set(${rc_var} "${rc}" PARENT_SCOPE)
endfunction()

function(expect_rc actual wanted what)
  if(NOT "${actual}" STREQUAL "${wanted}")
    message(FATAL_ERROR "${what}: exit code ${actual}, expected ${wanted}")
  endif()
endfunction()

function(expect_contains haystack needle what)
  string(FIND "${haystack}" "${needle}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "${what}: missing [${needle}] in:\n${haystack}")
  endif()
endfunction()

function(expect_not_contains haystack needle what)
  string(FIND "${haystack}" "${needle}" pos)
  if(NOT pos EQUAL -1)
    message(FATAL_ERROR "${what}: unexpected [${needle}] in:\n${haystack}")
  endif()
endfunction()

# ---- --version and -v
run_bravo(out err rc --version)
expect_rc("${rc}" 0 "--version")
if(NOT out MATCHES "^Bravo [0-9]+\\.[0-9]+\\.[0-9]+ - A Moron Bytes Game Studio Product$")
  message(FATAL_ERROR "--version printed: [${out}]")
endif()
expect_contains("${out}" "Bravo 0.1.1 - A Moron Bytes Game Studio Product" "--version format")
run_bravo(out err rc -v)
expect_rc("${rc}" 0 "-v")
expect_contains("${out}" "Bravo 0.1.1 - A Moron Bytes Game Studio Product" "-v format")

# ---- a BravoGE project folder around the tiny_garden example
file(COPY "${SOURCE_DIR}/examples/tiny_garden" DESTINATION "${WORK_DIR}")
set(PROJ "${WORK_DIR}/tiny_garden")
file(REMOVE "${PROJ}/manifest.json")
file(WRITE "${PROJ}/bravo.project.json" "{
  \"format\": \"bravoge-project\",
  \"format_version\": 1,
  \"name\": \"Tiny Garden\",
  \"slug\": \"tiny-garden\",
  \"entry\": \"src/main.es\",
  \"assets\": { \"palette\": \"assets/palette.json\", \"sprites_dir\": \"assets/sprites\" }
}
")

function(expect_dev_notes out err rc what)
  expect_rc("${rc}" 0 "${what}")
  expect_contains("${out}" "Bravo: tryb deweloperski: projekt \"Tiny Garden\"" "${what} project note")
  expect_contains("${out}" "paleta: 16 kolorow (assets/palette.json)" "${what} palette note")
  expect_contains("${out}" "sprite'y: assets/sprites.png + assets/sprites.json" "${what} sprite note")
  expect_contains("${out}" "mapy: 1" "${what} map note")
  expect_contains("${out}" "dzwieki: 3" "${what} sound note")
  expect_contains("${out}" "zapisy: bravo_saves/dev.tiny-garden/saves.txt" "${what} save note")
  expect_contains("${out}" "sprawdzono \"Tiny Garden\" - brak bledow, gra gotowa do uruchomienia" "${what} verdict")
  if(NOT "${err}" STREQUAL "")
    message(FATAL_ERROR "${what}: unexpected stderr: ${err}")
  endif()
endfunction()

# folder, script inside it, and the same stated with --dev
run_bravo(out err rc --check "${PROJ}")
expect_dev_notes("${out}" "${err}" "${rc}" "--check project folder")

run_bravo(out err rc --check "${PROJ}/src/main.es")
expect_dev_notes("${out}" "${err}" "${rc}" "--check script in project")

run_bravo(out err rc --dev "${PROJ}" --check)
expect_dev_notes("${out}" "${err}" "${rc}" "--dev project --check")

# scripts inside the project work from any depth (the root is found by walking up)
run_bravo(out err rc --check "${PROJ}/src/main.es")
expect_dev_notes("${out}" "${err}" "${rc}" "--check script again")

# ---- .brv package check: no dev notes, plain verdict
run_bravo(out err rc --check "${SOURCE_DIR}/games/tiny_garden.brv")
expect_rc("${rc}" 0 "--check .brv")
expect_contains("${out}" "sprawdzono \"Tiny Garden\" - brak bledow, gra gotowa do uruchomienia" "--check .brv verdict")
expect_not_contains("${out}" "tryb deweloperski" "--check .brv")
expect_not_contains("${out}" "dev." "--check .brv")

# ---- B2: --check on a folder of .brv packages
file(MAKE_DIRECTORY "${WORK_DIR}/batch_lib")
file(COPY "${SOURCE_DIR}/games/tiny_garden.brv" DESTINATION "${WORK_DIR}/batch_lib")
run_bravo(out err rc --check "${WORK_DIR}/batch_lib")
expect_rc("${rc}" 0 "--check .brv folder")
expect_contains("${out}" "[1/1] tiny_garden.brv" "--check .brv folder listing")
expect_contains("${out}" "sprawdzono folder" "--check .brv folder verdict")
expect_contains("${out}" "1 gier: 1 ok, 0 z bledami" "--check .brv folder summary")
# one broken package does not stop the rest; exit code 1 + summary counts
file(WRITE "${WORK_DIR}/batch_lib/broken.brv" "not a zip archive")
run_bravo(out err rc --check "${WORK_DIR}/batch_lib")
expect_rc("${rc}" 1 "--check .brv folder with broken package")
expect_contains("${out}" "tiny_garden.brv" "--check .brv folder checks good one")
expect_contains("${err}" "2 gier: 1 ok, 1 z bledami" "--check .brv folder failure summary")
file(REMOVE "${WORK_DIR}/batch_lib/broken.brv")

# ---- error paths
file(MAKE_DIRECTORY "${WORK_DIR}/empty_dir")
run_bravo(out err rc --check "${WORK_DIR}/empty_dir")
expect_rc("${rc}" 1 "--check folder without manifest")
expect_contains("${err}" "bravo.project.json" "--check folder without manifest message")

run_bravo(out err rc --check "${WORK_DIR}/nope.brv")
expect_rc("${rc}" 1 "--check missing .brv")
expect_contains("${err}" "nie ma takiego pliku" "--check missing .brv message")

run_bravo(out err rc --check)
expect_rc("${rc}" 1 "--check without path")
expect_contains("${err}" "--check wymaga" "--check without path message")

run_bravo(out err rc --dev)
expect_rc("${rc}" 1 "--dev without path")
expect_contains("${err}" "--dev wymaga" "--dev without path message")

# broken script inside the project: dev notes still shown, located error, exit 1
file(WRITE "${PROJ}/src/bad.es" "let ok = 1\nfunction init() {\nlet = = ???\n}\n")
run_bravo(out err rc --check "${PROJ}/src/bad.es")
expect_rc("${rc}" 1 "--check broken script")
expect_contains("${out}" "tryb deweloperski" "--check broken script dev note")
expect_contains("${err}" "bad.es:3:" "--check broken script location")
expect_contains("${err}" "nieznany znak" "--check broken script message")
file(REMOVE "${PROJ}/src/bad.es")

# bad WAV: one problem, exit 1, member name is project-relative
file(WRITE "${PROJ}/assets/audio/bad.wav" "this is not a wav file")
run_bravo(out err rc --check "${PROJ}")
expect_rc("${rc}" 1 "--check bad WAV")
expect_contains("${err}" "dzwiek \"assets/audio/bad.wav\": nieprawidlowy plik WAV" "--check bad WAV message")
expect_contains("${err}" "sprawdzono \"Tiny Garden\" - 1 problem(ow)" "--check bad WAV verdict")
file(REMOVE "${PROJ}/assets/audio/bad.wav")

# ---- loose script outside any project: its own save slot, log() on stdout
file(WRITE "${WORK_DIR}/loose.es" "let n = 0
function init() {
    log(\"hello cli\")
    n = save_get(\"count\", 0)
    save_set(\"count\", n + 1)
}
function draw() {
    clear(0)
}
")
run_bravo(out err rc --check "${WORK_DIR}/loose.es")
expect_rc("${rc}" 0 "--check loose script")
expect_contains("${out}" "zapisy: bravo_saves/dev.loose-loose-" "--check loose script save slot")
expect_contains("${out}" "sprawdzono \"loose\" - brak bledow, gra gotowa do uruchomienia" "--check loose script verdict")
# --check parses the script and runs top-level code; init() (and its log()) only runs in a game.

# ---- headless shots: project folder and loose script
run_bravo(out err rc --shot "${WORK_DIR}/dev.ppm" "${PROJ}" --steps=5)
expect_rc("${rc}" 0 "--shot project")
expect_contains("${out}" "tryb deweloperski" "--shot project dev note")
if(NOT EXISTS "${WORK_DIR}/dev.ppm")
  message(FATAL_ERROR "--shot project: dev.ppm not written")
endif()

run_bravo(out err rc --shot "${WORK_DIR}/loose.ppm" "${WORK_DIR}/loose.es" --steps=3)
expect_rc("${rc}" 0 "--shot loose script")
expect_contains("${out}" "Bravo: log: hello cli" "--shot loose script log")
expect_contains("${out}" "Bravo: zapisano" "--shot loose script confirmation")
if(NOT EXISTS "${WORK_DIR}/loose.ppm")
  message(FATAL_ERROR "--shot loose script: loose.ppm not written")
endif()

# ---- B13: --shot is deterministic (same pixels, same SHA-256)
run_bravo(out err rc --shot "${WORK_DIR}/det1.ppm" "${SOURCE_DIR}/games/star_dodger.brv" --steps=45)
expect_rc("${rc}" 0 "--shot star_dodger 1")
run_bravo(out err rc --shot "${WORK_DIR}/det2.ppm" "${SOURCE_DIR}/games/star_dodger.brv" --steps=45)
expect_rc("${rc}" 0 "--shot star_dodger 2")
file(SHA256 "${WORK_DIR}/det1.ppm" h1)
file(SHA256 "${WORK_DIR}/det2.ppm" h2)
if(NOT h1 STREQUAL h2)
  message(FATAL_ERROR "--shot is not deterministic: ${h1} != ${h2}")
endif()

# ---- B6: startup timing is printed only when BRAVO_TIMING is set
set(ENV{BRAVO_TIMING} "1")
run_bravo(out err rc --version)
expect_rc("${rc}" 0 "--version with BRAVO_TIMING")
expect_contains("${out}" "Bravo: start cli:" "startup timing line")
expect_contains("${out}" "total" "startup timing total")
set(ENV{BRAVO_TIMING} "0")
run_bravo(out err rc --version)
expect_not_contains("${out}" "Bravo: start" "startup timing disabled")
unset(ENV{BRAVO_TIMING})

# --check and --shot must never write save files
if(EXISTS "${WORK_DIR}/bravo_saves")
  message(FATAL_ERROR "--check/--shot wrote bravo_saves into the working directory")
endif()

message(STATUS "cli_test: PASS")
