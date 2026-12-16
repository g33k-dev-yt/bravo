// Easy-Script sidequests for Bravo 0.1.2-beta:
//   E2  better error messages (located form, typo suggestions)
//   E4  examples/ gallery loads straight from its manifest.json folders
//   E5  instruction budget (per call, manifest instr_limit)
//   E6  formatter parity with Easy-Code + idempotency
//   E7  lexer edge cases
//   E8  error positions (lexer, parser, runtime)
//   E9  VM profile counters + one cached hot-path lookup
//   E10 limits instead of crashes
//   E12 seeded randomness
//   E13 versioned save format (v2 + v1 read compatibility)
// E1/E11/E14 (generated docs) live in reference_test.cpp.
#include "assets.h"
#include "ast.h"
#include "dev_project.h"
#include "format_es.h"
#include "game_api.h"
#include "input.h"
#include "lexer.h"
#include "package.h"
#include "random_gen.h"
#include "save_store.h"
#include "suggest.h"
#include "vm.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <vector>

#ifndef BRAVO_SOURCE_DIR
#define BRAVO_SOURCE_DIR "."
#endif

namespace fs = std::filesystem;

namespace {

const char* const kDash = " \xE2\x80\x94 "; // " — " (UTF-8 em dash)

void check(bool ok, const char* what, int line) {
  if (!ok) {
    std::cerr << "easyscript_sidequests_test: CHECK failed at line " << line << ": " << what
              << "\n";
    std::abort();
  }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

bool has(const std::string& text, const std::string& part) {
  return text.find(part) != std::string::npos;
}

struct TestHost : bravo::GameHost {
  std::mt19937 rng{12345};
  std::vector<std::string> sounds;
  std::map<std::string, bravo::Value> vals;
  double random01() override {
    std::uniform_real_distribution<double> d(0.0, 1.0);
    return d(rng);
  }
  bool randomSeed(double seed) override {
    rng.seed(static_cast<std::mt19937::result_type>(seed));
    return true;
  }
  bool playSound(const std::string& id) override {
    for (const auto& s : sounds)
      if (s == id) return true;
    return false;
  }
  std::vector<std::string> soundNames() const override { return sounds; }
  bravo::Value saveGet(const std::string& key, const bravo::Value& fallback) override {
    auto it = vals.find(key);
    return it == vals.end() ? fallback : it->second;
  }
  bool saveSet(const std::string& key, const bravo::Value& v) override {
    vals[key] = v;
    return true;
  }
};

bravo::LoadedScript load(const std::string& src, TestHost& host, bravo::Framebuffer& fb,
                         bravo::InputState& in, const char* name = "test.es") {
  host.fb = &fb;
  host.input = &in;
  return bravo::loadScript(src, name, host);
}

std::string repeat(const std::string& s, int n) {
  std::string out;
  out.reserve(s.size() * static_cast<size_t>(n));
  for (int i = 0; i < n; ++i) out += s;
  return out;
}

void setEnvVar(const char* name, const char* value) {
#ifdef _WIN32
  _putenv_s(name, value ? value : "");
#else
  if (value)
    setenv(name, value, 1);
  else
    unsetenv(name);
#endif
}

std::string readAll(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return std::string();
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

void writeAll(const std::string& path, const std::string& text) {
  fs::create_directories(fs::path(path).parent_path());
  std::ofstream out(path, std::ios::binary);
  out << text;
}

// ===========================================================================
// E2 / E8: error messages and positions
// ===========================================================================
void testErrorMessages() {
  using namespace bravo;

  // Lexer errors carry the exact 1-based line and column.
  {
    std::vector<Token> toks;
    LexError lerr;
    CHECK(!lexSource("let x = 1\nlet y = @\n", "t.es", toks, lerr));
    CHECK(lerr.line == 2);
    CHECK(lerr.col == 9);
    CHECK(lerr.message == "nieznany znak '@'");
  }
  {
    std::vector<Token> toks;
    LexError lerr;
    CHECK(!lexSource("let x = 1\nlet y = 1\nlet s = \"abc\n", "t.es", toks, lerr));
    CHECK(lerr.line == 3);
    CHECK(lerr.col == 9);
    CHECK(lerr.message == "niezamkniety tekst");
  }
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("let x = 1\nlet y = @\n", host, fb, in);
    CHECK(!ls.ok);
    CHECK(ls.error == std::string("test.es:2:9") + kDash + "nieznany znak '@'");
  }

  // Parser errors include the found token kind and the exact position.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function f() {\n  let x = 1 +\n}\n", host, fb, in);
    CHECK(!ls.ok);
    CHECK(ls.error == std::string("test.es:2:14") + kDash + "oczekiwano wyrazenia, jest newline");
  }
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function f() {\n  while {\n  }\n}\n", host, fb, in);
    CHECK(!ls.ok);
    CHECK(ls.error == std::string("test.es:2:9") + kDash + "oczekiwano wyrazenia, jest {");
  }
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("let x = 1\nfunction f() {\n", host, fb, in);
    CHECK(!ls.ok);
    CHECK(ls.error == std::string("test.es:3:1") + kDash + "oczekiwano '}', jest end of file");
  }

  // Unknown variable: located error + "Czy chodzilo o ...?" hint (distance <= 2).
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("let player_x = 1\nlet player_y = 2\nfunction f() {\n  return plaeyr_x\n}\n",
                   host, fb, in);
    CHECK(ls.ok);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("f", {}, out, err));
    CHECK(err == std::string("test.es:4:10") + kDash +
                    "nieznana nazwa \"plaeyr_x\". Czy chodzilo o \"player_x\"?");
    delete ls.vm;
  }

  // Unknown function: the runtime and the linters (E3) use the same wording.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function draw() {\n    paly(\"hit\")\n}\n", host, fb, in);
    CHECK(ls.ok);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("draw", {}, out, err));
    CHECK(err == std::string("test.es:2:5") + kDash +
                    "nieznana funkcja \"paly\". Czy chodzilo o \"play\"?");
    delete ls.vm;
  }
  // Far from every known name: no hint and no trailing dot.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function f() {\n    qqqqqq(1)\n}\n", host, fb, in);
    CHECK(ls.ok);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("f", {}, out, err));
    CHECK(err == std::string("test.es:2:5") + kDash + "nieznana funkcja \"qqqqqq\"");
    delete ls.vm;
  }
  // Assigning to a typo gets a hint too.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("let score = 0\nfunction f() {\n    scor = 1\n}\n", host, fb, in);
    CHECK(ls.ok);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("f", {}, out, err));
    CHECK(err == std::string("test.es:3:5") + kDash +
                    "przypisanie do nieznanej nazwy \"scor\". Czy chodzilo o \"score\"?");
    delete ls.vm;
  }
  // Missing frame callback from callFunction() gets a hint as well.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function draw() {\n    clear(0)\n}\n", host, fb, in);
    CHECK(ls.ok);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("drwa", {}, out, err));
    CHECK(err == "brak funkcji \"drwa\". Czy chodzilo o \"draw\"?");
    delete ls.vm;
  }

  // Built-in errors: same hint suffix on buttons, sounds, sprites and maps.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    host.fb = &fb;
    host.input = &in;
    host.sounds = {"assets/audio/bloom"};
    Value out;
    RuntimeError rerr;

    CHECK(!callBuiltin("button", {Value::string_("lft")}, host, out, rerr));
    CHECK(rerr.message == "button: nieznany przycisk \"lft\". Czy chodzilo o \"left\"?");

    CHECK(!callBuiltin("play", {Value::string_("assets/audio/blom")}, host, out, rerr));
    CHECK(rerr.message ==
          "play: nieznany dzwiek \"assets/audio/blom\". Czy chodzilo o \"assets/audio/bloom\"?");

    SpriteSheet sheet;
    SpriteDef hero;
    hero.w = 8;
    hero.h = 8;
    sheet.sprites["hero"] = hero;
    host.sprites = &sheet;
    CHECK(!callBuiltin("sprite", {Value::string_("haro"), Value::number(0), Value::number(0)}, host,
                       out, rerr));
    CHECK(rerr.message == "sprite: nieznany sprite \"haro\". Czy chodzilo o \"hero\"?");

    std::map<std::string, TileMap> maps;
    TileMap garden;
    garden.name = "garden";
    garden.w = 1;
    garden.h = 1;
    garden.cells = {""};
    maps["garden"] = garden;
    host.maps = &maps;
    CHECK(!callBuiltin("map_draw",
                       {Value::string_("gardan"), Value::number(0), Value::number(0)}, host, out,
                       rerr));
    CHECK(rerr.message == "map_draw: nieznana mapa \"gardan\". Czy chodzilo o \"garden\"?");

    CHECK(!callBuiltin("cleer", {}, host, out, rerr));
    CHECK(rerr.message ==
          "nieznana funkcja wbudowana \"cleer\". Czy chodzilo o \"clear\"?");
  }

  // Runtime error location: the operator token position, em dash separator.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function f() {\n  let a = 1 / 0\n}\n", host, fb, in);
    CHECK(ls.ok);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("f", {}, out, err));
    CHECK(err == std::string("test.es:2:13") + kDash + "dzielenie przez zero");
    delete ls.vm;
  }

  // formatCallbackError: location first, frame name inside the message.
  CHECK(formatCallbackError("draw",
                            std::string("test.es:2:5") + kDash +
                                "nieznana funkcja \"paly\". Czy chodzilo o \"play\"?") ==
        std::string("test.es:2:5") + kDash +
            "blad wykonania w draw(): nieznana funkcja \"paly\". Czy chodzilo o \"play\"?");
  CHECK(formatCallbackError("update", "plain failure") ==
        "blad wykonania w update(): plain failure");
}

