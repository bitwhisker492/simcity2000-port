#ifdef __vita__
#include "platform/vita.h"

#include <psp2/io/stat.h>
#include <psp2/power.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>

// Size of the C heap (malloc / new). The game itself needs little; the rest of the Vita's memory stays for SDL's
// GPU buffers and the audio.
extern "C" {
unsigned int _newlib_heap_size_user = 192 * 1024 * 1024;
}

namespace sc2k::vita {

void init() {
    scePowerSetArmClockFrequency(444);   // the simulation and the software renderer run on the CPU
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    sceIoMkdir(kPortDir, 0777);
    sceIoMkdir((std::string(kPortDir) + "/saves").c_str(), 0777);
    std::freopen((std::string(kPortDir) + "/log.txt").c_str(), "w", stderr);
    SDL_SetHint(SDL_HINT_VITA_TOUCH_MOUSE_DEVICE, "0");   // only the front touch screen acts as the mouse
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
}

void fatal(const std::string& message) {
    std::fprintf(stderr, "fatal: %s\n", message.c_str());
    std::fflush(stderr);
    if (!SDL_WasInit(SDL_INIT_VIDEO)) SDL_Init(SDL_INIT_VIDEO);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SC2K", message.c_str(), nullptr);
}

void Input::open() {
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "gamepad: %s\n", SDL_GetError()); return; }
    int n = 0;
    if (SDL_JoystickID* ids = SDL_GetGamepads(&n)) {
        if (n > 0) pad_ = SDL_OpenGamepad(ids[0]);
        SDL_free(ids);
    }
}

void Input::close() {
    if (pad_) SDL_CloseGamepad(pad_);
    pad_ = nullptr;
}

void Input::handleEvent(const SDL_Event& e) {
    switch (e.type) {
        case SDL_EVENT_GAMEPAD_ADDED:
            if (!pad_) pad_ = SDL_OpenGamepad(e.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (pad_ && SDL_GetGamepadID(pad_) == e.gdevice.which) close();
            break;
        case SDL_EVENT_MOUSE_MOTION:   // a finger on the screen: the cursor jumps there and hides
            if (e.motion.which == SDL_TOUCH_MOUSEID) { x_ = e.motion.x; y_ = e.motion.y; visible_ = false; }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e.button.which == SDL_TOUCH_MOUSEID) { x_ = e.button.x; y_ = e.button.y; visible_ = false; }
            break;
        default: break;
    }
}

void Input::pushMotion() {
    SDL_Event ev{};
    ev.type = SDL_EVENT_MOUSE_MOTION;
    ev.motion.timestamp = SDL_GetTicksNS();
    ev.motion.which = 1;   // not SDL_TOUCH_MOUSEID: handleEvent() leaves the cursor alone
    ev.motion.x = x_;
    ev.motion.y = y_;
    ev.motion.state = (prev_[SDL_GAMEPAD_BUTTON_SOUTH] ? SDL_BUTTON_LMASK : 0) | (prev_[SDL_GAMEPAD_BUTTON_EAST] ? SDL_BUTTON_RMASK : 0);
    SDL_PushEvent(&ev);
}

void Input::pushButton(Uint8 button, bool down) {
    SDL_Event ev{};
    ev.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    ev.button.timestamp = SDL_GetTicksNS();
    ev.button.which = 1;
    ev.button.button = button;
    ev.button.down = down;
    ev.button.clicks = 1;
    ev.button.x = x_;
    ev.button.y = y_;
    SDL_PushEvent(&ev);
}

void Input::pushKey(SDL_Keycode key, SDL_Scancode sc, SDL_Keymod mod, bool down) {
    SDL_Event ev{};
    ev.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    ev.key.timestamp = SDL_GetTicksNS();
    ev.key.key = key;
    ev.key.scancode = sc;
    ev.key.mod = mod;
    ev.key.down = down;
    SDL_PushEvent(&ev);
}

void Input::pushWheel(float y) {
    SDL_Event ev{};
    ev.type = SDL_EVENT_MOUSE_WHEEL;
    ev.wheel.timestamp = SDL_GetTicksNS();
    ev.wheel.which = 1;
    ev.wheel.y = y;
    ev.wheel.mouse_x = x_;
    ev.wheel.mouse_y = y_;
    ev.wheel.direction = SDL_MOUSEWHEEL_NORMAL;
    SDL_PushEvent(&ev);
}

