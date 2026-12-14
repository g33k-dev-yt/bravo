// Expansion tests: camera applies to ALL geometry, multiline text,
// string comparisons.
#include "framebuffer.h"
#include "input.h"
#include "vm.h"
#include <cassert>
#include <iostream>
#include <random>

namespace {
struct Host : bravo::GameHost {
  std::mt19937 rng{9};
  std::uniform_real_distribution<double> d{0.0, 1.0};
  double random01() override { return d(rng); }
};
} // namespace

int main() {
  using namespace bravo;
  Framebuffer fb; InputState in; Host host;
  host.fb = &fb; host.input = &in;
  auto ls = loadScript(R"ES(
function draw() {
    clear(0)
    camera(10, 10)
    pixel(12, 12, 2)
    rect(20, 20, 4, 4, 3)
    outline(30, 30, 5, 5, 4)
    line(40, 40, 44, 44, 5)
    text(50, 50, "Hi\nYo", 6)
}
function cmp() {
    return ["a" < "b", "b" > "a", "x" == "x", "a" >= "b"]
}
let nums = [1, 2, 3]
function bump() {
    nums[0] += 10
    nums[1] -= 1
    nums[2] *= 3
    return nums
}
)ES", "test.es", host);
  assert(ls.ok);
  Value out; std::string err;
  assert(ls.vm->callFunction("draw", {}, out, err));
  // camera (10,10): world (12,12) -> screen (2,2)
  assert(fb.getPixel(2, 2) == 2);
  assert(fb.getPixel(10, 10) == 3);   // rect 20,20 -> 10,10
  assert(fb.getPixel(20, 20) == 4);   // outline corner 30,30 -> 20,20
  assert(fb.getPixel(30, 30) == 5);   // line start 40,40 -> 30,30
  // multiline text: "Yo" second line 7px lower, x reset to 40 on screen
  bool foundSecondLine = false;
  for (int x = 40; x < 48; ++x) if (fb.getPixel(x, 47) == 6) foundSecondLine = true;
  assert(foundSecondLine);
  assert(ls.vm->callFunction("cmp", {}, out, err));
  assert(out.type == Value::Array && out.arr->size() == 4);
  assert((*out.arr)[0].boolean && (*out.arr)[1].boolean);
  assert((*out.arr)[2].boolean && !(*out.arr)[3].boolean);
  // compound assignment must target the element, not the array itself
  assert(ls.vm->callFunction("bump", {}, out, err));
  assert(out.type == Value::Array && out.arr->size() == 3);
  assert((*out.arr)[0].num == 11);
  assert((*out.arr)[1].num == 1);
  assert((*out.arr)[2].num == 9);
  delete ls.vm;
  std::cout << "expansions_test: PASS\n";
  return 0;
}
