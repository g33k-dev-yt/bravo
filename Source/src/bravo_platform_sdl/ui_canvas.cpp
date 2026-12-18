#include "ui_canvas.h"
#include "font3x5.h"
#include "input.h"
#include <SDL.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace bravo {

UiCanvas::UiCanvas() = default;
UiCanvas::~UiCanvas() { destroy(); }

bool UiCanvas::create(const std::string& title, int w, int h, std::string& errorOut) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) { errorOut = SDL_GetError(); return false; }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
  // First click on an inactive window must work instead of being swallowed to
  // gain focus (Windows drops it by default, which feels broken in a launcher).
  SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
  if (w <= 0 || h <= 0) {
    // Use the real screen: 1920x1080 on desktop, 640x480 on R36S.
    SDL_DisplayMode dm{};
    if (SDL_GetDesktopDisplayMode(0, &dm) == 0 && dm.w > 0 && dm.h > 0) {
      w = dm.w;
      h = dm.h;
    } else {
      w = 1280;
      h = 720;
    }
  }
  window_ = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                             w, h, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
  if (!window_) { errorOut = SDL_GetError(); SDL_Quit(); return false; }
  renderer_ = SDL_CreateRenderer(static_cast<SDL_Window*>(window_), -1,
                                 SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!renderer_) {
    // Software fallback (needed under SDL_VIDEODRIVER=dummy for screenshots).
    renderer_ = SDL_CreateRenderer(static_cast<SDL_Window*>(window_), -1, SDL_RENDERER_SOFTWARE);
  }
  if (!renderer_) { errorOut = SDL_GetError(); destroy(); return false; }
  width_ = w; height_ = h;
  // Take keyboard focus on purpose; a new window that does not own it makes
  // every key press vanish into the previous app.
  SDL_RaiseWindow(static_cast<SDL_Window*>(window_));
  return true;
}

void UiCanvas::setTextInput(bool on) {
  if (!window_ || on == textInputOn_) return;
  textInputOn_ = on;
  if (on) SDL_StartTextInput();
  else SDL_StopTextInput();
}

void UiCanvas::destroy() {
  if (textInputOn_) { SDL_StopTextInput(); textInputOn_ = false; }
  for (auto& [k, t] : textures_) { (void)k; SDL_DestroyTexture(static_cast<SDL_Texture*>(t)); }
  textures_.clear();
  if (joystick_) { SDL_JoystickClose(static_cast<SDL_Joystick*>(joystick_)); joystick_ = nullptr; }
  if (gamepad_) {
    SDL_GameControllerClose(static_cast<SDL_GameController*>(gamepad_));
    gamepad_ = nullptr;
  }
  if (renderer_) { SDL_DestroyRenderer(static_cast<SDL_Renderer*>(renderer_)); renderer_ = nullptr; }
  if (window_) { SDL_DestroyWindow(static_cast<SDL_Window*>(window_)); window_ = nullptr; SDL_Quit(); }
}

void UiCanvas::setTitle(const std::string& t) {
  if (window_) SDL_SetWindowTitle(static_cast<SDL_Window*>(window_), t.c_str());
}

