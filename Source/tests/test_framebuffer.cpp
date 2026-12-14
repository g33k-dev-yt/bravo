// bravo_core tests: framebuffer drawing + input edges (no SDL2). Run via ctest.
#include "framebuffer.h"
#include "input.h"
#include "palette.h"
#include <cassert>
#include <iostream>

int main() {
  bravo::Framebuffer fb;
  assert(bravo::Framebuffer::kWidth == 160);
  assert(bravo::Framebuffer::kHeight == 120);

  // RGBA8888 packing (regression): alpha belongs in the LOW byte. Packing it
  // high turned every game pixel's alpha into a full red channel on screen.
  assert(bravo::rgba8888(bravo::Color{0xFF, 0x00, 0x00}) == 0xFF0000FFu);
  assert(bravo::rgba8888(bravo::Color{0x00, 0xFF, 0x00}) == 0x00FF00FFu);
  assert(bravo::rgba8888(bravo::Color{0x00, 0x00, 0xFF}) == 0x0000FFFFu);
  assert(bravo::rgba8888(bravo::Color{0xB7, 0xF3, 0x4C}) == 0xB7F34CFFu);
  assert(bravo::rgba8888(bravo::Color{0x12, 0x34, 0x56}, 0x00) == 0x12345600u);
  // The red channel of any packed pixel with alpha=255 must be the actual red.
  assert(((bravo::rgba8888(bravo::Color{0x17, 0x1A, 0x21}) >> 24) & 0xFF) == 0x17);

  // --- 256-color palette: indices above 15 must survive drawing (regression) ---
  {
    bravo::Framebuffer big;
    big.clear(200);
    assert(big.getPixel(0, 0) == 200);
    big.setPixel(5, 5, 255);
    assert(big.getPixel(5, 5) == 255);
    big.fillRect(10, 10, 3, 3, 201);
    assert(big.getPixel(12, 12) == 201);
    big.outlineRect(20, 20, 6, 6, 202);
    assert(big.getPixel(20, 20) == 202);
    // The default palette really has distinct entries up to 255.
    assert(bravo::kTestPalette[16].r != bravo::kTestPalette[240].r ||
           bravo::kTestPalette[16].g != bravo::kTestPalette[240].g);
    assert(bravo::kTestPalette[15].r == 0 && bravo::kTestPalette[15].g == 0);
  }

  // --- PressLatch: a tap shorter than one frame must still reach the game ---
  {
    bravo::PressLatch latch;
    bravo::Buttons raw;            // nothing held: the key was already released
    assert(latch.merge(raw).get(bravo::Button::A) == false);
    latch.note(bravo::Button::A);
    assert(latch.merge(raw).get(bravo::Button::A) == true);   // press survives
    latch.clear();
    assert(latch.merge(raw).get(bravo::Button::A) == false);  // consumed once
    // Held buttons pass through and the latch never clears them.
    bravo::Buttons held;
    held.set(bravo::Button::Left, true);
    latch.note(bravo::Button::Right);
    bravo::Buttons both = latch.merge(held);
    assert(both.get(bravo::Button::Left) && both.get(bravo::Button::Right));
  }

  // --- InputState edges still work on top of a merged snapshot ---
  {
    bravo::InputState in;
    bravo::PressLatch latch;
    latch.note(bravo::Button::Start);
    in.beginStep(latch.merge(bravo::Buttons{}));
    assert(in.pressed(bravo::Button::Start));
    assert(!in.button(bravo::Button::A));
    latch.clear();
    in.beginStep(latch.merge(bravo::Buttons{}));
    assert(!in.pressed(bravo::Button::Start));
    assert(in.released(bravo::Button::Start));
  }

  fb.clear(5);
  for (int y = 0; y < 120; ++y)
    for (int x = 0; x < 160; ++x)
      assert(fb.getPixel(x, y) == 5);

  assert(fb.setPixel(10, 20, 2));
  assert(fb.getPixel(10, 20) == 2);
  assert(!fb.setPixel(-1, 0, 1));
  assert(!fb.setPixel(160, 0, 1));

  // fillRect + clipping
  fb.clear(0);
  fb.fillRect(-2, -2, 6, 6, 3);
  assert(fb.getPixel(0, 0) == 3);
  assert(fb.getPixel(3, 3) == 3);
  assert(fb.getPixel(4, 4) == 0);

  // outlineRect
  fb.clear(0);
  fb.outlineRect(10, 10, 5, 4, 7);
  assert(fb.getPixel(10, 10) == 7 && fb.getPixel(14, 13) == 7);
  assert(fb.getPixel(12, 11) == 0);

  // line (Bresenham): endpoints + midpoint-ish
  fb.clear(0);
  fb.line(0, 0, 9, 9, 8);
  assert(fb.getPixel(0, 0) == 8 && fb.getPixel(9, 9) == 8 && fb.getPixel(4, 4) == 8);

  // text: 'A' top row pattern 010 -> pixel (1,0) set, (0,0) not
  fb.clear(0);
  int w = fb.text(0, 0, "A", 14);
  assert(w == 4);
  assert(fb.getPixel(1, 0) == 14);
  assert(fb.getPixel(0, 0) != 14);

  // input: names + edges
  bravo::Button b;
  assert(bravo::buttonFromName("up", b) && b == bravo::Button::Up);
  assert(bravo::buttonFromName("select", b) && b == bravo::Button::Select);
  assert(!bravo::buttonFromName("nope", b));

  bravo::InputState in;
  bravo::Buttons raw; raw.set(bravo::Button::A, true);
  in.beginStep(raw);
  assert(in.button(bravo::Button::A) && in.pressed(bravo::Button::A) && !in.released(bravo::Button::A));
  in.beginStep(raw); // still held -> not "pressed" again
  assert(in.button(bravo::Button::A) && !in.pressed(bravo::Button::A));
  bravo::Buttons none;
  in.beginStep(none);
  assert(in.released(bravo::Button::A) && !in.button(bravo::Button::A));

  // default background is palette index 0 (#171A21)
  bravo::Framebuffer fresh;
  assert(fresh.getPixel(0, 0) == bravo::kDefaultBg);
  auto c = bravo::kTestPalette[bravo::kDefaultBg];
  assert(c.r == 0x17 && c.g == 0x1A && c.b == 0x21);

  std::cout << "bravo_core_test: PASS\n";
  return 0;
}
