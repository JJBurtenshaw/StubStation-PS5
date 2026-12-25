/*
 * SwanStationPS5 - Mocap Golf's club, swung with the controller.
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Holding a trigger grips the club, with the controller where the ball is. The swing is how far it has turned from there,
 * about whichever axis it was taken back: any grip does, right- or left-handed. The game's own club is on the left stick
 * (cores/mame/patches-konami/0018), so a swing plays that: back by the power, then forward to hit.
 */
#ifndef GOLF_SWING_H
#define GOLF_SWING_H

#include <math.h>
#include <stdbool.h>
#include <string.h>

#define GOLF_BACK 0.15f        /* radians from the ball that count as a backswing */
#define GOLF_SLOWEST 0.4f      /* radians a second: slower than this through the ball takes the club back to it */
#define GOLF_FULL 10.0f        /* and this fast is a full shot */
#define GOLF_LEAD 0.1f         /* seconds before the ball that the hit is sent: the game's club takes a moment to come down */
#define GOLF_PUSH_FRAMES 4

typedef struct
{
    enum { GOLF_LOOSE, GOLF_GRIPPED, GOLF_SWINGING, GOLF_PUSHING, GOLF_DONE } state;
    float ball[4], last[4];    /* the orientation at the ball, and the turn from it a frame ago */
    float axis[3], top;        /* the axis the club was taken back about, and how far */
    float at, speed;           /* where it is about that axis, and how fast it comes down */
    float power;               /* 0..1 */
    int frames;
} GolfSwing;

/* the turn from a to b, as an axis times an angle: up to a whole turn, following on from the last one */
static inline void golf_turn(const float a[4], const float b[4], float last[4], float out[3])
{
    const float ax = -a[0], ay = -a[1], az = -a[2], aw = a[3];
    float r[4] = {aw * b[0] + ax * b[3] + ay * b[2] - az * b[1], aw * b[1] - ax * b[2] + ay * b[3] + az * b[0],
                  aw * b[2] + ax * b[1] - ay * b[0] + az * b[3], aw * b[3] - ax * b[0] - ay * b[1] - az * b[2]};
    if (r[0] * last[0] + r[1] * last[1] + r[2] * last[2] + r[3] * last[3] < 0)
        for (int i = 0; i < 4; ++i)
            r[i] = -r[i];
    memcpy(last, r, sizeof(r));
    const float m = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
    const float k = m > 1e-6f ? 2.0f * atan2f(m, r[3]) / m : 2.0f;
    for (int i = 0; i < 3; ++i)
        out[i] = r[i] * k;
}

/* One frame of it. True while the swing has the left stick: *stick is then its y, -1 (forward) to 1 (back). */
static inline bool golf_swing(GolfSwing *g, bool grip, const float quat[4], float dt, float *stick)
{
    *stick = 0;
    if (!grip)
    {
        /* (a hit already sent is seen through) */
        if (g->state != GOLF_PUSHING)
        {
            g->state = GOLF_LOOSE;
            return false;
        }
    }
    else if (g->state == GOLF_LOOSE)
    {
        memcpy(g->ball, quat, sizeof(g->ball));
        g->last[0] = g->last[1] = g->last[2] = 0;
        g->last[3] = 1;
        g->state = GOLF_GRIPPED;
        return true;
    }

    float turn[3];
    golf_turn(g->ball, quat, g->last, turn);
    const float far = sqrtf(turn[0] * turn[0] + turn[1] * turn[1] + turn[2] * turn[2]);
    if (g->state == GOLF_GRIPPED && far > GOLF_BACK)
    {
        g->state = GOLF_SWINGING;
        g->top = g->at = g->speed = g->power = 0;
    }
    if (g->state == GOLF_SWINGING)
    {
        if (far > g->top)
        {
            g->top = far;
            for (int i = 0; i < 3; ++i)
                g->axis[i] = turn[i] / far;
        }
        const float at = turn[0] * g->axis[0] + turn[1] * g->axis[1] + turn[2] * g->axis[2];
        if (dt > 0.001f)
            g->speed += ((g->at - at) / dt - g->speed) * 0.6f; /* (evens out the sensor's jitter) */
        g->at = at;
        g->power = fmaxf(0.0f, fminf(1.0f, (g->speed - GOLF_SLOWEST) / (GOLF_FULL - GOLF_SLOWEST)));
        if (g->speed > GOLF_SLOWEST && at < fmaxf(g->speed * GOLF_LEAD, GOLF_BACK * 0.5f))
        {
            g->state = GOLF_PUSHING;
            g->frames = 0;
        }
        else if (far < GOLF_BACK * 0.5f)
            g->state = GOLF_GRIPPED; /* back at the ball, too slowly to hit it */
        else
        {
            /* the core's stick has 15% of dead zone at either end, takes 20 of 127 as the start of a backswing, and the
             * furthest back it has been lately as the power */
            *stick = 0.15f + 0.7f * (22.0f + 98.0f * g->power) / 127.0f;
            return true;
        }
    }
    if (g->state == GOLF_PUSHING)
    {
        /* one more frame back, for a power that only came with this one */
        *stick = g->frames ? -1.0f : 0.15f + 0.7f * (22.0f + 98.0f * g->power) / 127.0f;
        if (++g->frames > GOLF_PUSH_FRAMES)
            g->state = GOLF_DONE;
    }
    return true;
}

#endif
