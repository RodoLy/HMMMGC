// The controller that plays: the last one a button was pressed on.
//
// El control que juega: el último en el que se apretó un botón.
//
// The game is for one player and reads controller 1 only. aurora gives each controller a port as
// it connects, so with two (a handheld's own, such as a Retroid Pocket's, and a Bluetooth Xbox
// controller) the second one was controller 2 and did nothing in the game, although the launcher,
// which takes any controller, answered to it. Now a button pressed on any controller makes it
// controller 1, and the one that was there takes its port: picking a controller up is enough.
#pragma once

#include <SDL3/SDL_events.h>

namespace active_controller {

// Called for each of the game's SDL events (aurora_host.cpp).
void handle_event(const SDL_Event& event);

}  // namespace active_controller
