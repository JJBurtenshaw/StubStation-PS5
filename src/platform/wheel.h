/*
 * KonamiStation - a Logitech G29 racing wheel as player 1's cabinet: its steering, pedals and
 * buttons through libScePad's special port, and the games' steering motor on its own, over USB (wheel_usb.h).
 *
 * How the console reports the wheel (the special port, the device class, the parsed data's offsets, the buttons in the
 * DualSense's bit positions) comes from Shadow1363's WheelSupport (https://github.com/Shadow1363/WheelSupport,
 * GPL-3.0-or-later), which took them from thenayr's VIVR (https://github.com/thenayr/vivr, GPL-3.0). This is
 * Supermodel-PS5's reader (Src/OSD/PS5/PS5Wheel.cpp), in C.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WHEEL_H
#define WHEEL_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    float angle;            /* degrees from the centre, left negative (900 lock to lock) */
    float gas, brake, clutch; /* 0 at rest, 1 floored */
    uint32_t buttons;       /* BTN_* bits */
    bool enter;             /* the red dial pressed */
} WheelState;

/* While a game driven with a wheel runs, the wheel is looked for (every 5 s until there is one) and read, on a thread of
 * its own: a libScePad call that hangs holds up only the wheel. wheel_stop lets go of it. */
void wheel_start(void);
void wheel_stop(void);
/* The wheel as it is now; false while none is connected, or no game uses it. */
bool wheel_get(WheelState *out);
/* Its buttons for the shelf, the settings and the menus, 0 without a wheel: called each frame one of those is on screen (the
 * wheel is let go of half a second after the last call, if no game uses it). */
uint32_t wheel_menu_buttons(void);
/* The red dial's clicks since the last call, + clockwise. */
int wheel_dial_steps(void);
/* Each frame the game runs: the steering motor's pull, -1 (left) to 1 (right), and whether the game drives the motor at
 * all (until it does, a light spring centres the wheel). strength: Settings' 0 (off) to 100; a new one shows on the wheel's RPM lights for 2 s. With no call for a quarter
 * of a second (the game menu, a pause) there is no pull and the spring is back. */
void wheel_force(float pull, bool driven, int strength);

#endif