void Input::update(Uint64 dtMs, bool menuMode, int& panX, int& panY) {
    panX = panY = 0;
    now_ += dtMs;
    if (!pad_) return;
    const float dt = static_cast<float>(std::min<Uint64>(dtMs, 100)) / 1000.f;

    auto axis = [&](SDL_GamepadAxis a) {   // -1..1 with a dead zone and a quadratic curve (fine control near the centre)
        const float v = static_cast<float>(SDL_GetGamepadAxis(pad_, a)) / 32767.f;
        const float dz = 0.18f;
        if (std::fabs(v) < dz) return 0.f;
        const float t = (std::fabs(v) - dz) / (1.f - dz);
        return std::copysign(std::min(t * t, 1.f), v);
    };

    // left stick: the cursor
    const float lx = axis(SDL_GAMEPAD_AXIS_LEFTX), ly = axis(SDL_GAMEPAD_AXIS_LEFTY);
    if (lx != 0.f || ly != 0.f) {
        const float speed = 700.f;   // pixels per second at full tilt
        x_ = std::clamp(x_ + lx * speed * dt, 0.f, static_cast<float>(kScreenW - 1));
        y_ = std::clamp(y_ + ly * speed * dt, 0.f, static_cast<float>(kScreenH - 1));
        visible_ = true;
        pushMotion();
    }

    // right stick: scroll the map (the camera moves the other way to the stick, like dragging the map)
    const float rx = axis(SDL_GAMEPAD_AXIS_RIGHTX), ry = axis(SDL_GAMEPAD_AXIS_RIGHTY);
    if (!menuMode) {
        const float speed = 900.f;
        panX -= static_cast<int>(rx * speed * dt);
        panY -= static_cast<int>(ry * speed * dt);
    }

    bool cur[SDL_GAMEPAD_BUTTON_COUNT] = {};
    for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b) cur[b] = SDL_GetGamepadButton(pad_, static_cast<SDL_GamepadButton>(b));
    auto pressed = [&](SDL_GamepadButton b) { return cur[b] && !prev_[b]; };
    auto released = [&](SDL_GamepadButton b) { return !cur[b] && prev_[b]; };
    auto repeat = [&](SDL_GamepadButton b) {   // a press, then again every 110 ms after 400 ms held
        if (pressed(b)) { repeatAt_[b] = now_ + 400; return true; }
        if (cur[b] && now_ >= repeatAt_[b]) { repeatAt_[b] = now_ + 110; return true; }
        return false;
    };
    auto tap = [&](SDL_Keycode k, SDL_Scancode sc, SDL_Keymod mod = SDL_KMOD_NONE) { pushKey(k, sc, mod, true); pushKey(k, sc, mod, false); };

    // the mouse buttons (prev_ is updated after so pushMotion() above used the old state)
    if (pressed(SDL_GAMEPAD_BUTTON_SOUTH)) { visible_ = true; pushButton(SDL_BUTTON_LEFT, true); }
    if (released(SDL_GAMEPAD_BUTTON_SOUTH)) pushButton(SDL_BUTTON_LEFT, false);
    if (pressed(SDL_GAMEPAD_BUTTON_EAST)) { visible_ = true; pushButton(SDL_BUTTON_RIGHT, true); }
    if (released(SDL_GAMEPAD_BUTTON_EAST)) pushButton(SDL_BUTTON_RIGHT, false);

    // zoom: the game counts two wheel notches per zoom level
    if (pressed(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)) pushWheel(-2.f);
    if (pressed(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) pushWheel(2.f);

    if (pressed(SDL_GAMEPAD_BUTTON_START)) tap(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE);
    if (pressed(SDL_GAMEPAD_BUTTON_BACK)) tap(SDLK_R, SDL_SCANCODE_R);
    if (pressed(SDL_GAMEPAD_BUTTON_NORTH)) {
        if (menuMode) tap(SDLK_RETURN, SDL_SCANCODE_RETURN);
        else tap(SDLK_B, SDL_SCANCODE_B, SDL_KMOD_LCTRL);
    }
    if (pressed(SDL_GAMEPAD_BUTTON_WEST) && !menuMode) tap(SDLK_P, SDL_SCANCODE_P, SDL_KMOD_LCTRL);

    // d-pad: arrows in menus, scrolling on the map
    struct Dir { SDL_GamepadButton b; SDL_Keycode k; SDL_Scancode sc; int dx, dy; };
    static const Dir kDirs[4] = {{SDL_GAMEPAD_BUTTON_DPAD_UP, SDLK_UP, SDL_SCANCODE_UP, 0, 1},
                                 {SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDLK_DOWN, SDL_SCANCODE_DOWN, 0, -1},
                                 {SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDLK_LEFT, SDL_SCANCODE_LEFT, 1, 0},
                                 {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDLK_RIGHT, SDL_SCANCODE_RIGHT, -1, 0}};
    for (const Dir& d : kDirs) {
        if (menuMode) { if (repeat(d.b)) tap(d.k, d.sc); }
        else if (cur[d.b]) { panX += d.dx * 12; panY += d.dy * 12; }
    }

    std::copy(std::begin(cur), std::end(cur), std::begin(prev_));
}

void Input::drawCursor(SDL_Renderer* r, float scale) const {
    if (!visible_ || !pad_) return;
    // a small arrow, white with a black outline
    static const char* kArrow[] = {
        "X          ", "XX         ", "X.X        ", "X..X       ", "X...X      ", "X....X     ", "X.....X    ", "X......X   ",
        "X.......X  ", "X........X ", "X.....XXXXX", "X..X..X    ", "X.X X..X   ", "XX  X..X   ", "X    X..X  ", "     X..X  ", "      XX   "};
    const float px = x_ * scale, py = y_ * scale;
    const float s = std::max(1.f, scale);
    for (int row = 0; row < static_cast<int>(sizeof kArrow / sizeof *kArrow); ++row)
        for (int col = 0; kArrow[row][col]; ++col) {
            const char c = kArrow[row][col];
            if (c == ' ') continue;
            if (c == 'X') SDL_SetRenderDrawColor(r, 0, 0, 0, 255); else SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
            const SDL_FRect px1{px + col * s, py + row * s, s, s};
            SDL_RenderFillRect(r, &px1);
        }
}

}  // namespace sc2k::vita
#endif
