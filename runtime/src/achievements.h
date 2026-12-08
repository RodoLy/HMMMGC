// Recomp Achievements: RecompLauncher's achievements (third_party/rl_achievements), which
// RecompLauncher checks with rules on the console's memory once a frame.
//
// Recomp Achievements: los logros de RecompLauncher, que RecompLauncher revisa con reglas sobre
// la memoria de la consola una vez por cuadro.
//
// The list of achievements is not in the game: RecompLauncher sends it when it starts the game,
// and checks its rules here, on MEM1 as the console has it. Started any other way (the
// launcher of the package, a terminal), every call below does nothing. RL_ACH_TEST=1 (or the
// path of a list) in the environment shows what would be sent, for testing without
// RecompLauncher (rl_achievements_test.log, in the folder the game is started from).
//
// Unlocks count on RecompLauncher's leaderboards (Ranked) unless something made them easier:
// a cheat of the Cheats tab. The turbo (fast forward), the options of the
// picture and the sound, the controls and the mods (their quality of life ones and those of
// the story) do not change that.
//
// Everything here runs on the game's thread.
#pragma once

namespace achievements {

// Once, when the game's memory is in place and the mods are loaded (main.cpp), before the first
// frame. `cheats_on`: a cheat of the Cheats tab is running.
void start(bool cheats_on);

// Once per frame of the game (30 a second, aurora_host::present_frame), never per frame made in
// between: checks the list's rules on the game's memory.
void frame();

// The game read its save from the memory card (storage/card_natives.cpp). Told at the next frame,
// once however many reads loading a save takes.
void save_read();


}  // namespace achievements
