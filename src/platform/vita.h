// PlayStation Vita platform layer (built only with VitaSDK, where __vita__ is defined).
// - paths on the memory card (ux0:data/...)
// - CPU / GPU clocks and the size of the C heap
// - the controls: the sticks and buttons drive a cursor drawn on screen, the front touch screen acts as the mouse
#pragma once
#ifdef __vita__

#include <SDL3/SDL.h>

#include <string>

namespace sc2k::vita {

// The player's SimCity 2000 files (SIMCITY.EXE, BITMAPS/, CITIES/, SOUNDS/ ...): copy the Windows 95 installation here.
inline constexpr const char* kDataDir = "ux0:data/sc2k";
// Settings, saved cities and the log of this port.
inline constexpr const char* kPortDir = "ux0:data/sc2k-port";

// Called first in main(): clocks, folders, stderr into ux0:data/sc2k-port/log.txt, SDL hints.
void init();
// Shows an error on screen (the Vita has no console); used when the game files are missing or fail to load.
void fatal(const std::string& message);

// The screen of the Vita.
inline constexpr int kScreenW = 960;
inline constexpr int kScreenH = 544;

// Controls. Each frame update() reads the gamepad and pushes ordinary SDL mouse / keyboard / wheel events, so the game
// handles them exactly like a desktop mouse and keyboard.
//
//   left stick      the cursor              cross      left click (hold to drag: roads, zones ...)
//   right stick     scroll the map          circle     right click (shortcut menu; hold to drag-scroll)
//   d-pad           scroll the map / move in menus
//   L / R           zoom out / in           triangle   budget (in menus and dialogs: Enter)
//   start           pause menu (Esc)        square     pause / resume the simulation
//   select          rotate the map          touch      tap and drag like a mouse
class Input {
public:
    void open();
    void close();
    // Every event from SDL_PollEvent: gamepads plugged in, the touch screen moves the cursor.
    void handleEvent(const SDL_Event& e);
    // Once per frame, before polling events. menuMode: a title screen, menu or dialog has the input (the d-pad sends
    // arrow keys and triangle sends Enter instead of scrolling the map). panX / panY receive the map scroll in pixels.
    void update(Uint64 dtMs, bool menuMode, int& panX, int& panY);
    // Draws the cursor; scale converts window pixels into the renderer's logical pixels.
    void drawCursor(SDL_Renderer* r, float scale) const;

private:
    void pushMotion();
    void pushButton(Uint8 button, bool down);
    void pushKey(SDL_Keycode key, SDL_Scancode sc, SDL_Keymod mod, bool down);
    void pushWheel(float y);

    SDL_Gamepad* pad_ = nullptr;
    SDL_Window* window_ = nullptr;
    float x_ = kScreenW / 2.f, y_ = kScreenH / 2.f;
    bool visible_ = true;
    bool prev_[SDL_GAMEPAD_BUTTON_COUNT] = {};
    Uint64 repeatAt_[SDL_GAMEPAD_BUTTON_COUNT] = {};
    Uint64 now_ = 0;
};

}  // namespace sc2k::vita

#endif
