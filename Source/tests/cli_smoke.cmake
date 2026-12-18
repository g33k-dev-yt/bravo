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
expect_contains("${out}" "Bravo 0.1.3 - A Moron Bytes Game Studio Product" "--version format")
run_bravo(out err rc -v)
expect_rc("${rc}" 0 "-v")
expect_contains("${out}" "Bravo 0.1.3 - A Moron Bytes Game Studio Product" "-v format")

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

# ---- E4: every example folder is a gallery entry (manifest.json folder game)
foreach(example tiny_garden star_dodger brick_buster simple_chess waterpolo)
  run_bravo(out err rc --check "${SOURCE_DIR}/examples/${example}")
  expect_rc("${rc}" 0 "--check example ${example}")
  expect_contains("${out}" "manifest.json" "--check example ${example} folder note")
  expect_contains("${out}" "brak bledow, gra gotowa do uruchomienia" "--check example ${example} verdict")
endforeach()

# ---- .brv import: double-click association on Windows / --import on R36S
file(MAKE_DIRECTORY "${WORK_DIR}/imp_src/sub")
file(COPY "${SOURCE_DIR}/games/star_dodger.brv" DESTINATION "${WORK_DIR}/imp_src/sub")
file(RENAME "${WORK_DIR}/imp_src/sub/star_dodger.brv" "${WORK_DIR}/imp_src/sub/import_probe.brv")
file(WRITE "${WORK_DIR}/imp_src/broken.brv" "not a zip")
get_filename_component(exe_dir "${BRAVO_EXE}" DIRECTORY)
run_bravo(out err rc --import "${WORK_DIR}/imp_src/broken.brv")
expect_rc("${rc}" 1 "--import broken package")
expect_contains("${err}" "nie zaimportowano" "--import broken message")
run_bravo(out err rc --import "${WORK_DIR}/imp_src/sub/import_probe.brv")
expect_rc("${rc}" 0 "--import valid package")
expect_contains("${out}" "zaimportowano" "--import valid message")
expect_contains("${out}" "import_probe.brv" "--import target path")
if(EXISTS "${exe_dir}/games/import_probe.brv")
  file(REMOVE "${exe_dir}/games/import_probe.brv")
endif()
run_bravo(out err rc --import-scan "${WORK_DIR}/imp_src")
expect_rc("${rc}" 0 "--import-scan")
expect_contains("${out}" "nowych gier" "--import-scan summary")
expect_contains("${err}" "pominieto" "--import-scan skips broken package")
if(EXISTS "${exe_dir}/games/import_probe.brv")
  file(REMOVE "${exe_dir}/games/import_probe.brv")
endif()

