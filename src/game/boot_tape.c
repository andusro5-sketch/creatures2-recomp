/* Runtime for the original cassette. Starts from the machine state the original reaches when it first enters its
 * cassette loader ($4800, side A fully loaded, side B's first file asked for) and replaces only that loader with a
 * native routine that applies exactly what the original loader writes for file X (captured by tape_extract).
 * Everything else, including the code that picks the file and the code that runs after each load ($48A0), is the
 * original program. */
#include "game.h"
#include "../c64/machine.h"
#include "../assets/kernal.h"
#include <string.h>

static const TapeAssets *tape_assets;
int game_files_loaded, game_last_file = -1, game_start_file = -1;

/* $4800 holds the loader only while a load is due: the game copies it there before each load, and the area is
 * other code and data the rest of the time. Anything else at $4800 runs as it is. */
static int loader_present(void) {
    return !memcmp(&M.ram[TAPE_LOADER_ENTRY], &tape_assets->start.ram[TAPE_LOADER_ENTRY], TAPE_LOADER_DONE - TAPE_LOADER_ENTRY);
}
static int step_aside(void) {
    machine_hooks_off = 1; int c = cpu_step(); machine_hooks_off = 0;
    return c < 0 ? c : 0;
}

static int native_cassette_load(void) {
    if (!loader_present()) return step_aside();
    int file = M.x;
    if (file == TAPE_FIRST_FILE && game_start_file > TAPE_FIRST_FILE && game_start_file < TAPE_FILES) {   /* testing: start further on (once) */
        file = game_start_file; game_start_file = -1;
        /* what playing through would have left in memory: every file before it, in order (a part can rely on
         * what the parts before it left in memory) */
        for (int f = TAPE_FIRST_FILE; f < file; f++) tape_file_apply(tape_assets, f);
        M.x = (u8)file; M.ram[TAPE_FILE_VAR] = (u8)file;
    }
    if (file >= TAPE_FILES) file = TAPE_FILES - 1;
    tape_file_apply(tape_assets, file);
    game_files_loaded++; game_last_file = file;
    return 6;
}

void game_boot_tape(const TapeAssets *A) {
    tape_assets = A;
    M = A->start;
    M.take_irq = M.take_nmi = 0;
    machine_tape_insert(NULL, 0, 0);
    memset(machine_hooks, 0, sizeof machine_hooks);
    kernal_install();                       /* only active while the KERNAL is banked in */
    machine_set_hook(TAPE_LOADER_ENTRY, native_cassette_load);
    game_files_loaded = 0; game_last_file = -1; game_start_file = -1;
}
