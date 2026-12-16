#include "sdl_window.h"
#include "game_library.h"
#include "gamepad.h"
#include "palette.h"
#include <SDL.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <vector>

namespace bravo {

namespace {

// Canonical key name for a physical key, matching input_map.h's list. Used only
// to build the scancode -> button table from the configurable InputMap (B5).
const char* keyNameForScancode(SDL_Scancode s) {
  switch (s) {
    case SDL_SCANCODE_UP: return "up";
    case SDL_SCANCODE_DOWN: return "down";
    case SDL_SCANCODE_LEFT: return "left";
    case SDL_SCANCODE_RIGHT: return "right";
    case SDL_SCANCODE_SPACE: return "space";
    case SDL_SCANCODE_RETURN: return "enter";
    case SDL_SCANCODE_KP_ENTER: return "kp_enter";
    case SDL_SCANCODE_LSHIFT: return "shift";
    case SDL_SCANCODE_RSHIFT: return "rshift";
    case SDL_SCANCODE_TAB: return "tab";
    case SDL_SCANCODE_BACKSPACE: return "backspace";
    case SDL_SCANCODE_ESCAPE: return "escape";
    case SDL_SCANCODE_COMMA: return "comma";
    case SDL_SCANCODE_PERIOD: return "period";
    case SDL_SCANCODE_MINUS: return "minus";
    case SDL_SCANCODE_EQUALS: return "equals";
    case SDL_SCANCODE_SLASH: return "slash";
    case SDL_SCANCODE_BACKSLASH: return "backslash";
    case SDL_SCANCODE_SEMICOLON: return "semicolon";
    case SDL_SCANCODE_APOSTROPHE: return "apostrophe";
    case SDL_SCANCODE_LEFTBRACKET: return "lbracket";
    case SDL_SCANCODE_RIGHTBRACKET: return "rbracket";
    case SDL_SCANCODE_GRAVE: return "grave";
    case SDL_SCANCODE_DELETE: return "delete";
    case SDL_SCANCODE_HOME: return "home";
    case SDL_SCANCODE_END: return "end";
    case SDL_SCANCODE_PAGEUP: return "pageup";
    case SDL_SCANCODE_PAGEDOWN: return "pagedown";
    case SDL_SCANCODE_INSERT: return "insert";
    case SDL_SCANCODE_F1: return "f1";
    case SDL_SCANCODE_F2: return "f2";
    case SDL_SCANCODE_F3: return "f3";
    case SDL_SCANCODE_F4: return "f4";
    case SDL_SCANCODE_F5: return "f5";
    case SDL_SCANCODE_F6: return "f6";
    case SDL_SCANCODE_F7: return "f7";
    case SDL_SCANCODE_F8: return "f8";
    case SDL_SCANCODE_F9: return "f9";
    case SDL_SCANCODE_F10: return "f10";
    case SDL_SCANCODE_F11: return "f11";
    case SDL_SCANCODE_F12: return "f12";
    default: break;
  }
  if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) {
    static const char* letters[] = {"a","b","c","d","e","f","g","h","i","j","k","l","m",
                                    "n","o","p","q","r","s","t","u","v","w","x","y","z"};
    return letters[s - SDL_SCANCODE_A];
  }
  if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_9) {
    static const char* digits[] = {"1","2","3","4","5","6","7","8","9"};
    return digits[s - SDL_SCANCODE_1];
  }
  if (s == SDL_SCANCODE_0) return "0";
  return nullptr;
}

bool padButton(SDL_GameControllerButton b, Button& out) {
  switch (b) {
    case SDL_CONTROLLER_BUTTON_DPAD_UP: out = Button::Up; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: out = Button::Down; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: out = Button::Left; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: out = Button::Right; return true;
    case SDL_CONTROLLER_BUTTON_A: out = Button::A; return true;
    case SDL_CONTROLLER_BUTTON_B: out = Button::B; return true;
    case SDL_CONTROLLER_BUTTON_START: out = Button::Start; return true;
    case SDL_CONTROLLER_BUTTON_BACK: out = Button::Select; return true;
    default: return false;
  }
}

