/*
 * quiet_tools: the character no longer shouts when using a tool, normally or charged, at the levels the player chooses.
 * quiet_tools: el personaje ya no grita al usar una herramienta, normal o cargada, en los niveles que elija el jugador.
 *
 * How the game plays the shouts (found in its code, and logged in the game while charging tools):
 *
 *   - fn_80098214(emitter, sound) plays one of the game's sounds: it looks up the sound's {bank, index} pair in
 *     the table at 0x8025A418 and plays it, or plays nothing when the bank is 0xFF (sound 21 is one of those).
 *     Bank 5 is the player's voice (B05_PC_man.mlt or B05_PC_woman.mlt): sounds 14 to 17, 27 to 29 and 59.
 *   - fn_8004C230 counts the charge while A is held and returns its level, every frame: 0 or 1 without a
 *     charge, then 2 to 5 (how high it goes depends on the tool's level). On reaching levels 3, 4 and 5 it
 *     shouts, with sounds 27, 28 and 29.
 *   - When the charged tool is let go, fn_800256E0 plays its sounds through fn_8004E0AC(sound), and one of them
 *     is a shout: 15 at level 2, 16 at level 5 (as logged). The level is still the charge's then.
 *
 * What this mod does: it keeps the level that fn_8004C230 returned, and silences (with sound 21) the charge's
 * shout of a level and the shout when a tool charged to that level is let go, for each level the player chose.
 * The levels are named as the player sees them: the normal use is the game's levels 0 and 1 (no charge),
 * charge 1 is its level 2 and charge 4 its level 5. Each one has its variable, HM_MM_QUIET_TOOLS_NORMAL and
 * HM_MM_QUIET_TOOLS_CHARGE_1 to _4 ("1" silences it, the default; "0" keeps it), which the runtime sets from
 * settings.json and changes while the game runs (in_game_menu.cpp).
 *
 * Lo que hace: guarda el nivel de carga que da fn_8004C230 y silencia (con el sonido 21) el grito al llegar a un
 * nivel y el grito al soltar la herramienta con ese nivel (también sin cargarla, el uso normal), en los niveles
 * que eligió el jugador.
 */

#include <stdlib.h>

#include "hm_mm_mod.h"

#define MOD_ID "quiet_tools"

/* fn_80098214(emitter, sound): plays one of the game's sounds. */
#define PLAY_SOUND_FUNCTION DOLRECOMP_SYMBOL_fn_80098214
#define PLAY_SOUND_SOUND_REGISTER 4
/* fn_8004E0AC(sound): plays a sound of the player's actions with fn_80098214. */
#define ACTION_SOUND_FUNCTION DOLRECOMP_SYMBOL_fn_8004E0AC
#define ACTION_SOUND_SOUND_REGISTER 3
/* fn_8004C230: the charge's update, which returns its level. */
#define CHARGE_FUNCTION DOLRECOMP_SYMBOL_fn_8004C230
#define RETURN_REGISTER 3

/* The game's charge levels: below 2 the tool is used without a charge (the normal use), up to 5. */
#define FIRST_CHARGED_LEVEL 2u
#define LAST_CHARGED_LEVEL 5u
/* The player's levels: the normal use, then charges 1 to 4. */
#define LEVELS (LAST_CHARGED_LEVEL - FIRST_CHARGED_LEVEL + 2u)
/* The shouts on reaching levels 3, 4 and 5: sound 27 is level 3's. */
#define FIRST_CHARGE_SHOUT 27u
#define LAST_CHARGE_SHOUT 29u
#define LEVEL_OF_THE_FIRST_CHARGE_SHOUT 3u
/* The voice's sounds that the game plays when a charged tool is let go. */
#define FIRST_VOICE_SOUND 14u
#define LAST_VOICE_SOUND 17u
/* A sound whose bank is 0xFF in the game's table: fn_80098214 plays nothing for it. */
#define SILENT_SOUND 21u

