// See achievements.h.

#include "achievements.h"

#include "guest_memory.h"

#include <rl_achievements.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#ifndef HMMM_PACKAGE_VERSION
#define HMMM_PACKAGE_VERSION "dev"
#endif

namespace achievements {
namespace {

// The console's name for the library, and the addresses of the list's rules: those of
// RetroAchievements' GameCube (rcheevos' RC_CONSOLE_GAMECUBE), 0x00000000 to 0x017FFFFF for
// MEM1, which the game sees at 0x80000000. The bytes are as the console keeps them, big-endian:
// the rules say so in their sizes.
constexpr const char* CONSOLE = "gc";

// RecompLauncher's id for this game: none yet, so the launcher goes by its own.
constexpr const char* GAME_ID = nullptr;

bool g_started = false;
bool g_save_read = false;   // since the last frame

// The library reads MEM1 by its physical address, where guest_memory keeps it at the start of
// the guest space. Another address is one the console does not have.
uint32_t read_main_memory(uint32_t address, uint8_t* buffer, uint32_t size, void*) {
    if (address >= guest_memory::MAIN_MEMORY_SIZE) {
        return 0;
    }
    const uint32_t count = std::min(size, guest_memory::MAIN_MEMORY_SIZE - address);
    std::memcpy(buffer, guest_memory::flat_base() + guest_memory::PHYSICAL_MAIN_MEMORY_BASE + address, count);
    return count;
}

}  // namespace

void start(bool cheats_on) {
    if (g_started) {
        return;
    }
    g_started = true;
    rl_ach_set_info(GAME_ID, HMMM_PACKAGE_VERSION);
    rl_ach_init(CONSOLE, read_main_memory, nullptr);
    if (cheats_on) {
        rl_ach_casual("cheats");
    }
    // What is still waiting goes out when the game closes (std::exit, aurora_host.cpp).
    std::atexit(rl_ach_shutdown);
}

void frame() {
    if (!g_started) {
        return;
    }
    if (g_save_read) {
        g_save_read = false;
        rl_ach_save_loaded();
    }
    rl_ach_frame();
}

void save_read() { g_save_read = true; }

}  // namespace achievements