// ===========================================================================
// E7: lexer edge cases
// ===========================================================================
void testLexerEdgeCases() {
  using namespace bravo;

  // Tabs, CRLF and token positions.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(lexSource("let\tx = 1\r\nlet y = 2\n", "t.es", toks, err));
    CHECK(toks.size() == 11);
    CHECK(toks[0].type == Tok::Let);
    CHECK(toks[1].type == Tok::Ident && toks[1].text == "x");
    CHECK(toks[1].line == 1 && toks[1].col == 5);
    CHECK(toks[2].type == Tok::Assign);
    CHECK(toks[3].type == Tok::Number && toks[3].number == 1.0);
    CHECK(toks[4].type == Tok::Newline);
    CHECK(toks[5].type == Tok::Let && toks[5].line == 2 && toks[5].col == 1);
    CHECK(toks[6].type == Tok::Ident && toks[6].text == "y" && toks[6].col == 5);
    CHECK(toks[10].type == Tok::End && toks[10].line == 3 && toks[10].col == 1);
  }

  // Comments run to the end of the line, even at EOF without a newline.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(lexSource("let a = 1 # comment @ still comment", "t.es", toks, err));
    Program prog;
    ParseError perr;
    CHECK(parseProgram(toks, prog, perr));
    CHECK(prog.stmts.size() == 1);
  }
  // '#' inside a string is not a comment.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(lexSource("let s = \"a # b\"\n", "t.es", toks, err));
    CHECK(toks.size() >= 4);
    CHECK(toks[3].type == Tok::String && toks[3].text == "a # b");
  }

  // ';' separates statements on one line.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(lexSource("let a = 1; let b = 2\n", "t.es", toks, err));
    Program prog;
    ParseError perr;
    CHECK(parseProgram(toks, prog, perr));
    CHECK(prog.stmts.size() == 2);
  }

  // Numbers: integers, decimals, and "3." lexing as number + dot.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(lexSource("12 3.5 0.25 3.", "t.es", toks, err));
    CHECK(toks[0].type == Tok::Number && toks[0].text == "12" && toks[0].number == 12.0);
    CHECK(toks[1].type == Tok::Number && toks[1].text == "3.5" && toks[1].number == 3.5);
    CHECK(toks[2].type == Tok::Number && toks[2].text == "0.25");
    CHECK(toks[3].type == Tok::Number && toks[3].text == "3");
    CHECK(toks[4].type == Tok::Dot);
  }

  // String escapes: \n, \t, \", \\ are decoded; other escapes keep the char.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(lexSource("let s = \"a\\nb\\tc\\\"d\\\\e\\q\"\n", "t.es", toks, err));
    CHECK(toks.size() >= 4);
    CHECK(toks[3].type == Tok::String);
    CHECK(toks[3].text == "a\nb\tc\"d\\eq");
  }

  // A backslash at the end of the line cannot continue a string.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(!lexSource("let s = \"abc\\\nlet z = 1\n", "t.es", toks, err));
    CHECK(err.line == 1 && err.col == 9);
    CHECK(err.message == "niezamkniety tekst");
  }

  // Non-ASCII outside strings/comments is rejected with the byte code.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(!lexSource("let x = \xC3\xA9\n", "t.es", toks, err));
    CHECK(err.line == 1 && err.col == 9);
    CHECK(err.message == "nieznany znak: dozwolone jest tylko ASCII (kod 195)");
  }

  // Maximal-munch operators and a stray '!'.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(lexSource("a == b != c <= d >= e += f -= g *= h /= i\n", "t.es", toks, err));
    CHECK(toks[1].type == Tok::EqEq);
    CHECK(toks[3].type == Tok::NotEq);
    CHECK(toks[5].type == Tok::Le);
    CHECK(toks[7].type == Tok::Ge);
    CHECK(toks[9].type == Tok::PlusEq);
    CHECK(toks[11].type == Tok::MinusEq);
    CHECK(toks[13].type == Tok::StarEq);
    CHECK(toks[15].type == Tok::SlashEq);

    std::vector<Token> bad;
    LexError berr;
    CHECK(!lexSource("let a = !b\n", "t.es", bad, berr));
    CHECK(berr.line == 1 && berr.col == 9);
    CHECK(berr.message == "nieznany znak '!'");
  }

  // Keyword vs identifier: prefixes and case are significant.
  {
    std::vector<Token> toks;
    LexError err;
    CHECK(lexSource("let letter = Let\nreturn_value = 1\n", "t.es", toks, err));
    CHECK(toks[0].type == Tok::Let);
    CHECK(toks[1].type == Tok::Ident && toks[1].text == "letter");
    CHECK(toks[2].type == Tok::Assign);
    CHECK(toks[3].type == Tok::Ident && toks[3].text == "Let");
    CHECK(toks[5].type == Tok::Ident && toks[5].text == "return_value");
  }
}