static const char* const LEVEL_VARIABLES[LEVELS] = {
    "HM_MM_QUIET_TOOLS_NORMAL",
    "HM_MM_QUIET_TOOLS_CHARGE_1",
    "HM_MM_QUIET_TOOLS_CHARGE_2",
    "HM_MM_QUIET_TOOLS_CHARGE_3",
    "HM_MM_QUIET_TOOLS_CHARGE_4",
};

static int quiet_at[LEVELS];
static uint32_t charge_level;

/* Whether the player chose to silence the game's charge level `level`. */
static int is_quiet(uint32_t level)
{
    if (level < FIRST_CHARGED_LEVEL) {
        return quiet_at[0]; /* the normal use */
    }
    return level <= LAST_CHARGED_LEVEL && quiet_at[level - FIRST_CHARGED_LEVEL + 1u];
}

/* At the return of fn_8004C230: the charge's level now. */
static void follow_the_charge(CPUState* cpu)
{
    charge_level = cpu->gpr[RETURN_REGISTER];
}

/* At the entry of fn_80098214(emitter, sound): the shouts on reaching a level. */
static void quiet_the_charge(CPUState* cpu)
{
    const uint32_t sound = cpu->gpr[PLAY_SOUND_SOUND_REGISTER];
    if (sound >= FIRST_CHARGE_SHOUT && sound <= LAST_CHARGE_SHOUT &&
        is_quiet(sound - FIRST_CHARGE_SHOUT + LEVEL_OF_THE_FIRST_CHARGE_SHOUT)) {
        cpu->gpr[PLAY_SOUND_SOUND_REGISTER] = SILENT_SOUND;
    }
}

/* At the entry of fn_8004E0AC(sound): the shout when the tool is used, charged or not. */
static void quiet_the_swing(CPUState* cpu)
{
    const uint32_t sound = cpu->gpr[ACTION_SOUND_SOUND_REGISTER];
    if (sound >= FIRST_VOICE_SOUND && sound <= LAST_VOICE_SOUND && is_quiet(charge_level)) {
        cpu->gpr[ACTION_SOUND_SOUND_REGISTER] = SILENT_SOUND;
    }
}

/* Called when the mod is loaded, and again when the player changes a level in the options menu. */
static void choose_the_levels(const ModernGekkoModHostApi* host_api)
{
    (void)host_api; /* The mod does not call back into the runner. */
    for (uint32_t i = 0; i < LEVELS; i++) {
        const char* text = getenv(LEVEL_VARIABLES[i]);
        quiet_at[i] = text == NULL || text[0] != '0'; /* silenced unless the player said otherwise */
    }
    HM_MM_LOG(MOD_ID, "quiet: normal %s, charge 1 %s, 2 %s, 3 %s, 4 %s", quiet_at[0] ? "yes" : "no",
              quiet_at[1] ? "yes" : "no", quiet_at[2] ? "yes" : "no", quiet_at[3] ? "yes" : "no",
              quiet_at[4] ? "yes" : "no");
}

static const ModernGekkoModHook hooks[] = {
    RECOMP_HOOK_RETURN(CHARGE_FUNCTION, follow_the_charge),
    RECOMP_HOOK(PLAY_SOUND_FUNCTION, quiet_the_charge),
    RECOMP_HOOK(ACTION_SOUND_FUNCTION, quiet_the_swing),
};

static const ModernGekkoModDesc descriptor = {
    .abi_version = MODERNGEKKO_MOD_ABI_VERSION,
    .cpu_abi_version = MODERNGEKKO_CPU_ABI_VERSION,
    .cpu_state_size = sizeof(CPUState),
    .game_id = HM_MM_GAME_ID,
    .id = MOD_ID,
    .version = "0.3.0",
    .display_name = "Quiet tools",
    .hooks = hooks,
    .num_hooks = HM_MM_ARRAY_COUNT(hooks),
    .on_load = choose_the_levels,
};

MODERNGEKKO_MOD_EXPORT const ModernGekkoModDesc* moderngekko_get_mod(void)
{
    return &descriptor;
}
