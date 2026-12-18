// See mouse_cursor.h.

#include "input/mouse_cursor.h"

#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>

namespace mouse_cursor {

namespace {

// How long the mouse rests before the arrow goes.
constexpr Uint64 RESTING_MILLISECONDS = 3000;

Uint64 g_last_moved = 0;
bool g_hidden = false;

void show() {
    g_last_moved = SDL_GetTicks();
    if (g_hidden) {
        SDL_ShowCursor();
        g_hidden = false;
    }
}

}  // namespace

void handle_event(const SDL_Event& event) {
    switch (event.type) {
    case SDL_EVENT_MOUSE_MOTION:
        if (event.motion.which != SDL_TOUCH_MOUSEID) {
            show();
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event.button.which != SDL_TOUCH_MOUSEID) {
            show();
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (event.wheel.which != SDL_TOUCH_MOUSEID) {
            show();
        }
        break;
    default:
        break;
    }
}

void update(bool menu_open) {
    if (menu_open) {
        show();
        return;
    }
    if (!g_hidden && SDL_GetTicks() - g_last_moved >= RESTING_MILLISECONDS) {
        SDL_HideCursor();
        g_hidden = true;
    }
}

}  // namespace mouse_cursor
