// The mouse's arrow goes away when the mouse rests.
//
// La flecha del ratón se va cuando el ratón se queda quieto.
//
// The game is played with a controller or the keyboard, and the arrow stayed over the picture
// wherever the mouse was left. Now it hides once the mouse has not moved for a few seconds, and
// comes back as soon as it moves, is clicked or its wheel turns. While the options menu is open
// (in_game_menu.h), which the mouse can use, it stays.
#pragma once

#include <SDL3/SDL_events.h>

namespace mouse_cursor {

// Called for each of the game's SDL events (aurora_host.cpp).
void handle_event(const SDL_Event& event);

// Called once per frame of the game (aurora_host.cpp): hides the arrow when the mouse has rested.
void update(bool menu_open);

}  // namespace mouse_cursor