// Raw joystick indices used by the R36S and other unmapped handhelds.
bool rawButton(int i, Button& out) {
  switch (i) {
    case 0: out = Button::B; return true;
    case 1: out = Button::A; return true;
    case 8: out = Button::Up; return true;
    case 9: out = Button::Down; return true;
    case 10: out = Button::Left; return true;
    case 11: out = Button::Right; return true;
    case 13: out = Button::Start; return true;
    default: return false;
  }
}

} // namespace

SdlWindow::SdlWindow() = default;
SdlWindow::~SdlWindow() { shutdown(); }

bool SdlWindow::init(std::string& errorOut) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
    errorOut = SDL_GetError();
    return false;
  }
  // Small screens (R36S 640x480, handhelds) go fullscreen; desktop windowed.
  SDL_DisplayMode dm{};
  Uint32 flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;
  int w = 640, h = 480;
  if (SDL_GetDesktopDisplayMode(0, &dm) == 0 && dm.w > 0 && dm.h > 0) {
    if (dm.w <= 800 && dm.h <= 600) {
      w = dm.w;
      h = dm.h;
      flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }
  }
  window_ = SDL_CreateWindow("Bravo \u2014 Moron Bytes Game Studio",
                             SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
  if (!window_) { errorOut = SDL_GetError(); SDL_Quit(); return false; }

  renderer_ = SDL_CreateRenderer(static_cast<SDL_Window*>(window_), -1,
                                 SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!renderer_) {
    renderer_ = SDL_CreateRenderer(static_cast<SDL_Window*>(window_), -1, SDL_RENDERER_SOFTWARE);
  }
  if (!renderer_) { errorOut = SDL_GetError(); shutdown(); return false; }

  texture_ = SDL_CreateTexture(static_cast<SDL_Renderer*>(renderer_),
                               SDL_PIXELFORMAT_RGBA8888,
                               SDL_TEXTUREACCESS_STREAMING,
                               Framebuffer::kWidth, Framebuffer::kHeight);
  if (!texture_) { errorOut = SDL_GetError(); shutdown(); return false; }

  // Take keyboard focus on purpose: a freshly created window is easy to miss on
  // desktop, and keys would silently go to whatever still has focus.
  SDL_RaiseWindow(static_cast<SDL_Window*>(window_));

  // Keyboard mapping (B5): defaults unless bravo_data/input.json overrides it.
  // A malformed file never blocks the game - it is reported and defaults stay.
  inputMap_ = InputMap::defaults();
  {
    std::ifstream f(defaultInputMapPath(), std::ios::binary);
    if (f) {
      std::ostringstream ss;
      ss << f.rdbuf();
      InputMap parsed;
      std::string inputErr;
      if (parseInputMap(ss.str(), parsed, inputErr)) {
        inputMap_ = std::move(parsed);
      } else {
        std::cerr << "Bravo: " << inputErr << " - uzywam domyslnego mapowania klawiszy\n";
        std::cerr.flush();
      }
    }
  }
  keyToButton_.assign(SDL_NUM_SCANCODES, -1);
  for (int sc = 0; sc < SDL_NUM_SCANCODES; ++sc) {
    const char* name = keyNameForScancode(static_cast<SDL_Scancode>(sc));
    if (!name) continue;
    for (int b = 0; b < kButtonCount; ++b) {
      for (const auto& keyName : inputMap_.keys[static_cast<size_t>(b)]) {
        if (keyName == name) {
          keyToButton_[static_cast<size_t>(sc)] = b;
          break;
        }
      }
      if (keyToButton_[static_cast<size_t>(sc)] >= 0) break;
    }
  }

  initialized_ = true;
  quit_ = false;
  return true;
}

bool SdlWindow::keyButton(int scancode, Button& out) const {
  if (scancode < 0 || scancode >= static_cast<int>(keyToButton_.size())) return false;
  const int b = keyToButton_[static_cast<size_t>(scancode)];
  if (b < 0) return false;
  out = static_cast<Button>(b);
  return true;
}