void UiCanvas::toggleFullscreen() {
  if (!window_) return;
  auto* w = static_cast<SDL_Window*>(window_);
  const bool full = (SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
  SDL_SetWindowFullscreen(w, full ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

void UiCanvas::begin(Color bg) {
  auto* r = static_cast<SDL_Renderer*>(renderer_);
  if (!r) return;
  SDL_GetRendererOutputSize(r, &width_, &height_);
  SDL_SetRenderDrawColor(r, bg.r, bg.g, bg.b, 255);
  SDL_RenderClear(r);
}

void UiCanvas::end() {
  if (renderer_) SDL_RenderPresent(static_cast<SDL_Renderer*>(renderer_));
}

void UiCanvas::fill(UiRect rc, Color c) { fillAlpha(rc, c, 255); }

void UiCanvas::fillAlpha(UiRect rc, Color c, int a) {
  auto* r = static_cast<SDL_Renderer*>(renderer_);
  if (!r) return;
  SDL_Rect s{rc.x, rc.y, rc.w, rc.h};
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, static_cast<Uint8>(a));
  SDL_RenderFillRect(r, &s);
}

void UiCanvas::outline(UiRect rc, Color c) {
  auto* r = static_cast<SDL_Renderer*>(renderer_);
  if (!r) return;
  SDL_Rect s{rc.x, rc.y, rc.w, rc.h};
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
  SDL_RenderDrawRect(r, &s);
}

void UiCanvas::hline(int x, int y, int w, Color c) {
  fill(UiRect{x, y, w, 1}, c);
}

void UiCanvas::dither(UiRect rc, Color a, Color b, int cell) {
  if (rc.w <= 0 || rc.h <= 0) return;
  if (cell < 1) cell = 1;
  fill(rc, b);
  auto* r = static_cast<SDL_Renderer*>(renderer_);
  if (!r) return;
  SDL_SetRenderDrawColor(r, a.r, a.g, a.b, 255);
  for (int y = 0; y < rc.h; y += cell) {
    const int phase = ((y / cell) & 1) ? cell : 0;
    for (int x = phase; x < rc.w; x += cell * 2) {
      SDL_Rect px{rc.x + x, rc.y + y, std::min(cell, rc.w - x), std::min(cell, rc.h - y)};
      SDL_RenderFillRect(r, &px);
    }
  }
}

void UiCanvas::bevel(UiRect rc, Color face, Color light, Color dark, int t) {
  if (rc.w <= 0 || rc.h <= 0) return;
  fill(rc, face);
  if (t <= 0) return;
  fill(UiRect{rc.x, rc.y, rc.w, t}, light);
  fill(UiRect{rc.x, rc.y, t, rc.h}, light);
  fill(UiRect{rc.x, rc.y + rc.h - t, rc.w, t}, dark);
  fill(UiRect{rc.x + rc.w - t, rc.y, t, rc.h}, dark);
}

void UiCanvas::vgrad(UiRect rc, Color top, Color bottom) {
  if (rc.h <= 0) return;
  for (int i = 0; i < rc.h; ++i) {
    float t = rc.h > 1 ? static_cast<float>(i) / static_cast<float>(rc.h - 1) : 0.f;
    Color c{static_cast<std::uint8_t>(top.r + (bottom.r - top.r) * t),
            static_cast<std::uint8_t>(top.g + (bottom.g - top.g) * t),
            static_cast<std::uint8_t>(top.b + (bottom.b - top.b) * t)};
    fill(UiRect{rc.x, rc.y + i, rc.w, 1}, c);
  }
}

int UiCanvas::textWidth(const std::string& s, int scale) const {
  int best = 0, cur = 0;
  for (char ch : s) {
    if (ch == '\n') { best = std::max(best, cur); cur = 0; continue; }
    cur += 4 * scale;
  }
  return std::max(best, cur);
}

int UiCanvas::text(int x, int y, const std::string& s, Color c, int scale, int maxX) {
  auto* r = static_cast<SDL_Renderer*>(renderer_);
  if (!r || scale <= 0) return 0;
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
  int cx = x, cy = y, startX = x, maxUsed = 0;
  for (char ch : s) {
    if (ch == '\n') { maxUsed = std::max(maxUsed, cx - startX); cx = startX; cy += 7 * scale; continue; }
    if (ch == ' ') { cx += 4 * scale; continue; }
    const auto& g = glyphFor(ch);
    for (int row = 0; row < 5; ++row)
      for (int col = 0; col < 3; ++col)
        if (g[row] & (1 << (2 - col))) {
          if (cx + col * scale >= maxX) continue;
          SDL_Rect px{cx + col * scale, cy + row * scale, scale, scale};
          SDL_RenderFillRect(r, &px);
        }
    cx += 4 * scale;
  }
  maxUsed = std::max(maxUsed, cx - startX);
  return maxUsed;
}

void UiCanvas::drawSheet(int key, const SpriteSheet& sheet, const Palette& pal,
                         UiRect dst, int srcX, int srcY, int srcW, int srcH) {
  auto* r = static_cast<SDL_Renderer*>(renderer_);
  if (!r || sheet.width <= 0 || sheet.height <= 0) return;
  auto it = textures_.find(key);
  if (it == textures_.end()) {
    SDL_Texture* tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                         SDL_TEXTUREACCESS_STATIC, sheet.width, sheet.height);
    if (!tex) return;
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    std::vector<std::uint32_t> px(static_cast<size_t>(sheet.width) * sheet.height);
    for (int y = 0; y < sheet.height; ++y)
      for (int x = 0; x < sheet.width; ++x) {
        std::uint8_t v = sheet.pixels[static_cast<size_t>(y * sheet.width + x)];
        Color c = (static_cast<int>(v) == sheet.transparentIndex) ? Color{0, 0, 0}
                                                                  : pal[v];
        std::uint8_t a = (static_cast<int>(v) == sheet.transparentIndex) ? 0 : 255;
        px[static_cast<size_t>(y * sheet.width + x)] =
            (static_cast<std::uint32_t>(c.r) << 24) | (static_cast<std::uint32_t>(c.g) << 16) |
            (static_cast<std::uint32_t>(c.b) << 8) | a;
      }
    SDL_UpdateTexture(tex, nullptr, px.data(), sheet.width * static_cast<int>(sizeof(std::uint32_t)));
    textures_[key] = tex;
  }
  SDL_Rect src{srcX, srcY, srcW, srcH};
  SDL_Rect d{dst.x, dst.y, dst.w, dst.h};
  SDL_RenderCopy(r, static_cast<SDL_Texture*>(textures_[key]), &src, &d);
}

void UiCanvas::drawSheetScaled(int key, const SpriteSheet& sheet,
                               const Palette& pal, UiRect dst) {
  drawSheet(key, sheet, pal, dst, 0, 0, sheet.width, sheet.height);
}

void UiCanvas::drawSheetFit(int key, const SpriteSheet& sheet, const Palette& pal,
                            UiRect box) {
  if (sheet.width <= 0 || sheet.height <= 0 || box.w <= 0 || box.h <= 0) return;
  float sx = static_cast<float>(box.w) / static_cast<float>(sheet.width);
  float sy = static_cast<float>(box.h) / static_cast<float>(sheet.height);
  float s = sx < sy ? sx : sy;
  int w = std::max(1, static_cast<int>(sheet.width * s));
  int h = std::max(1, static_cast<int>(sheet.height * s));
  drawSheet(key, sheet, pal, UiRect{box.x + (box.w - w) / 2, box.y + (box.h - h) / 2, w, h},
            0, 0, sheet.width, sheet.height);
}

void UiCanvas::drawRgbaFit(int key, int w, int h, const std::vector<std::uint8_t>& rgba, UiRect box) {
  auto* r = static_cast<SDL_Renderer*>(renderer_);
  if (!r || w <= 0 || h <= 0 || box.w <= 0 || box.h <= 0 ||
      rgba.size() < static_cast<size_t>(w) * h * 4) return;
  auto it = textures_.find(key);
  if (it == textures_.end()) {
    SDL_Texture* tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!tex) return;
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    // Match the proven cover-art path: pack RGBA into the same 32-bit layout.
    std::vector<std::uint32_t> px(static_cast<size_t>(w) * h);
    for (size_t i = 0, n = px.size(); i < n; ++i) {
      px[i] = (static_cast<std::uint32_t>(rgba[i * 4 + 0]) << 24) |
              (static_cast<std::uint32_t>(rgba[i * 4 + 1]) << 16) |
              (static_cast<std::uint32_t>(rgba[i * 4 + 2]) << 8) |
              (static_cast<std::uint32_t>(rgba[i * 4 + 3]));
    }
    const int rc = SDL_UpdateTexture(tex, nullptr, px.data(), w * static_cast<int>(sizeof(std::uint32_t)));
    if (std::getenv("BRAVO_UI_DEBUG")) {
      std::ofstream dbg("bravo_ui_debug.log");
      dbg << "tex " << w << "x" << h << " box " << box.x << "," << box.y << " "
          << box.w << "x" << box.h << " update=" << rc << " err=" << SDL_GetError()
          << " rgba0=" << static_cast<int>(rgba[0]) << "," << static_cast<int>(rgba[1]) << ","
          << static_cast<int>(rgba[2]) << "," << static_cast<int>(rgba[3]) << "\n";
      dbg << "rgba@1960=" << static_cast<int>(rgba[1960]) << ","
          << static_cast<int>(rgba[1961]) << "," << static_cast<int>(rgba[1962]) << ","
          << static_cast<int>(rgba[1963]) << "\n";
      dbg << "px@490=" << std::hex << px[490] << std::dec << "\n";
    }
    textures_[key] = tex;
  }
  float sx = static_cast<float>(box.w) / static_cast<float>(w);
  float sy = static_cast<float>(box.h) / static_cast<float>(h);
  float s = sx < sy ? sx : sy;
  UiRect d{box.x + (box.w - static_cast<int>(w * s)) / 2,
           box.y + (box.h - static_cast<int>(h * s)) / 2,
           std::max(1, static_cast<int>(w * s)), std::max(1, static_cast<int>(h * s))};
  if (std::getenv("BRAVO_UI_LOGO_DEBUG")) {
    d = UiRect{20, 120, w, h}; // 1:1, no scaling, for diagnosis
  }
  SDL_Rect dst{d.x, d.y, d.w, d.h};
  SDL_RenderCopy(r, static_cast<SDL_Texture*>(textures_[key]), nullptr, &dst);
}

