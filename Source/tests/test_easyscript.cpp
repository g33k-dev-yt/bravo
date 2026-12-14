// EasyScript VM tests (docs/03_EASYSCRIPT.md section 9): valid use + at least
// one error case per feature. No SDL2. Run via ctest.
#include "framebuffer.h"
#include "input.h"
#include "vm.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <string>

namespace {
struct TestHost : bravo::GameHost {
  std::mt19937 rng{12345};
  double random01() override {
    std::uniform_real_distribution<double> d(0.0, 1.0);
    return d(rng);
  }
};

bravo::LoadedScript load(const std::string& src, bravo::GameHost& host,
                         bravo::Framebuffer& fb, bravo::InputState& in) {
  host.fb = &fb;
  host.input = &in;
  return bravo::loadScript(src, "test.es", host);
}
bool call(bravo::LoadedScript& ls, const char* fn, bravo::Value& out, std::string& err,
          std::vector<bravo::Value> args = {}) {
  return ls.vm->callFunction(fn, args, out, err);
}
} // namespace

int main() {
  using namespace bravo;

  // 1) Example program from the spec minimally: movement into globals.
  {
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load(R"ES(
let player_x = 24
let player_y = 48
function update(dt) {
    if button("left") { player_x -= 60 * dt }
    if button("right") { player_x += 60 * dt }
}
function draw() {
    clear(0)
    rect(player_x, player_y, 8, 8, 15)
}
)ES", host, fb, in);
    assert(ls.ok);
    Value out; std::string err;
    // press right via input state
    Buttons raw; raw.set(Button::Right, true);
    in.beginStep(raw);
    assert(call(ls, "update", out, err, {Value::number(0.5)}));
    assert(call(ls, "draw", out, err));
    // 24 + 60*0.5 = 54 -> rect at x=54,y=48 size 8, color 15
    assert(fb.getPixel(54, 48) == 15);
    assert(fb.getPixel(61, 55) == 15);
    assert(fb.getPixel(62, 48) == 0);
    delete ls.vm;
  }

  // 2) Arithmetic, comparisons, logic, string concat, arrays, for..in, while.
  {
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load(R"ES(
let total = 0
let label = "sum"
function compute(n) {
    let i = 0
    while i < n { total += i
        i += 1 }
    for x in [10, 20, 30] { total += x }
    return total
}
function check() {
    if 1 + 2 * 3 == 7 and not false { return "ok" } else { return "bad" }
}
)ES", host, fb, in);
    assert(ls.ok);
    Value out; std::string err;
    assert(call(ls, "compute", out, err, {Value::number(4)}));
    // sum 0+1+2+3=6, plus 10+20+30=60 -> 66
    assert(out.type == Value::Number && out.num == 66);
    assert(call(ls, "check", out, err));
    assert(out.type == Value::String && out.str == "ok");
    delete ls.vm;
  }

  // 3) Text drawing through API.
  {
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load(R"ES(
function draw() {
    clear(0)
    text(4, 4, "HI", 15)
}
)ES", host, fb, in);
    assert(ls.ok);
    Value out; std::string err;
    assert(call(ls, "draw", out, err));
    assert(fb.getPixel(4, 4) == 15); // H left column lit at row 0
    delete ls.vm;
  }

  // 4) Errors: unknown variable assignment; unknown button; div by zero;
  //    instruction limit on infinite loop.
  {
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load("function f() { nope = 1 }\n", host, fb, in);
    assert(ls.ok);
    Value out; std::string err;
    assert(!call(ls, "f", out, err));
    assert(err.find("nope") != std::string::npos);
    delete ls.vm;
  }
  {
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load("function f() { return button(\"jump\") }\n", host, fb, in);
    assert(ls.ok);
    Value out; std::string err;
    assert(!call(ls, "f", out, err));
    assert(err.find("jump") != std::string::npos);
    delete ls.vm;
  }
  {
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load("function f() { return 1 / 0 }\n", host, fb, in);
    assert(ls.ok);
    Value out; std::string err;
    assert(!call(ls, "f", out, err));
    delete ls.vm;
  }
  {
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load("function f() { while true { } }\n", host, fb, in);
    assert(ls.ok);
    ls.vm->setInstructionLimit(5000);
    Value out; std::string err;
    assert(!call(ls, "f", out, err));
    assert(err.find("limit") != std::string::npos);
    delete ls.vm;
  }
  {
    // The budget is per call, not per session: a busy draw() that runs every
    // frame must keep working. This used to kill every game after ~1M total
    // instructions, i.e. a couple of seconds of play.
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load("let n = 0\nfunction tick() {\n  let i = 0\n  while i < 4000 {\n"
                   "    n += 1\n    i += 1\n  }\n  return n\n}\n",
                   host, fb, in);
    assert(ls.ok);
    ls.vm->setInstructionLimit(100000); // far below the total workload below
    Value out; std::string err;
    for (int frame = 0; frame < 100; ++frame) assert(call(ls, "tick", out, err));
    assert(out.type == Value::Number);
    assert(out.num == 400000.0);        // 100 frames x 4000 steps, no error
    delete ls.vm;
  }
  {
    // parse error is reported with location, load fails cleanly
    TestHost host; Framebuffer fb; InputState in;
    auto ls = load("let x = \n", host, fb, in);
    assert(!ls.ok);
    assert(!ls.error.empty());
    delete ls.vm;
  }

  std::cout << "easyscript_test: PASS\n";
  return 0;
}
