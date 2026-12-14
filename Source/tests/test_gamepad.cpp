// Stage 6 tests: gamepad snapshot -> virtual buttons mapping (no hardware).
#include "gamepad.h"
#include <cassert>
#include <iostream>

int main() {
  using namespace bravo;
  // D-pad
  GamepadSnapshot g;
  g.dpadRight = true;
  g.buttonA = true;
  Buttons b = buttonsFromGamepad(g);
  assert(b.get(Button::Right) && b.get(Button::A));
  assert(!b.get(Button::Left) && !b.get(Button::B));

  // Analog stick past deadzone drives directions; inside deadzone does not.
  GamepadSnapshot s;
  s.axisY = -0.9f;
  s.axisX = 0.1f;
  Buttons sb = buttonsFromGamepad(s);
  assert(sb.get(Button::Up));
  assert(!sb.get(Button::Left) && !sb.get(Button::Right));

  // Start/Select
  GamepadSnapshot t;
  t.buttonStart = true;
  t.buttonSelect = true;
  t.buttonB = true;
  Buttons tb = buttonsFromGamepad(t);
  assert(tb.get(Button::Start) && tb.get(Button::Select) && tb.get(Button::B));

  // R36S raw joystick: buttons are plain joystick indices (no SDL mapping).
  R36sJoystickState r;
  r.b1 = true;                     // physical A
  r.b10 = true;                    // d-pad left
  r.b13 = true;                    // Start
  Buttons rb = buttonsFromR36sJoystick(r);
  assert(rb.get(Button::A) && rb.get(Button::Left) && rb.get(Button::Start));
  assert(!rb.get(Button::B) && !rb.get(Button::Right) && !rb.get(Button::Up));

  R36sJoystickState r2;
  r2.b0 = true;                    // physical B
  r2.b12 = true;                   // Select
  r2.axisX = 0.95f;                // left stick right
  Buttons rb2 = buttonsFromR36sJoystick(r2);
  assert(rb2.get(Button::B) && rb2.get(Button::Select) && rb2.get(Button::Right));
  assert(!rb2.get(Button::A) && !rb2.get(Button::Left));

  // Exit combo: Select+Start together (built-in, no PortMaster needed).
  Buttons combo;
  combo.set(Button::Select, true);
  combo.set(Button::Start, true);
  assert(isQuitCombo(combo));
  combo.set(Button::Start, false);
  assert(!isQuitCombo(combo));
  assert(!isQuitCombo(Buttons{}));

  std::cout << "gamepad_test: PASS\n";
  return 0;
}