bool UiCanvas::capture(const std::string& ppmPath) {
  auto* r = static_cast<SDL_Renderer*>(renderer_);
  if (!r || width_ <= 0 || height_ <= 0) return false;
  const int pitch = width_ * 3;
  std::vector<std::uint8_t> px(static_cast<size_t>(pitch) * height_);
  if (SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_RGB24, px.data(), pitch) != 0) return false;
  std::ofstream f(ppmPath, std::ios::binary);
  if (!f) return false;
  f << "P6\n" << width_ << " " << height_ << "\n255\n";
  f.write(reinterpret_cast<const char*>(px.data()), static_cast<std::streamsize>(px.size()));
  return static_cast<bool>(f);
}

bool UiCanvas::poll(UiInput& in) {
  in = UiInput{};
  openDevices();
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    switch (e.type) {
      case SDL_QUIT:
        return false;
      case SDL_KEYDOWN: {
        // While a text field is focused, WASD must type letters instead of
        // moving the selection; arrows still navigate the filtered list.
        const bool typing = SDL_IsTextInputActive() == SDL_TRUE;
        switch (e.key.keysym.sym) {
          case SDLK_ESCAPE: in.quit = true; break;
          case SDLK_UP: in.up = true; break;
          case SDLK_DOWN: in.down = true; break;
          case SDLK_LEFT: in.left = true; break;
          case SDLK_RIGHT: in.right = true; break;
          case SDLK_w: if (!typing) in.up = true; break;
          case SDLK_s: if (!typing) in.down = true; break;
          case SDLK_a: if (!typing) in.left = true; break;
          case SDLK_d: if (!typing) in.right = true; break;
          // Space is deliberately NOT a confirm key: it is a normal character
          // in the search field, and treating it as "play" kicked the user out
          // of the field while typing a title with a space in it.
          case SDLK_RETURN: case SDLK_KP_ENTER: in.confirm = true; break;
          case SDLK_BACKSPACE: in.back = true; break;
          // One-shot actions ignore auto-repeat: holding R must not rescan the
          // library every 30 ms, and holding L must not flip the language.
          case SDLK_r: if (!e.key.repeat) in.rescan = true; break;
          case SDLK_l: if (!e.key.repeat) in.language = true; break;
          case SDLK_t: if (!e.key.repeat && !typing) in.sort = true; break;
          // Collection keys are one-shot too. They must not fire while a name
          // or search field has focus, otherwise typing "cats" would create,
          // rename and delete shelves mid-word.
          case SDLK_n: if (!e.key.repeat && !typing) in.newCollection = true; break;
          case SDLK_c: if (!e.key.repeat && !typing) in.collectToggle = true; break;
          case SDLK_x: if (!e.key.repeat && !typing) in.rename = true; break;
          case SDLK_DELETE: if (!e.key.repeat && !typing) in.deleteItem = true; break;
          case SDLK_i: if (!e.key.repeat && !typing) in.importScan = true; break;
          case SDLK_F11: if (!e.key.repeat) in.fullscreen = true; break;
          case SDLK_SLASH: in.searchFocus = true; break;
          default: break;
        }
        break;
      }
      case SDL_TEXTINPUT:
        for (const char* p = e.text.text; *p; ++p)
          if (*p >= 32 && *p < 127) in.text += *p;
        break;
      case SDL_MOUSEBUTTONDOWN:
        if (e.button.button == SDL_BUTTON_LEFT) {
          in.click = true;
          in.mouseX = e.button.x;
          in.mouseY = e.button.y;
        }
        break;
      case SDL_MOUSEMOTION:
        in.mouseX = e.motion.x;
        in.mouseY = e.motion.y;
        break;
      case SDL_MOUSEWHEEL:
        if (e.wheel.y > 0) in.scrollUp = true;
        if (e.wheel.y < 0) in.scrollDown = true;
        break;
      case SDL_CONTROLLERDEVICEADDED:
        openDevices();
        break;
      case SDL_CONTROLLERDEVICEREMOVED:
        if (gamepad_ &&
            e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(
                                    static_cast<SDL_GameController*>(gamepad_)))) {
          SDL_GameControllerClose(static_cast<SDL_GameController*>(gamepad_));
          gamepad_ = nullptr;
        }
        break;
      case SDL_JOYDEVICEADDED:
        openDevices();
        break;
      case SDL_JOYDEVICEREMOVED:
        if (joystick_ &&
            e.jdevice.which == SDL_JoystickInstanceID(static_cast<SDL_Joystick*>(joystick_))) {
          SDL_JoystickClose(static_cast<SDL_Joystick*>(joystick_));
          joystick_ = nullptr;
        }
        break;
      case SDL_CONTROLLERBUTTONDOWN:
        switch (e.cbutton.button) {
          case SDL_CONTROLLER_BUTTON_DPAD_UP: in.up = true; break;
          case SDL_CONTROLLER_BUTTON_DPAD_DOWN: in.down = true; break;
          case SDL_CONTROLLER_BUTTON_DPAD_LEFT: in.left = true; break;
          case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: in.right = true; break;
          case SDL_CONTROLLER_BUTTON_A: in.confirm = true; break;
          case SDL_CONTROLLER_BUTTON_B: in.back = true; in.cancel = true; break;
          case SDL_CONTROLLER_BUTTON_START: in.confirm = true; break;
          case SDL_CONTROLLER_BUTTON_BACK: in.back = true; in.cancel = true; break;
          case SDL_CONTROLLER_BUTTON_Y: in.language = true; break;
          case SDL_CONTROLLER_BUTTON_X: in.importScan = true; break;
          // Shoulders manage collections on a pad (R36S has L1/R1):
          // L1 toggles the selected game, R1 creates a shelf.
          case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: in.collectToggle = true; break;
          case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: in.newCollection = true; break;
          default: break;
        }
        break;
      case SDL_CONTROLLERAXISMOTION:
        handleAxis(e.caxis.axis, static_cast<float>(e.caxis.value) / 32767.f, in);
        break;
      case SDL_JOYBUTTONDOWN:
        // Raw pad (R36S): the same indices used by the runtime's fallback.
        // 0=B 1=A 3=Y 8..11=D-pad 13=Start.
        switch (e.jbutton.button) {
          case 0: in.back = true; in.cancel = true; break;
          case 1: in.confirm = true; break;
          case 3: in.language = true; break;
          case 2: in.importScan = true; break; // X
          case 4: in.collectToggle = true; break; // L1
          case 5: in.newCollection = true; break; // R1
          case 8: in.up = true; break;
          case 9: in.down = true; break;
          case 10: in.left = true; break;
          case 11: in.right = true; break;
          case 13: in.confirm = true; break;
          default: break;
        }
        break;
      case SDL_JOYAXISMOTION:
        handleAxis(e.jaxis.axis, static_cast<float>(e.jaxis.value) / 32767.f, in);
        break;
      case SDL_JOYHATMOTION:
        if (e.jhat.value & SDL_HAT_UP) in.up = true;
        if (e.jhat.value & SDL_HAT_DOWN) in.down = true;
        if (e.jhat.value & SDL_HAT_LEFT) in.left = true;
        if (e.jhat.value & SDL_HAT_RIGHT) in.right = true;
        break;
      default:
        break;
    }
  }
  return true;
}