// ===========================================================================
// E5 / E10: limits instead of crashes
// ===========================================================================
void testLimits() {
  using namespace bravo;

  // Instruction budget is per call: a busy callback keeps working.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("let n = 0\nfunction tick() {\n  let i = 0\n  while i < 4000 {\n"
                   "    n += 1\n    i += 1\n  }\n  return n\n}\n",
                   host, fb, in);
    CHECK(ls.ok);
    ls.vm->setInstructionLimit(100000); // far below the total workload
    Value out;
    std::string err;
    for (int frame = 0; frame < 100; ++frame) CHECK(ls.vm->callFunction("tick", {}, out, err));
    CHECK(out.type == Value::Number && out.num == 400000.0);
    delete ls.vm;
  }
  // Runaway loop: clear error with the limit, not a hang.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function spin() {\n  while true { }\n}\n", host, fb, in);
    CHECK(ls.ok);
    ls.vm->setInstructionLimit(5000);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("spin", {}, out, err));
    CHECK(err == std::string("test.es:2:3") + kDash +
                    "przekroczono limit instrukcji (5000); mozliwa nieskonczona petla");
    delete ls.vm;
  }
  // Recursion limit is reported with the limit value.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function rec(n) {\n  if n <= 0 { return 0 }\n  return rec(n - 1)\n}\n", host,
                   fb, in);
    CHECK(ls.ok);
    ls.vm->setRecursionLimit(8);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("rec", {Value::number(100)}, out, err));
    CHECK(has(err, "przekroczono limit rekurencji (8)"));
    CHECK(has(err, kDash));
    delete ls.vm;
  }
  // String concatenation limit: doubling in a loop stops with an error.
  {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load("function grow() {\n  let s = \"0123456789\"\n  let i = 0\n"
                   "  while i < 20 {\n    s = s + s\n    i += 1\n  }\n  return s\n}\n",
                   host, fb, in);
    CHECK(ls.ok);
    Value out;
    std::string err;
    CHECK(!ls.vm->callFunction("grow", {}, out, err));
    CHECK(has(err, "zbyt dlugi tekst (limit 1000000 znakow)"));
    CHECK(has(err, kDash));
    delete ls.vm;
  }

  // Parser limits: each one is a normal parse error with the limit in text.
  auto parseError = [](const std::string& src) {
    TestHost host;
    Framebuffer fb;
    InputState in;
    auto ls = load(src, host, fb, in);
    std::string out = ls.ok ? std::string() : ls.error;
    delete ls.vm;
    return out;
  };
  {
    const std::string deepParens = "let x = " + repeat("(", 150) + "1" + repeat(")", 150) + "\n";
    const std::string err = parseError(deepParens);
    CHECK(has(err, "zbyt glebokie zagniezdzenie wyrazenia (limit 128)"));
    CHECK(has(err, "test.es:1:"));
  }
  {
    const std::string deepUnary = "let x = " + repeat("not ", 200) + "true\n";
    const std::string err = parseError(deepUnary);
    CHECK(has(err, "zbyt glebokie zagniezdzenie wyrazenia (limit 128)"));
  }
  {
    const std::string deepBlocks =
        "function f() {\n" + repeat("if true {\n", 135) + repeat("}\n", 135) + "}\n";
    const std::string err = parseError(deepBlocks);
    CHECK(has(err, "zbyt glebokie zagniezdzenie blokow (limit 128)"));
  }
  {
    const std::string bigArray = "let a = [1" + repeat(", 1", 10000) + "]\n";
    const std::string err = parseError(bigArray);
    CHECK(has(err, "za duzo elementow tablicy w kodzie (limit 10000)"));
  }
  {
    const std::string manyArgs = "function g() {\n  clear(1" + repeat(", 1", 32) + ")\n}\n";
    const std::string err = parseError(manyArgs);
    CHECK(has(err, "zbyt wiele argumentow wywolania (limit 32)"));
  }
  {
    const std::string manyParams = "function f(a" + repeat(", a", 32) + ") {\n}\n";
    const std::string err = parseError(manyParams);
    CHECK(has(err, "zbyt wielu parametrow funkcji (limit 32)"));
  }

  // E5: manifest instr_limit is validated (1000..40000000) and read into the
  // package, so a game can declare the per-frame budget it needs.
  {
    const char* base =
        R"JSON({"format_version": 1, "api_version": 1, "id": "x.y", "title": "T", "entry": "src/main.es")JSON";
    GamePackage pkg;
    std::string err;
    CHECK(validateManifest(std::string(base) + ", \"instr_limit\": 12000000}", pkg, err));
    CHECK(pkg.instrLimit == 12000000);
    GamePackage def;
    CHECK(validateManifest(std::string(base) + "}", def, err));
    CHECK(def.instrLimit == 1000000);
    GamePackage low;
    CHECK(!validateManifest(std::string(base) + ", \"instr_limit\": 10}", low, err));
    CHECK(has(err, "instr_limit"));
    GamePackage high;
    CHECK(!validateManifest(std::string(base) + ", \"instr_limit\": 40000001}", high, err));
    CHECK(has(err, "instr_limit"));
  }
}

