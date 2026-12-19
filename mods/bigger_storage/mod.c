/*
 * bigger_storage: the fridge and the storage hold more, as much more as their size.
 * bigger_storage: el refrigerador y el almacén guardan más, según su tamaño.
 *
 * How the game keeps them (found in its code; tried in the game before calling it done):
 *
 *   - The fridge's contents are at save + 0x3938 and the storage's (chest, shelf, cabinet) at save + 0x2C7C:
 *     each is a length byte, a pointer, and 54 slots of 6 bytes. Right after the slots comes the number of
 *     slots the player may use: save + 0x3A84 for the fridge, save + 0x2DC8 for the storage.
 *   - That number starts at 18 and is raised by fn_80115720 when a bigger one is set in the house: 18 for the
 *     small ones, 36 for the L ones, 54 for the fridge L-Pro and the cabinets. The game only ever raises it.
 *   - The game reads it in fn_80128710 (the menu that shows them, 9 slots to a page) and in the searches of
 *     fn_801183A4, fn_80118164, fn_80117FCC, fn_8012BB2C, fn_80114E34 and fn_801151FC.
 *   - The tool box always has its 51 slots, all of them: there is no room for more.
 *
 * What this mod does: at the entry of each of those functions, it makes 18 into 27 and 36 into 45 (54 is all
 * there is). Those two numbers are not the game's own, so the change happens once, a save keeps it, and when
 * the game sets a bigger fridge or storage (36), it becomes 45 again. The slots already exist and the save does
 * not change size. Turned off later, the save keeps the bigger number, so nothing stored is hidden.
 *
 * Lo que hace: el número de huecos que se pueden usar del refrigerador y del almacén pasa de 18 a 27 y de 36 a
 * 45 (54 ya es el máximo que cabe en la partida). La caja de herramientas no cambia: ya usa todos sus 51.
 */

#include "hm_mm_mod.h"

#define MOD_ID "bigger_storage"

#define WORD_BYTES 4
#define BYTE_BYTES 1

#define SAVE_DATA_POINTER_ADDRESS 0x80321F48u /* the game's pointer to the save data */
#define FRIDGE_SLOTS_OFFSET 0x3A84u
#define STORAGE_SLOTS_OFFSET 0x2DC8u

/* The game's numbers of slots, and what the mod makes of them. */
#define SMALL_SLOTS 18u
#define LARGE_SLOTS 36u
#define BIGGER_SMALL_SLOTS 27u
#define BIGGER_LARGE_SLOTS 45u

static void give_more_slots(CPUState* cpu, uint32_t address)
{
    const uint32_t slots = (uint32_t)moderngekko_mod_read(cpu, address, BYTE_BYTES);
    if (slots == SMALL_SLOTS) {
        moderngekko_mod_write(cpu, address, BIGGER_SMALL_SLOTS, BYTE_BYTES);
    } else if (slots == LARGE_SLOTS) {
        moderngekko_mod_write(cpu, address, BIGGER_LARGE_SLOTS, BYTE_BYTES);
    }
}

/* At the entry of each function that reads how many slots there are. */
static void before_the_slots_are_read(CPUState* cpu)
{
    const uint32_t save_data = (uint32_t)moderngekko_mod_read(cpu, SAVE_DATA_POINTER_ADDRESS, WORD_BYTES);
    if (save_data == 0) {
        return;
    }
    give_more_slots(cpu, save_data + FRIDGE_SLOTS_OFFSET);
    give_more_slots(cpu, save_data + STORAGE_SLOTS_OFFSET);
}

static const ModernGekkoModHook hooks[] = {
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_80128710, before_the_slots_are_read),
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_801183A4, before_the_slots_are_read),
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_80118164, before_the_slots_are_read),
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_80117FCC, before_the_slots_are_read),
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_8012BB2C, before_the_slots_are_read),
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_80114E34, before_the_slots_are_read),
    RECOMP_HOOK(DOLRECOMP_SYMBOL_fn_801151FC, before_the_slots_are_read),
};

static const ModernGekkoModDesc descriptor = {
    .abi_version = MODERNGEKKO_MOD_ABI_VERSION,
    .cpu_abi_version = MODERNGEKKO_CPU_ABI_VERSION,
    .cpu_state_size = sizeof(CPUState),
    .game_id = HM_MM_GAME_ID,
    .id = MOD_ID,
    .version = "0.1.0",
    .display_name = "Bigger storage",
    .hooks = hooks,
    .num_hooks = HM_MM_ARRAY_COUNT(hooks),
};

MODERNGEKKO_MOD_EXPORT const ModernGekkoModDesc* moderngekko_get_mod(void)
{
    return &descriptor;
}
