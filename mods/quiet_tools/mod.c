/*
 * quiet_tools: the character no longer shouts while charging a tool.
 * quiet_tools: el personaje ya no grita al cargar una herramienta.
 *
 * How the game plays the shout (found in its code; listened to in the game before calling it done):
 *
 *   - fn_80098214(emitter, sound) plays one of the game's sounds: it looks up the sound's {bank, index} pair in
 *     the table at 0x8025A418 (two bytes per sound) and plays it, or plays nothing when the bank is 0xFF. Bank 5
 *     is the player's voice (B05_PC_man.mlt or B05_PC_woman.mlt).
 *   - While a tool is charged (A held with a tool of a higher level), fn_8004C230 counts the charge's level and,
 *     on reaching levels 3, 4 and 5, plays sounds 27, 28 and 29 with fn_80098214: the three shouts, bank 5,
 *     indexes 4 to 6. Level 2 shows its effect with no sound. The tool's own sound when it hits (fn_8004CA0C)
 *     comes from other banks and is left alone.
 *   - Those three numbers are passed only there.
 *
 * What this mod does: at the entry of fn_80098214, when the sound is one of the three shouts, it changes it to
 * sound 21, whose bank is 0xFF: the game then plays nothing, as it does for its own silent sounds. A hook cannot
 * skip a function, but this ends it before it plays.
 *
 * It can be turned on and off while the game runs (runtime/src/mods/native_mods.cpp).
 *
 * Lo que hace: a la entrada de fn_80098214, si el sonido es uno de los tres gritos de la carga (27, 28 y 29,
 * del banco de la voz del personaje), lo cambia por el 21, que el juego no toca (su banco es 0xFF). El sonido
 * de la herramienta al golpear sigue igual.
 */

#include "hm_mm_mod.h"

#define MOD_ID "quiet_tools"

/* fn_80098214(emitter, sound): plays one of the game's sounds. */
#define PLAY_SOUND_FUNCTION DOLRECOMP_SYMBOL_fn_80098214
#define SOUND_REGISTER 4

/* The shouts at the charge's levels 3, 4 and 5 (fn_8004C230). */
#define FIRST_CHARGE_SHOUT 27u
#define LAST_CHARGE_SHOUT 29u
/* A sound whose bank is 0xFF in the game's table: fn_80098214 plays nothing for it. */
#define SILENT_SOUND 21u

/* At the entry of fn_80098214(emitter, sound). */
static void keep_quiet(CPUState* cpu)
{
    const uint32_t sound = cpu->gpr[SOUND_REGISTER];
    if (sound >= FIRST_CHARGE_SHOUT && sound <= LAST_CHARGE_SHOUT) {
        cpu->gpr[SOUND_REGISTER] = SILENT_SOUND;
    }
}

/* TEMPORARY: every sound the game plays, once for each (function, sound, caller). */
static uint32_t heard[256][3];
static unsigned int heard_count;
static void note_the_sound(CPUState* cpu, uint32_t function)
{
    const uint32_t sound = cpu->gpr[SOUND_REGISTER];
    const uint32_t caller = (uint32_t)cpu->lr;
    for (unsigned int i = 0; i < heard_count; i++) {
        if (heard[i][0] == function && heard[i][1] == sound && heard[i][2] == caller) {
            return;
        }
    }
    if (heard_count < 256) {
        heard[heard_count][0] = function;
        heard[heard_count][1] = sound;
        heard[heard_count][2] = caller;
        heard_count++;
    }
    HM_MM_LOG(MOD_ID, "TEMPORARY: fn_%08X sound %u from 0x%08X", (unsigned int)function, (unsigned int)sound,
              (unsigned int)caller);
}
static void note_80098214(CPUState* cpu) { note_the_sound(cpu, 0x80098214u); keep_quiet(cpu); }
static void note_800981B0(CPUState* cpu) { note_the_sound(cpu, 0x800981B0u); }
static void note_8009811C(CPUState* cpu) { note_the_sound(cpu, 0x8009811Cu); }

/* TEMPORARY: the voice sounds through fn_8004E0AC, with who asked, and the charge's level as it changes. */
static void note_voice(CPUState* cpu)
{
    const uint32_t sound = cpu->gpr[3];
    if ((sound >= 14 && sound <= 17) || sound == 59) {
        HM_MM_LOG(MOD_ID, "TEMPORARY: voice %u through fn_8004E0AC from 0x%08X", (unsigned int)sound,
                  (unsigned int)cpu->lr);
    }
}
static uint32_t last_level = 0xFFFFFFFFu;
static void note_level(CPUState* cpu)
{
    if (cpu->gpr[3] != last_level) {
        last_level = cpu->gpr[3];
        HM_MM_LOG(MOD_ID, "TEMPORARY: charge level %u", (unsigned int)last_level);
    }
}

static const ModernGekkoModHook hooks[] = {
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_8004E0AC, note_voice),
    RECOMP_HOOK_RETURN(DOLRECOMP_SYMBOL_fn_8004C230, note_level),
    RECOMP_HOOK(PLAY_SOUND_FUNCTION, note_80098214),
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_800981B0, note_800981B0),
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_8009811C, note_8009811C),
};

static const ModernGekkoModDesc descriptor = {
    .abi_version = MODERNGEKKO_MOD_ABI_VERSION,
    .cpu_abi_version = MODERNGEKKO_CPU_ABI_VERSION,
    .cpu_state_size = sizeof(CPUState),
    .game_id = HM_MM_GAME_ID,
    .id = MOD_ID,
    .version = "0.1.0",
    .display_name = "Quiet tools",
    .hooks = hooks,
    .num_hooks = HM_MM_ARRAY_COUNT(hooks),
};

MODERNGEKKO_MOD_EXPORT const ModernGekkoModDesc* moderngekko_get_mod(void)
{
    return &descriptor;
}