// ===========================================================================
// E6: formatter (same rules as Easy-Code's Format document)
// ===========================================================================
void testFormatter() {
  using namespace bravo;
  auto fmt = [](const std::string& s) { return formatEasyScript(s); };

  CHECK(fmt("function draw() {\nclear( 0 )\n}\n") ==
        "function draw() {\n    clear(0)\n}\n");
  CHECK(fmt("let x=1+2*3\n") == "let x = 1 + 2 * 3\n");
  CHECK(fmt("x+=1\n") == "x += 1\n");
  CHECK(fmt("if a==b { x=1 }\n") == "if a == b { x = 1 }\n");
  CHECK(fmt("let x = -1\n") == "let x = -1\n");
  CHECK(fmt("move(-speed * dt)\n") == "move(-speed * dt)\n");
  CHECK(fmt("let y = a - -b\n") == "let y = a - -b\n");
  CHECK(fmt("if not (a and b) {\n}\n") == "if not (a and b) {\n}\n");
  CHECK(fmt("if(x>1){\nclear(0)\n}\n") == "if (x > 1) {\n    clear(0)\n}\n");
  CHECK(fmt("while(x<10){\nx+=1\n}\n") == "while (x < 10) {\n    x += 1\n}\n");
  CHECK(fmt("let s = save_get( \"score\" )\n") == "let s = save_get(\"score\")\n");
  CHECK(fmt("let a = [1,2 ,3]\n") == "let a = [1, 2, 3]\n");
  CHECK(fmt("let b = a[ 0 ]\n") == "let b = a[0]\n");
  CHECK(fmt("rect(1,2,3,4,5)\n") == "rect(1, 2, 3, 4, 5)\n");
  CHECK(fmt("if k >= 4 { df = rdf[k] ;dr = rdr[k] }\n") ==
        "if k >= 4 { df = rdf[k]; dr = rdr[k] }\n");
  CHECK(fmt("let x=1   # set x\n") == "let x = 1 # set x\n");
  CHECK(fmt("#   indented comment\n") == "#   indented comment\n");
  CHECK(fmt("function draw() {\n# note\nclear(0)\n}\n") ==
        "function draw() {\n    # note\n    clear(0)\n}\n");
  CHECK(fmt("text(0,0,\"a  b { (\",1)\n") == "text(0, 0, \"a  b { (\", 1)\n");
  CHECK(fmt("log(\"keep   # not a comment\")\n") == "log(\"keep   # not a comment\")\n");

  const std::string nested =
      "function update(dt) {\n"
      "if button(\"left\") {\n"
      "move(-dt)\n"
      "} else {\n"
      "move(dt)\n"
      "}\n"
      "}\n";
  const std::string nestedExpected =
      "function update(dt) {\n"
      "    if button(\"left\") {\n"
      "        move(-dt)\n"
      "    } else {\n"
      "        move(dt)\n"
      "    }\n"
      "}\n";
  CHECK(fmt(nested) == nestedExpected);

  CHECK(fmt("\n\nlet x = 1\n\n\n\nlet y = 2\n\n\n") == "let x = 1\n\nlet y = 2\n");
  CHECK(fmt("let x = 1\r\nlet y = 2\r\n") == "let x = 1\nlet y = 2\n");
  CHECK(!has(fmt("let x = 1\r\nlet y = 2\r\n"), "\r"));
  CHECK(fmt("") == "");
  CHECK(fmt("\n\n   \n") == "");

  const std::string already =
      "# Tiny script\n"
      "\n"
      "let score = 0\n"
      "\n"
      "function update(dt) {\n"
      "    if button_pressed(\"a\") and score >= 0 {\n"
      "        score += 1\n"
      "    }\n"
      "}\n"
      "\n"
      "function draw() {\n"
      "    clear(0)\n"
      "    text(4, 4, \"SCORE\", 7)\n"
      "    rect(0, 0, 159, 119, 1)\n"
      "}\n";
  CHECK(fmt(already) == already);

  const std::string messy =
      "function update(dt){\n"
      "if button(\"left\"){\n"
      "move(-speed*dt)\n"
      "}else{\n"
      "move( speed * dt )\n"
      "}\n"
      "}\n"
      "function draw( ){\n"
      "clear(0)\n"
      "txt( 0,0,\"hi  there\",7)\n"
      "}\n";
  const std::string once = fmt(messy);
  CHECK(fmt(once) == once); // idempotent
  CHECK(has(once, "    if button(\"left\") {\n"));
  CHECK(has(once, "        move(-speed * dt)\n"));
  CHECK(has(once, "    } else {\n"));
  CHECK(has(once, "    txt(0, 0, \"hi  there\", 7)\n"));

  // Braces in strings and comments never change the indentation depth.
  const std::string braces =
      "function draw() {\n"
      "    text(0, 0, \"}\", 7) # }\n"
      "    clear(0)\n"
      "    # {\n"
      "}\n";
  CHECK(fmt(braces) == braces);

  // Formatting every shipped example script is a no-op (they are canonical).
  for (const char* name : {"tiny_garden", "star_dodger", "brick_buster", "simple_chess"}) {
    const std::string path =
        std::string(BRAVO_SOURCE_DIR) + "/examples/" + name + "/src/main.es";
    const std::string src = readAll(path);
    CHECK(!src.empty());
    CHECK(fmt(src) == src);
  }
}