void SdlWindow::refreshGamepad() {
  if (gamepad_ || joystick_) return;
  int n = SDL_NumJoysticks();
  for (int i = 0; i < n; ++i) {
    if (SDL_IsGameController(i)) {
      gamepad_ = SDL_GameControllerOpen(i);
      if (gamepad_) return;
    }
  }
  // No SDL controller mapping (typical for the R36S): fall back to the raw
  // joystick so the built-in controls still work.
  for (int i = 0; i < n; ++i) {
    joystick_ = SDL_JoystickOpen(i);
    if (joystick_) return;
  }
}

void SdlWindow::setTitle(const std::string& title) {
  if (window_) SDL_SetWindowTitle(static_cast<SDL_Window*>(window_), title.c_str());
}

void SdlWindow::toggleFullscreen() {
  if (!window_) return;
  fullscreen_ = !fullscreen_;
  SDL_SetWindowFullscreen(static_cast<SDL_Window*>(window_),
                          fullscreen_ ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

bool SdlWindow::pollEvents() {
  refreshGamepad();
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT) quit_ = true;
    if (e.type == SDL_CONTROLLERDEVICEADDED) refreshGamepad();
    if (e.type == SDL_JOYDEVICEADDED && !gamepad_ && !joystick_) refreshGamepad();
    if (e.type == SDL_CONTROLLERDEVICEREMOVED && gamepad_ &&
        e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(
                               static_cast<SDL_GameController*>(gamepad_)))) {
      SDL_GameControllerClose(static_cast<SDL_GameController*>(gamepad_));
      gamepad_ = nullptr;
    }
    if (e.type == SDL_JOYDEVICEREMOVED && joystick_ &&
        e.jdevice.which == SDL_JoystickInstanceID(static_cast<SDL_Joystick*>(joystick_))) {
      SDL_JoystickClose(static_cast<SDL_Joystick*>(joystick_));
      joystick_ = nullptr;
    }
    if (e.type == SDL_KEYDOWN) {
      // Screenshot (F12) and debug overlay (F3) are runtime keys, not game
      // buttons: they keep working even if the mapping was changed (B1/B4).
      if (e.key.keysym.sym == SDLK_F12 && !e.key.repeat) {
        screenshotRequested_ = true;
        continue;
      }
      if (e.key.keysym.sym == SDLK_F3 && !e.key.repeat) {
        debugToggleRequested_ = true;
        continue;
      }
      Button b;
      if (keyButton(e.key.keysym.scancode, b)) latch_.note(b);
      else if (e.key.keysym.sym == SDLK_ESCAPE) {
        if (escapeOpensMenu_) latch_.note(Button::Start);
        else quit_ = true;
      }
      else if (e.key.keysym.sym == SDLK_F11) toggleFullscreen();
    }
    if (e.type == SDL_CONTROLLERBUTTONDOWN) {
      Button b;
      if (padButton(static_cast<SDL_GameControllerButton>(e.cbutton.button), b)) latch_.note(b);
    }
    if (e.type == SDL_JOYBUTTONDOWN) {
      Button b;
      if (!gamepad_ && rawButton(e.jbutton.button, b)) latch_.note(b);
    }
  }
  // L1+R1 takes a screenshot on handhelds without a keyboard (B4). Edge
  // triggered, so holding the shoulders saves exactly one frame.
  bool shotCombo = false;
  if (gamepad_) {
    auto* gc = static_cast<SDL_GameController*>(gamepad_);
    shotCombo = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) &&
                SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
  } else if (joystick_) {
    shotCombo = SDL_JoystickGetButton(static_cast<SDL_Joystick*>(joystick_), 4) &&
                SDL_JoystickGetButton(static_cast<SDL_Joystick*>(joystick_), 5);
  }
  if (shotCombo && !shotComboHeld_) screenshotRequested_ = true;
  shotComboHeld_ = shotCombo;
  // Select+Start (about half a second) quits, so the port can always leave the
  // game even when PortMaster/gptokeyb is not installed.
  if (gamepad_ || joystick_) {
    if (isQuitCombo(buttons())) {
      if (++quitHold_ >= 30) quit_ = true;
    } else {
      quitHold_ = 0;
    }
  }
  return !quit_;
}

bool SdlWindow::present(const Framebuffer& fb) { return present(fb, kTestPalette); }

