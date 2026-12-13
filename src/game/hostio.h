#ifndef CREATURES2_HOSTIO_H
#define CREATURES2_HOSTIO_H
#include <stdint.h>
/* routes the game's joystick / keyboard reads to the input contexts (by the address of the reading instruction) */
void hostio_install(void);

/* Game memory the port's extras use (original cassette, addresses after side A has loaded) */
#define GAME_LIVES     0xB29A   /* lives left; 3 at a new game ($18C2), one less per life ($3D33), <0 = over */
#define GAME_PAUSED    0x12D4   /* the game's own pause: 1 while paused (RUN/STOP, $C33A; ended at $C319) */
#define GAME_HI_SCORES 0x3CFE   /* "Clyde's top helpers": 5 scores of 5 digits (0-9), best first */
#define GAME_HI_NAMES  0xBF52   /* and their 5 names: 3 characters (ASCII) and $FF each */
#define GAME_HI_COUNT  5
#define GAME_HI_SCORE_BYTES (GAME_HI_COUNT * 5)
#define GAME_HI_NAME_BYTES  (GAME_HI_COUNT * 4)
#define GAME_HI_BYTES  (GAME_HI_SCORE_BYTES + GAME_HI_NAME_BYTES)   /* the saved form: scores, then names */

/* once per frame before the frame runs: unlimited lives keeps the counter from going down, and the pause button */
void hostio_frame(int unlimited_lives);
/* the high-score table (GAME_HI_BYTES bytes: scores, then names); 0 if it does not look like one */
int  hostio_hiscores_get(uint8_t *out);
int  hostio_hiscores_set(const uint8_t *in);   /* puts a saved table back (checked first); 0 if refused */
#endif