// ===========================================================================
// E9: VM profile counters + cached isBuiltinName()
// ===========================================================================
void testProfile() {
  using namespace bravo;
  TestHost host;
  Framebuffer fb;
  InputState in;
  auto ls = load("function fact(n) {\n  if n <= 1 {\n    return 1\n  }\n"
                 "  return n * fact(n - 1)\n}\n"
                 "function draw() {\n  clear(0)\n  return fact(4)\n}\n",
                 host, fb, in);
  CHECK(ls.ok);
  Value out;
  std::string err;
  CHECK(ls.vm->callFunction("draw", {}, out, err));
  CHECK(out.type == Value::Number && out.num == 24.0);

  const VM::ProfileStats& p = ls.vm->profile();
  CHECK(p.instructions > 20);
  CHECK(p.evals > 0);
  CHECK(p.stmts > 0);
  CHECK(p.calls == 5);        // draw + fact(4) + fact(3) + fact(2) + fact(1)
  CHECK(p.builtinCalls == 1); // clear(0)
  CHECK(p.maxDepth == 5);

  const std::string line = ls.vm->profileLine();
  CHECK(has(line, "instr="));
  CHECK(has(line, "evals="));
  CHECK(has(line, "stmts="));
  CHECK(has(line, "calls=5"));
  CHECK(has(line, "builtins=1"));
  CHECK(has(line, "max_depth=5"));

  // Counters accumulate across calls; instructions keep growing.
  const long long before = p.instructions;
  CHECK(ls.vm->callFunction("draw", {}, out, err));
  CHECK(ls.vm->profile().instructions > before);
  CHECK(ls.vm->profile().calls == 10);
  CHECK(ls.vm->profile().builtinCalls == 2);
  delete ls.vm;

  // isBuiltinName() is table-driven and cached: repeated calls agree.
  for (int i = 0; i < 3; ++i) {
    CHECK(isBuiltinName("clear"));
    CHECK(isBuiltinName("map_draw"));
    CHECK(!isBuiltinName("draw")); // user callback, not a built-in
  }
}