# ---- E2: located errors with a typo hint; callback errors name the callback
file(WRITE "${WORK_DIR}/typo.es" "let player_x = 1
function draw() {
    plaeyr_x = 2
    clear(0)
}
")
run_bravo(out err rc --shot "${WORK_DIR}/typo_shot.ppm" "${WORK_DIR}/typo.es" --steps=2)
expect_rc("${rc}" 1 "--shot typo error")
expect_contains("${err}" "typo.es:3:5" "--shot typo error location")
expect_contains("${err}" "blad wykonania w draw():" "--shot typo callback name")
expect_contains("${err}" "przypisanie do nieznanej nazwy \"plaeyr_x\"" "--shot typo error message")
expect_contains("${err}" "Czy chodzilo o \"player_x\"?" "--shot typo suggestion")

file(WRITE "${WORK_DIR}/top_typo.es" "let player_x = 1
let y = plaeyr_x
")
run_bravo(out err rc --check "${WORK_DIR}/top_typo.es")
expect_rc("${rc}" 1 "--check top-level typo")
expect_contains("${err}" "top_typo.es:2:9" "--check top-level typo location")
expect_contains("${err}" "nieznana nazwa \"plaeyr_x\"" "--check top-level typo message")
expect_contains("${err}" "Czy chodzilo o \"player_x\"?" "--check top-level typo suggestion")

# ---- E6: canonical formatter CLI (--format prints, --write updates in place)
file(WRITE "${WORK_DIR}/messy.es" "function draw(){
clear( 0 )
if(x>1){rect(1,2,3,4,5)}
}
")
file(WRITE "${WORK_DIR}/messy_expected.es" "function draw() {
    clear(0)
    if (x > 1) { rect(1, 2, 3, 4, 5) }
}
")
file(READ "${WORK_DIR}/messy_expected.es" formatted_expected)
run_bravo(out err rc --format "${WORK_DIR}/messy.es")
expect_rc("${rc}" 0 "--format stdout")
expect_contains("${out}" "function draw() {" "--format stdout signature")
expect_contains("${out}" "    clear(0)" "--format stdout indent")
expect_contains("${out}" "    if (x > 1) { rect(1, 2, 3, 4, 5) }" "--format stdout line")
run_bravo(out err rc --format "${WORK_DIR}/messy.es" --write)
expect_rc("${rc}" 0 "--format --write")
expect_contains("${out}" "Bravo: zapisano" "--format --write confirmation")
file(READ "${WORK_DIR}/messy.es" formatted1)
if(NOT formatted1 STREQUAL formatted_expected)
  message(FATAL_ERROR "--format --write wrote unexpected content: [${formatted1}]")
endif()
run_bravo(out err rc --format "${WORK_DIR}/messy.es" --write)
expect_rc("${rc}" 0 "--format --write again")
file(READ "${WORK_DIR}/messy.es" formatted2)
if(NOT formatted1 STREQUAL formatted2)
  message(FATAL_ERROR "--format is not idempotent: [${formatted1}] vs [${formatted2}]")
endif()
run_bravo(out err rc --format "${WORK_DIR}/no_such_file.es")
expect_rc("${rc}" 1 "--format missing file")
expect_contains("${err}" "nie udalo sie wczytac pliku" "--format missing file message")
run_bravo(out err rc --format)
expect_rc("${rc}" 1 "--format without path")
expect_contains("${err}" "--format wymaga sciezki" "--format without path message")
run_bravo(out err rc --write "${WORK_DIR}/messy.es")
expect_rc("${rc}" 1 "--write without --format")
expect_contains("${err}" "--write dziala tylko z --format" "--write without --format message")

# ---- E9: VM profile counters printed only when BRAVO_PROFILE is set
set(ENV{BRAVO_PROFILE} "1")
run_bravo(out err rc --shot "${WORK_DIR}/prof.ppm" "${WORK_DIR}/loose.es" --steps=3)
expect_rc("${rc}" 0 "--shot with BRAVO_PROFILE")
expect_contains("${out}" "Bravo: profile: instr=" "profile line")
expect_contains("${out}" "max_depth=" "profile max_depth")
set(ENV{BRAVO_PROFILE} "0")
run_bravo(out err rc --shot "${WORK_DIR}/prof2.ppm" "${WORK_DIR}/loose.es" --steps=3)
expect_not_contains("${out}" "Bravo: profile:" "profile disabled")
unset(ENV{BRAVO_PROFILE})

# ---- E12: BRAVO_SEED fixes the random sequence for --shot
file(WRITE "${WORK_DIR}/seed.es" "function draw() {
    clear(0)
    rect(random(0, 150), random(0, 110), 8, 8, 7)
}
")
set(ENV{BRAVO_SEED} "123")
run_bravo(out err rc --shot "${WORK_DIR}/seed_a.ppm" "${WORK_DIR}/seed.es" --steps=2)
expect_rc("${rc}" 0 "--shot BRAVO_SEED=123 a")
run_bravo(out err rc --shot "${WORK_DIR}/seed_b.ppm" "${WORK_DIR}/seed.es" --steps=2)
expect_rc("${rc}" 0 "--shot BRAVO_SEED=123 b")
set(ENV{BRAVO_SEED} "124")
run_bravo(out err rc --shot "${WORK_DIR}/seed_c.ppm" "${WORK_DIR}/seed.es" --steps=2)
expect_rc("${rc}" 0 "--shot BRAVO_SEED=124")
unset(ENV{BRAVO_SEED})
file(SHA256 "${WORK_DIR}/seed_a.ppm" sa)
file(SHA256 "${WORK_DIR}/seed_b.ppm" sb)
file(SHA256 "${WORK_DIR}/seed_c.ppm" sc)
if(NOT sa STREQUAL sb)
  message(FATAL_ERROR "BRAVO_SEED=123 is not deterministic: ${sa} != ${sb}")
endif()
if(sa STREQUAL sc)
  message(FATAL_ERROR "BRAVO_SEED did not change the random frame: ${sa}")
endif()

# --check and --shot must never write save files
if(EXISTS "${WORK_DIR}/bravo_saves")
  message(FATAL_ERROR "--check/--shot wrote bravo_saves into the working directory")
endif()

message(STATUS "cli_test: PASS")