void UiCanvas::openDevices() {
  if (gamepad_ || joystick_) return;
  const int n = SDL_NumJoysticks();
  for (int i = 0; i < n; ++i) {
    if (!SDL_IsGameController(i)) continue;
    gamepad_ = SDL_GameControllerOpen(i);
    if (gamepad_) return;
  }
  for (int i = 0; i < n; ++i) {
    joystick_ = SDL_JoystickOpen(i);
    if (joystick_) return;
  }
}

// Left stick -> one direction event per push (hysteresis 0.55 / 0.30), so a
// held stick does not scroll the list at 60 events per second.
void UiCanvas::handleAxis(int axis, float v, UiInput& in) {
  if (axis != 0 && axis != 1) return;
  const int neg = axis == 0 ? 2 : 0; // left | up
  const int pos = axis == 0 ? 3 : 1; // right | down
  if (v > 0.55f) {
    if (!axisLatch_[pos]) {
      axisLatch_[pos] = true;
      if (axis == 0) in.right = true;
      else in.down = true;
    }
  } else if (v < -0.55f) {
    if (!axisLatch_[neg]) {
      axisLatch_[neg] = true;
      if (axis == 0) in.left = true;
      else in.up = true;
    }
  } else if (v > -0.3f && v < 0.3f) {
    axisLatch_[neg] = false;
    axisLatch_[pos] = false;
  }
}

} // namespace bravo