// ===========================================================================
// E12: seeded randomness
// ===========================================================================
void testRandomness() {
  using namespace bravo;

  // Same seed -> same sequence; different seed -> different sequence.
  {
    RandomGen a(1234), b(1234), c(1235);
    bool same = true;
    bool differs = false;
    for (int i = 0; i < 8; ++i) {
      const double x = a.next();
      const double y = b.next();
      const double z = c.next();
      CHECK(x >= 0.0 && x < 1.0);
      if (x != y) same = false;
      if (x != z) differs = true;
    }
    CHECK(same);
    CHECK(differs);
    CHECK(a.seedValue() == 1234);
  }
  // random_seed()/seed() and reseed() restart the same sequence.
  {
    RandomGen a(1);
    CHECK(a.seed(99.0));
    RandomGen b(99);
    for (int i = 0; i < 4; ++i) CHECK(a.next() == b.next());
    a.reseed(7);
    RandomGen c(7);
    for (int i = 0; i < 4; ++i) CHECK(a.next() == c.next());
    CHECK(a.seedValue() == 7);
  }
  // BRAVO_SEED parsing: decimal u32 only, junk/overflow falls back.
  {
    setEnvVar("BRAVO_SEED", nullptr);
    CHECK(seedFromEnvironment(77) == 77u);
    setEnvVar("BRAVO_SEED", "");
    CHECK(seedFromEnvironment(77) == 77u);
    setEnvVar("BRAVO_SEED", "123");
    CHECK(seedFromEnvironment(77) == 123u);
    setEnvVar("BRAVO_SEED", "0");
    CHECK(seedFromEnvironment(77) == 0u);
    setEnvVar("BRAVO_SEED", "4294967295");
    CHECK(seedFromEnvironment(77) == 4294967295u);
    setEnvVar("BRAVO_SEED", "4294967296");
    CHECK(seedFromEnvironment(77) == 77u);
    setEnvVar("BRAVO_SEED", "abc");
    CHECK(seedFromEnvironment(77) == 77u);
    setEnvVar("BRAVO_SEED", "12x");
    CHECK(seedFromEnvironment(77) == 77u);
    setEnvVar("BRAVO_SEED", "-5");
    CHECK(seedFromEnvironment(77) == 77u);
    setEnvVar("BRAVO_SEED", nullptr);
  }
  // random() and random_seed() inside a script are deterministic per seed.
  {
    struct RandomHost : TestHost {
      RandomGen gen{77};
      double random01() override { return gen.next(); }
      bool randomSeed(double s) override { return gen.seed(s); }
    };
    auto run = [](double seedArg, bool reseed, double* seedOut) {
      RandomHost host;
      if (seedArg != 0.0) host.gen.reseed(static_cast<std::uint32_t>(seedArg));
      Framebuffer fb;
      InputState in;
      const std::string src = reseed
          ? "function f() {\n  random_seed(5)\n  return random()\n}\n"
          : "function f() {\n  return random()\n}\n";
      auto ls = load(src, host, fb, in);
      CHECK(ls.ok);
      Value out;
      std::string err;
      CHECK(ls.vm->callFunction("f", {}, out, err));
      if (seedOut) *seedOut = static_cast<double>(host.gen.seedValue());
      delete ls.vm;
      return out.num;
    };
    CHECK(run(77, false, nullptr) == run(77, false, nullptr));
    CHECK(run(77, false, nullptr) != run(78, false, nullptr));
    double seedValue = 0.0;
    const double r1 = run(1, true, &seedValue);
    CHECK(seedValue == 5.0);
    const double r2 = run(999, true, nullptr);
    CHECK(r1 == r2); // random_seed() overrides the initial seed
  }
}