bool SdlWindow::present(const Framebuffer& fb, const Palette& palette) {
  if (!initialized_) return false;
  auto* renderer = static_cast<SDL_Renderer*>(renderer_);

  std::vector<std::uint32_t> px(Framebuffer::kPixels);
  // SDL_PIXELFORMAT_RGBA8888 is 0xRRGGBBAA; rgba8888() owns that layout.
  for (int i = 0; i < Framebuffer::kPixels; ++i)
    px[i] = rgba8888(palette[fb.pixels[i]]);
  SDL_UpdateTexture(static_cast<SDL_Texture*>(texture_), nullptr, px.data(),
                    Framebuffer::kWidth * sizeof(std::uint32_t));

  int ww = 0, wh = 0;
  SDL_GetRendererOutputSize(renderer, &ww, &wh);
  // Nearest-neighbor is enforced by SDL_RenderCopy + texture scaling hint below.
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

  // Integer scale with letterboxing (preserve aspect, no blur).
  int scale = std::min(ww / Framebuffer::kWidth, wh / Framebuffer::kHeight);
  if (scale < 1) scale = 1;
  int dw = Framebuffer::kWidth * scale, dh = Framebuffer::kHeight * scale;
  SDL_Rect dst{(ww - dw) / 2, (wh - dh) / 2, dw, dh};

  SDL_SetRenderDrawColor(renderer, 0x17, 0x1A, 0x21, 255);
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, static_cast<SDL_Texture*>(texture_), nullptr, &dst);
  SDL_RenderPresent(renderer);
  return true;
}

Buttons SdlWindow::buttons() const {
  Buttons b;
  if (!initialized_) return b;
  // Merge gamepad (R36S physical buttons) into the same virtual buttons.
  if (gamepad_) {
    auto* gc = static_cast<SDL_GameController*>(gamepad_);
    GamepadSnapshot g;
    g.dpadUp = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_UP);
    g.dpadDown = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_DOWN);
    g.dpadLeft = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
    g.dpadRight = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    g.buttonA = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_A);
    g.buttonB = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_B);
    g.buttonStart = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_START);
    g.buttonSelect = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_BACK);
    g.axisX = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f;
    g.axisY = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f;
    b = buttonsFromGamepad(g);
  } else if (joystick_) {
    auto* js = static_cast<SDL_Joystick*>(joystick_);
    auto btn = [&](int i) -> bool {
      return i < SDL_JoystickNumButtons(js) && SDL_JoystickGetButton(js, i) != 0;
    };
    R36sJoystickState j;
    j.b0 = btn(0);
    j.b1 = btn(1);
    j.b8 = btn(8);
    j.b9 = btn(9);
    j.b10 = btn(10);
    j.b11 = btn(11);
    j.b12 = btn(12);
    j.b13 = btn(13);
    if (SDL_JoystickNumAxes(js) > 1) {
      j.axisX = SDL_JoystickGetAxis(js, 0) / 32767.f;
      j.axisY = SDL_JoystickGetAxis(js, 1) / 32767.f;
    }
    b = buttonsFromR36sJoystick(j);
  }
  const Uint8* k = SDL_GetKeyboardState(nullptr);
  if (k) {
    // Keyboard ORs into the gamepad state (either device can drive a button).
    for (int sc = 0; sc < SDL_NUM_SCANCODES; ++sc) {
      if (!k[sc]) continue;
      Button btn;
      if (keyButton(sc, btn)) b.set(btn, true);
    }
  }
  return latch_.merge(b); // short taps that started and ended between frames
}

void SdlWindow::shutdown() {
  if (joystick_) { SDL_JoystickClose(static_cast<SDL_Joystick*>(joystick_)); joystick_ = nullptr; }
  if (gamepad_) { SDL_GameControllerClose(static_cast<SDL_GameController*>(gamepad_)); gamepad_ = nullptr; }
  if (texture_) { SDL_DestroyTexture(static_cast<SDL_Texture*>(texture_)); texture_ = nullptr; }
  if (renderer_) { SDL_DestroyRenderer(static_cast<SDL_Renderer*>(renderer_)); renderer_ = nullptr; }
  if (window_) { SDL_DestroyWindow(static_cast<SDL_Window*>(window_)); window_ = nullptr; }
  if (initialized_) { SDL_Quit(); initialized_ = false; }
}

} // namespace bravo
