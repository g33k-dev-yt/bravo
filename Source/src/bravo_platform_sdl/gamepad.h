#pragma once
#include "input.h"
#include <string>

namespace bravo {

// Platform-independent mapping from a gamepad snapshot to Bravo buttons.
// The SDL adapter feeds raw SDL gamepad state into this struct; tests
// exercise it without any hardware.
struct GamepadSnapshot {
  bool dpadUp = false, dpadDown = false, dpadLeft = false, dpadRight = false;
  float axisX = 0.f, axisY = 0.f; // -1..1, left stick
  bool buttonA = false, buttonB = false;     // south / east (XBox-style)
  bool buttonStart = false, buttonSelect = false;
  float deadzone = 0.35f;
};

inline Buttons buttonsFromGamepad(const GamepadSnapshot& g) {
  Buttons b;
  b.set(Button::Up, g.dpadUp || g.axisY < -g.deadzone);
  b.set(Button::Down, g.dpadDown || g.axisY > g.deadzone);
  b.set(Button::Left, g.dpadLeft || g.axisX < -g.deadzone);
  b.set(Button::Right, g.dpadRight || g.axisX > g.deadzone);
  b.set(Button::A, g.buttonA);
  b.set(Button::B, g.buttonB);
  b.set(Button::Start, g.buttonStart);
  b.set(Button::Select, g.buttonSelect);
  return b;
}

// Raw joystick state as exposed on the R36S (ArkOS): all controls are plain
// joystick buttons, so SDL_GameController only works if a mapping exists.
// Button indices verified on device (dov/r36s-programming):
//   0=B 1=A 2=X 3=Y 4=L1 5=R1 6=L2 7=R2 8=Up 9=Down 10=Left 11=Right
//   12=Select 13=Start 16=F(n), axes 0/1 = left stick
struct R36sJoystickState {
  bool b0 = false, b1 = false, b8 = false, b9 = false;
  bool b10 = false, b11 = false, b12 = false, b13 = false;
  float axisX = 0.f, axisY = 0.f;
  float deadzone = 0.35f;
};

// Built-in "leave the game" combo: Select+Start held briefly. This works on
// any handheld (and on a desktop pad) without PortMaster/gptokeyb helpers.
inline bool isQuitCombo(const Buttons& b) {
  return b.get(Button::Select) && b.get(Button::Start);
}

inline Buttons buttonsFromR36sJoystick(const R36sJoystickState& j) {
  Buttons b;
  b.set(Button::A, j.b1);
  b.set(Button::B, j.b0);
  b.set(Button::Up, j.b8 || j.axisY < -j.deadzone);
  b.set(Button::Down, j.b9 || j.axisY > j.deadzone);
  b.set(Button::Left, j.b10 || j.axisX < -j.deadzone);
  b.set(Button::Right, j.b11 || j.axisX > j.deadzone);
  b.set(Button::Select, j.b12);
  b.set(Button::Start, j.b13);
  return b;
}

} // namespace bravo