// ===========================================================================
// E13: save format versioning
// ===========================================================================
void testSaveFormat() {
  using namespace bravo;
  const std::string base = (fs::temp_directory_path() / "bravo_e13_test").string();
  fs::remove_all(base);
  fs::create_directories(base);

  // v2 round-trip: tabs, newlines, CR and backslashes survive; numbers stay numbers.
  {
    SaveStore st(base, "g.v2");
    CHECK(st.load());
    st.set("score", Value::number(42));
    st.set("ratio", Value::number(2.5));
    const std::string tricky = "Ala\tNowak\nLine\\slash\r";
    st.set("name", Value::string_(tricky));
    CHECK(st.save());

    const std::string raw = readAll(st.path());
    CHECK(raw.rfind("!bravo-save v2\n", 0) == 0);
    CHECK(has(raw, "name\tAla\\tNowak\\nLine\\\\slash\\r\n"));

    SaveStore again(base, "g.v2");
    CHECK(again.load());
    CHECK(!again.recovered());
    CHECK(again.get("score", Value::number(0)).type == Value::Number);
    CHECK(again.get("score", Value::number(0)).num == 42.0);
    CHECK(again.get("ratio", Value::number(0)).num == 2.5);
    const Value name = again.get("name", Value::string_(""));
    CHECK(name.type == Value::String && name.str == tricky);
    const Value fallback = again.get("missing", Value::string_("fb"));
    CHECK(fallback.type == Value::String && fallback.str == "fb");
  }

  // Old v1 files (no header, no escaping) still load cleanly.
  {
    writeAll(base + "/g.v1/saves.txt", "score\t17\nlabel\thello world\nratio\t2.5\n");
    SaveStore st(base, "g.v1");
    CHECK(st.load());
    CHECK(!st.recovered());
    CHECK(st.get("score", Value::number(0)).num == 17.0);
    CHECK(st.get("label", Value::string_("")).str == "hello world");
    CHECK(st.get("ratio", Value::number(0)).num == 2.5);
  }

  // Unknown header version: treated as damaged, good lines kept, .corrupt saved.
  {
    writeAll(base + "/g.unknown/saves.txt", "!bravo-save v9\nscore\t5\n");
    SaveStore st(base, "g.unknown");
    std::string note;
    CHECK(st.load(&note));
    CHECK(st.recovered());
    CHECK(has(note, "uszkodzony"));
    CHECK(st.get("score", Value::number(0)).num == 5.0);
    CHECK(fs::exists(base + "/g.unknown/saves.txt.corrupt"));
  }

  // Unknown header with a valid v2 backup: restored from .bak and rewritten.
  {
    writeAll(base + "/g.backup/saves.txt.bak", "!bravo-save v2\nscore\t31\n");
    writeAll(base + "/g.backup/saves.txt", "!bravo-save v9\nscore\t99\n");
    SaveStore st(base, "g.backup");
    std::string note;
    CHECK(st.load(&note));
    CHECK(st.recovered());
    CHECK(has(note, "przywrocono z saves.txt.bak"));
    CHECK(st.get("score", Value::number(0)).num == 31.0);
    const std::string main = readAll(base + "/g.backup/saves.txt");
    CHECK(main.rfind("!bravo-save v2\n", 0) == 0);
    CHECK(has(main, "score\t31\n"));
    CHECK(fs::exists(base + "/g.backup/saves.txt.corrupt"));
  }

  // Version constant and escaping invariants.
  CHECK(kSaveFormatVersion == 2);
  CHECK(editDistance("paly", "play") == 2);
  CHECK(closestName("paly", {"clear", "play", "log"}) == "play");
  CHECK(closestName("zzqqxx", {"clear", "play", "log"}).empty());
  CHECK(suggestionSuffix("scor", {"score", "scores"}) == ". Czy chodzilo o \"score\"?");

  std::error_code ec;
  fs::remove_all(base, ec);
}

