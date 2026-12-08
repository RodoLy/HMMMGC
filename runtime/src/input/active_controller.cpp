// See active_controller.h.

#include "input/active_controller.h"

#include "runtime_log.h"

#include <SDL3/SDL_gamepad.h>
#include <dolphin/pad.h>

namespace active_controller {

namespace {

constexpr u32 PLAYING_PORT = PAD_CHAN0;

// aurora's index of a controller (PADSetPortForIndex takes it), from the port SDL says it has:
// aurora keeps SDL's player index the same as its port.
int32_t index_of(SDL_JoystickID controller) {
    const int port = SDL_GetGamepadPlayerIndexForID(controller);
    if (port < 0 || port >= PAD_MAX_CONTROLLERS) {
        return -1;
    }
    return PADGetIndexForPort(static_cast<u32>(port));
}

}  // namespace

void handle_event(const SDL_Event& event) {
    if (event.type != SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        return;
    }
    const int port = SDL_GetGamepadPlayerIndexForID(event.gbutton.which);
    if (port == static_cast<int>(PLAYING_PORT)) {
        return;
    }
    const int32_t pressed = index_of(event.gbutton.which);
    if (pressed < 0) {
        return;
    }
    // The one that played goes to the port the new one leaves, so that it keeps one.
    const int32_t playing = PADGetIndexForPort(PLAYING_PORT);
    PADSetPortForIndex(static_cast<u32>(pressed), PLAYING_PORT);
    if (playing >= 0 && port >= 0) {
        PADSetPortForIndex(static_cast<u32>(playing), static_cast<u32>(port));
    }
    const char* name = SDL_GetGamepadNameForID(event.gbutton.which);
    runtime_log::info("input", "%s plays as controller 1 (a button was pressed on it)",
                      name != nullptr ? name : "a controller");
}

}  // namespace active_controller
