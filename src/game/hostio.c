/* Routes the game's joystick / keyboard reads to the right input context, by the address of the instruction doing
 * the read, and the small extras that look at the game's memory (unlimited lives, the saved high-score table). */
#include "../c64/machine.h"
#include "../input.h"
#include "hostio.h"
#include <string.h>

/* The game's pause (original cassette): RUN/STOP with the stick at rest pauses ($C33F, $C346); moving the stick with
 * RUN/STOP up ends it ($C31E, $C327). While paused, Q gives up the game, and on a torture screen R gives up the try
 * (it starts again for a life) ($125F).
 * The port's pause button is a toggle: one press asks the game to pause, the next asks it to carry on. */
enum { RD_PAUSE_KEY = 0xC33F, RD_PAUSE_STICK = 0xC346, RD_RESUME_STICK = 0xC31E, RD_RESUME_KEY = 0xC327,
       RD_PAUSED_KEYS = 0x125F, RD_PAUSED_KEYS2 = 0x1262 };
static int want_pause, want_resume, pause_prev;
static int stick_lock;   /* paused with the pause button while the stick was held: it resumes only once let go */

/* Joystick read sites: $123D is the player's control (read once a frame into $1314-$1318) and $B44F the fire
 * button held; $BBAD is fire on the screens between the parts; the pause reads are above. */
static u8 read_joy2(u16 pc) {
    switch (pc) {
    case 0x123D: case 0xB44F: return input_joy_gameplay();
    case RD_PAUSE_STICK: return want_pause ? 0xFF : input_joy_gameplay();   /* at rest, so the pause is taken */
    case RD_RESUME_STICK: {
        if (want_resume) return (u8)~0x10;
        u8 j = input_joy_menu();
        if (stick_lock) { if ((j & 0x1F) == 0x1F) stick_lock = 0; return 0xFF; }
        return j;
    }
    default: return input_joy_menu();
    }
}

/* C64 keyboard rows for a column select (both active low). RUN/STOP and Q are column 7, rows 7 and 6; R is
 * column 2, row 1. */
static u8 read_keys(u8 col, u16 pc) {
    u8 rows = 0xFF;
    if (pc == RD_PAUSE_KEY) { if (!(col & 0x80) && want_pause) rows &= ~0x80; }
    else if (pc == RD_RESUME_KEY) { /* RUN/STOP is up */ }
    else if (pc == RD_PAUSED_KEYS || pc == RD_PAUSED_KEYS2) {
        if (!(col & 0x80) && input_quit_held()) rows &= ~0x40;
        if (!(col & 0x04) && input_restart_held()) rows &= ~0x02;
    }
    return rows;
}

void hostio_install(void) { H.read_joy2 = read_joy2; H.read_keys = read_keys; want_pause = want_resume = pause_prev = stick_lock = 0; }

void hostio_frame(int unlimited_lives) {
    u8 *lives = &M.ram[GAME_LIVES];
    /* a lost life is given back before the next can be lost; Q while paused ($80) still ends the game */
    if (unlimited_lives && *lives < 3) *lives = 3;

    int held = input_pause_held(), paused = M.ram[GAME_PAUSED] != 0;
    if (held && !pause_prev) { if (paused) want_resume = 1; else { want_pause = 1; stick_lock = 1; } }
    pause_prev = held;
    /* a request lasts until the game has acted on it (only some screens can pause) */
    if (paused) want_pause = 0; else want_resume = 0;
    static int age; if (want_pause || want_resume) { if (++age > 25) want_pause = want_resume = age = 0; } else age = 0;
}

static int table_ok(const u8 *t) {
    for (int i = 0; i < GAME_HI_SCORE_BYTES; i++) if (t[i] > 9) return 0;          /* digits */
    for (int e = 0; e < GAME_HI_COUNT; e++) {                                    /* 3 characters and $FF */
        const u8 *n = t + GAME_HI_SCORE_BYTES + e * 4;
        if (n[3] != 0xFF) return 0;
        for (int i = 0; i < 3; i++) if (n[i] < 0x20 || n[i] > 0x5F) return 0;
    }
    for (int e = 1; e < GAME_HI_COUNT; e++)                                       /* best first */
        if (memcmp(t + (e - 1) * 5, t + e * 5, 5) < 0) return 0;
    return 1;
}
int hostio_hiscores_get(uint8_t *out) {
    memcpy(out, M.ram + GAME_HI_SCORES, GAME_HI_SCORE_BYTES);
    memcpy(out + GAME_HI_SCORE_BYTES, M.ram + GAME_HI_NAMES, GAME_HI_NAME_BYTES);
    return table_ok(out);
}
int hostio_hiscores_set(const uint8_t *in) {
    if (!table_ok(in)) return 0;
    memcpy(M.ram + GAME_HI_SCORES, in, GAME_HI_SCORE_BYTES);
    memcpy(M.ram + GAME_HI_NAMES, in + GAME_HI_SCORE_BYTES, GAME_HI_NAME_BYTES);
    return 1;
}