// ===========================================================================
// E4: examples/ gallery loads straight from its manifest.json folder
// ===========================================================================
void testExamplesGallery() {
  using namespace bravo;
  for (const char* name : {"tiny_garden", "star_dodger", "brick_buster", "simple_chess"}) {
    const std::string dir = std::string(BRAVO_SOURCE_DIR) + "/examples/" + name;
    CHECK(fs::exists(dir + "/manifest.json"));
    CHECK(!fs::exists(dir + "/bravo.project.json"));
    GameSource src;
    std::string err;
    if (!loadDevGame(dir, src, err)) {
      std::cerr << "gallery " << name << ": " << err << "\n";
      CHECK(false);
    }
    CHECK(src.kind == GameKind::DevProject);
    CHECK(!src.pkg.title.empty());
    CHECK(!src.pkg.entrySource.empty());
    CHECK(src.warnings.empty()); // every example ships all of its assets
    TestHost host;
    Framebuffer fb;
    InputState in;
    host.fb = &fb;
    host.input = &in;
    auto ls = loadScript(src.pkg.entrySource, src.pkg.entryPath, host);
    if (!ls.ok) {
      std::cerr << "gallery " << name << " script error: " << ls.error << "\n";
      CHECK(false);
    }
    CHECK(ls.vm != nullptr && ls.vm->hasFunction("draw"));
    CHECK(ls.vm->hasFunction("update"));
    delete ls.vm;
  }
}

} // namespace

int main() {
  testErrorMessages();
  std::cout << "E2/E8 error messages: ok\n";
  testLexerEdgeCases();
  std::cout << "E7 lexer edge cases: ok\n";
  testLimits();
  std::cout << "E5/E10 limits: ok\n";
  testFormatter();
  std::cout << "E6 formatter: ok\n";
  testProfile();
  std::cout << "E9 profile: ok\n";
  testRandomness();
  std::cout << "E12 seeded randomness: ok\n";
  testSaveFormat();
  std::cout << "E13 save format: ok\n";
  testExamplesGallery();
  std::cout << "E4 examples gallery: ok\n";
  std::cout << "easyscript_sidequests_test: PASS\n";
  return 0;
}
