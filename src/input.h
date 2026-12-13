/* input.h - modern controls -> the virtual C64 joystick (port 2) and keys the game reads.
 *
 * The game reads the joystick in a few places, each with its own meaning. The port answers each read site
 * (src/game/hostio.c) with the matching context:
 *
 *   gameplay ($123D, $B44F):          left/right move, jump button = UP (and, by default, up on the stick/D-pad
 *                                     too, as on the original joystick), shoot button = FIRE, down passed through
 *   screens ($BBAD and the rest):     all four directions, confirm or shoot = FIRE
 *   pause ($C33F, was RUN/STOP):      the pause button (P on the keyboard by default); Q and R while paused
 *
 * All returned joystick values are C64-style active-low: bit0 up, bit1 down, bit2 left, bit3 right, bit4 fire;
 * 0 = pressed. Upper bits are 1.
 */
#ifndef CREATURES_INPUT_H
#define CREATURES_INPUT_H
#include <stdint.h>

/* Abstract device state, filled by the platform layer (SDL) every frame. */
typedef struct {
    int dpad_up, dpad_down, dpad_left, dpad_right;
    int btn_jump;      /* default: A / Cross   ; keyboard W, Up arrow */
    int btn_shoot;     /* default: X / Square  ; keyboard Space, Ctrl */
    int btn_confirm;   /* default: A / Cross   ; keyboard Enter, Space */
    int btn_start;     /* the game's own pause (was RUN/STOP); keyboard P */
    int btn_back;      /* Back / Select / Share */
    int key_q;         /* keyboard Q: while the game is paused, give up the game */
    int key_r;         /* keyboard R: while the game is paused, give up this try at a torture screen (costs a life) */
    int menu_up_extra; /* inputs that mean 'up' only in menus */
    int btn_menu;      /* the port's pause menu (Esc / Start); not seen by the game */
    int stick_x, stick_y;   /* analogue, -32768..32767 (SDL range) */
} InputDevice;

typedef struct {
    int stick_deadzone;      /* default 8000 (~25%) */
    int up_jumps_in_play;    /* D-pad/stick up also jumps (the original control); default 1 */
} InputConfig;

void input_default_config(InputConfig *c);
void input_update(const InputDevice *d);       /* call once per frame */

uint8_t input_joy_gameplay(void);   /* player control */
uint8_t input_joy_menu(void);       /* screens between the levels, title */
int     input_confirm_held(void);   /* "fire" on the title and the screens */
int     input_pause_held(void);     /* the game's pause key (RUN/STOP) */
int     input_quit_held(void);      /* Q while paused */
int     input_restart_held(void);   /* R while paused */

extern InputConfig input_cfg;
#endif
