/*
 * KonamiStation - a Logitech G29 as player 1's cabinet (wheel.h, which says whose work this rests on).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wheel.h"
#include "../SwanStationPS5.h"

#if defined(STATION_KONAMI) && defined(__PROSPERO__)

#include "platform.h"
#include "wheel_usb.h"

#include <math.h>
#include <pthread.h>
#include <string.h>

int sceUserServiceGetLoginUserIdList(int ids[4]);
int scePadOpen(int user_id, int type, int index, const void *param);
int scePadGetHandle(int user_id, int type, int index);
int scePadClose(int handle);
int scePadReadState(int handle, void *data);
int scePadGetControllerInformation(int handle, void *info);
int scePadDeviceClassParseData(int handle, const void *data, void *out);

#define PAD_TYPE_SPECIAL 2             /* the special port: wheels, sticks */
#define CLASS_WHEEL 6                  /* scePadGetControllerInformation's device class */
#define ERR_ALREADY_OPEN 0x80920004u
#define DATA_CONNECTED 0x4c            /* in ScePadData: the buttons are first */
/* the red dial, + and -, as in byte 54 of the wheel's USB report (WheelSupport): not yet seen on a console, so logged */
#define DATA_DIAL 0x77
#define DIAL_ENTER 0x01                /* pressed */
#define DIAL_CLOCKWISE 0x02            /* a short pulse a click */
#define DIAL_ANTICLOCKWISE 0x04
/* ScePadDeviceClassData of a wheel: the angle in degrees, the pedals as u16 (0 at rest, 65535 floored) */
#define PARSED_VALID 0x04
#define PARSED_ANGLE 0x08
#define PARSED_GAS 0x0e
#define PARSED_BRAKE 0x10
#define PARSED_CLUTCH 0x12

#define REST_SPRING 20u                /* %, while the game doesn't drive the motor */
#define FORCE_FRESH_US 250000u
#define MENU_FRESH_US 500000u          /* no menu has asked for this long: the wheel is let go of */

static const struct
{
    uint32_t bit;
    int button;
} BUTTONS[] = {
    {0x4000, BTN_CROSS}, {0x2000, BTN_CIRCLE}, {0x8000, BTN_SQUARE}, {0x1000, BTN_TRIANGLE},
    {0x0400, BTN_L1 /* the left paddle */}, {0x0800, BTN_R1 /* the right one */},
    {0x0008, BTN_START}, {0x0002, BTN_L3}, {0x0004, BTN_R3},
    {0x0100, BTN_L2}, {0x0200, BTN_R2}, {0x0010, BTN_UP}, {0x0020, BTN_RIGHT}, {0x0040, BTN_DOWN}, {0x0080, BTN_LEFT},
};
#define BIT_L2 0x0100u
#define BIT_R2 0x0200u

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static bool started, active, connected; /* (under the lock, as are these) */
static WheelState state;
static float force_pull;
static bool force_driven;
static int force_strength;
static uint64_t force_at, menu_at;
static int dial_steps; /* clicks not yet taken: + clockwise */

static bool is_active(void)
{
    pthread_mutex_lock(&lock);
    const bool on = active;
    pthread_mutex_unlock(&lock);
    return on;
}

/* a game or a menu uses the wheel */
static bool is_wanted(void)
{
    pthread_mutex_lock(&lock);
    const bool on = active || (menu_at && plat_ticks_us() - menu_at < MENU_FRESH_US);
    pthread_mutex_unlock(&lock);
    return on;
}

static void publish(bool on, const WheelState *s)
{
    pthread_mutex_lock(&lock);
    connected = on;
    state = *s;
    pthread_mutex_unlock(&lock);
}

/* up to `ms`, or until nothing uses the wheel */
static void wait_wanted(int ms)
{
    for (; ms > 0 && is_wanted(); ms -= 100)
        plat_sleep_us(100000);
}

/* ---------------------------------------------------------------- the motor */

static struct
{
    bool tried, ok;
    int played, shown; /* shown: the strength last shown on the lights */
    unsigned spring, errors, in_a_row, sends;
    uint64_t leds_off, stats_at;
} F;

/* false on an error; after 20 in a row the motor is left alone */
static bool sent(int r, const char *what)
{
    ++F.sends;
    if (r == 0)
    {
        F.in_a_row = 0;
        return true;
    }
    if (++F.errors <= 5)
        SwanStationPS5_log("[ps5-wheel] force feedback: %s error %d", what, r);
    if (++F.in_a_row >= 20)
    {
        SwanStationPS5_log("[ps5-wheel] force feedback: 20 errors in a row, off until the next game");
        wheel_usb_close();
        F.ok = false;
    }
    return false;
}

static void motor_update(void)
{
    const uint64_t now = plat_ticks_us();
    pthread_mutex_lock(&lock);
    const bool fresh = now - force_at < FORCE_FRESH_US;
    const float pull = fresh ? force_pull : 0.0f;
    const bool driven = fresh && force_driven;
    const int strength = force_strength;
    const bool begun = force_at != 0; /* (the settings are known) */
    pthread_mutex_unlock(&lock);

    if (!F.tried && begun)
    {
        F.tried = true;
        F.ok = wheel_usb_open() == 0;
        if (!F.ok)
        {
            SwanStationPS5_log("[ps5-wheel] force feedback: off (the wheel can't be written to)");
            return;
        }
        /* the RPM lights for a second: the wheel takes what is sent */
        const int r = wheel_usb_leds(5);
        SwanStationPS5_log("[ps5-wheel] force feedback: ready, %d %%; lights test %s (%d)", strength, r ? "failed" : "sent", r);
        F.leds_off = now + 1000000;
        F.spring = 1000;
        F.shown = strength;
    }
    if (!F.ok)
        return;
    if (F.leds_off && now >= F.leds_off)
    {
        sent(wheel_usb_leds(0), "lights");
        F.leds_off = 0;
    }
    if (F.ok && strength != F.shown) /* a new strength: on the RPM lights for 2 s, one a 20 % */
    {
        sent(wheel_usb_leds((unsigned)(strength + 19) / 20), "lights");
        F.leds_off = now + 2000000;
        F.shown = strength;
    }
    const unsigned spring = driven || strength <= 0 ? 0 : REST_SPRING;
    if (F.ok && spring != F.spring && sent(wheel_usb_spring(spring), "spring"))
        F.spring = spring;
    int level = (int)lroundf(pull * (float)strength / 100.0f * 127.0f);
    level = level > 127 ? 127 : level < -127 ? -127 : level > -3 && level < 3 ? 0 : level;
    if (F.ok && level != F.played && sent(wheel_usb_force(level), "force"))
        F.played = level;
    if (now - F.stats_at >= 10000000)
    {
        if (F.sends)
            SwanStationPS5_log("[ps5-wheel] force feedback: %u commands in 10 s, %u errors, last force %d", F.sends, F.errors, F.played);
        F.stats_at = now;
        F.sends = 0;
    }
}

/* no pull, the resting spring, the lights off */
static void motor_release(void)
{
    if (F.ok)
    {
        wheel_usb_force(0);
        wheel_usb_spring(REST_SPRING);
        wheel_usb_leds(0);
        wheel_usb_close();
        SwanStationPS5_log("[ps5-wheel] force feedback: let go of (%u errors)", F.errors);
    }
    memset(&F, 0, sizeof(F));
}

/* ---------------------------------------------------------------- reading */

/* The wheel's handle on the special port of a signed-in user, -1 without one; *ours: opened here, so closed here */
static int wheel_open(bool log, bool *ours)
{
    int ids[4] = {-1, -1, -1, -1};
    if (sceUserServiceGetLoginUserIdList(ids) != 0)
        return -1;
    for (int i = 0; i < 4; ++i)
    {
        if (ids[i] == -1)
            continue;
        *ours = true;
        int h = scePadOpen(ids[i], PAD_TYPE_SPECIAL, 0, NULL);
        if ((unsigned)h == ERR_ALREADY_OPEN)
        {
            h = scePadGetHandle(ids[i], PAD_TYPE_SPECIAL, 0);
            *ours = false;
        }
        if (h < 0)
        {
            if (log)
                SwanStationPS5_log("[ps5-wheel] user %d: no special port (0x%08x)", i + 1, (unsigned)h);
            continue;
        }
        uint8_t info[0x100];
        memset(info, 0, sizeof(info));
        const int err = scePadGetControllerInformation(h, info);
        int cls = -1;
        memcpy(&cls, info + 0x10, sizeof(cls));
        if (err == 0 && cls == CLASS_WHEEL)
        {
            SwanStationPS5_log("[ps5-wheel] user %d: steering wheel on handle %d", i + 1, h);
            return h;
        }
        if (log)
            SwanStationPS5_log("[ps5-wheel] user %d: special port %d is device class %d (0x%08x), not a wheel", i + 1, h, cls,
                               (unsigned)err);
        if (*ours)
            scePadClose(h);
    }
    return -1;
}

/* Pedals read 65535 until the wheel's first report: 0 until one is seen below that */
static float pedal(const uint8_t *parsed, int offset, bool *live)
{
    uint16_t raw;
    memcpy(&raw, parsed + offset, sizeof(raw));
    if (raw < 0xff00)
        *live = true;
    return *live ? raw / 65535.0f : 0.0f;
}

static void read_wheel(int h)
{
    static const WheelState NONE;
    bool live[3] = {false, false, false}, was = false;
    uint8_t dial_was = 0;
    int dial_logs = 0;
    while (is_wanted())
    {
        _Alignas(16) uint8_t data[0x400], parsed[0x40];
        memset(data, 0, sizeof(data));
        memset(parsed, 0, sizeof(parsed));
        const int err = scePadReadState(h, data);
        if (err != 0)
        {
            SwanStationPS5_log("[ps5-wheel] reading it failed (0x%08x): looked for again", (unsigned)err);
            break;
        }
        const bool on = data[DATA_CONNECTED] && scePadDeviceClassParseData(h, data, parsed) == 0 && parsed[PARSED_VALID];
        if (on != was)
            SwanStationPS5_log("[ps5-wheel] %s", on ? "connected" : "disconnected");
        was = on;
        WheelState s = NONE;
        if (on)
        {
            uint32_t b;
            memcpy(&s.angle, parsed + PARSED_ANGLE, sizeof(s.angle));
            memcpy(&b, data, sizeof(b));
            if (!isfinite(s.angle))
                s.angle = 0;
            s.gas = pedal(parsed, PARSED_GAS, &live[0]);
            s.brake = pedal(parsed, PARSED_BRAKE, &live[1]);
            s.clutch = pedal(parsed, PARSED_CLUTCH, &live[2]);
            if (b & BIT_R2) /* the rim's own R2 and L2: gas and brake floored */
                s.gas = 1;
            if (b & BIT_L2)
                s.brake = 1;
            for (unsigned i = 0; i < sizeof(BUTTONS) / sizeof(BUTTONS[0]); ++i)
                if (b & BUTTONS[i].bit)
                    s.buttons |= BIT(BUTTONS[i].button);
            const uint8_t dial = data[DATA_DIAL], newly = dial & (uint8_t)~dial_was;
            s.enter = dial & DIAL_ENTER;
            if (dial != dial_was && dial_logs < 20)
            {
                SwanStationPS5_log("[ps5-wheel] dial byte %02x", dial);
                ++dial_logs;
            }
            dial_was = dial;
            pthread_mutex_lock(&lock);
            dial_steps += !!(newly & DIAL_CLOCKWISE) - !!(newly & DIAL_ANTICLOCKWISE);
            pthread_mutex_unlock(&lock);
        }
        else
            live[0] = live[1] = live[2] = false;
        publish(on, &s);
        if (!is_active())
            motor_release(); /* a menu only: the wheel's motor is left alone */
        else if (on)
            motor_update();
        plat_sleep_us(4000);
    }
    publish(false, &NONE);
    motor_release();
}

static void *wheel_main(void *arg)
{
    (void)arg;
    bool logged = false, ours = false;
    for (;;)
    {
        if (!is_wanted())
        {
            plat_sleep_us(100000);
            continue;
        }
        const int h = wheel_open(!logged, &ours);
        logged = true;
        if (h < 0)
        {
            wait_wanted(5000);
            continue;
        }
        read_wheel(h);
        if (ours)
            scePadClose(h);
        wait_wanted(2000);
    }
    return NULL;
}

/* makes the thread, the first time */
static void thread_start(void)
{
    pthread_mutex_lock(&lock);
    const bool make = !started;
    started = true;
    pthread_mutex_unlock(&lock);
    if (!make)
        return;
    pthread_t thread;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 256u << 10);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&thread, &attr, wheel_main, NULL) != 0)
        SwanStationPS5_log("[ps5-wheel] no thread");
    pthread_attr_destroy(&attr);
}

void wheel_start(void)
{
    pthread_mutex_lock(&lock);
    active = true;
    force_pull = 0;
    force_driven = false;
    force_at = 0;
    dial_steps = 0;
    pthread_mutex_unlock(&lock);
    thread_start();
}

uint32_t wheel_menu_buttons(void)
{
    pthread_mutex_lock(&lock);
    menu_at = plat_ticks_us();
    const uint32_t b = connected ? state.buttons : 0;
    pthread_mutex_unlock(&lock);
    thread_start();
    return b;
}

int wheel_dial_steps(void)
{
    pthread_mutex_lock(&lock);
    const int n = dial_steps;
    dial_steps = 0;
    pthread_mutex_unlock(&lock);
    return n;
}

void wheel_stop(void)
{
    pthread_mutex_lock(&lock);
    active = false;
    pthread_mutex_unlock(&lock);
}

bool wheel_get(WheelState *out)
{
    pthread_mutex_lock(&lock);
    const bool on = active && connected;
    *out = state;
    pthread_mutex_unlock(&lock);
    return on;
}

void wheel_force(float pull, bool driven, int strength)
{
    pthread_mutex_lock(&lock);
    force_pull = pull;
    force_driven = driven;
    force_strength = strength;
    force_at = plat_ticks_us();
    pthread_mutex_unlock(&lock);
}

#elif defined(STATION_KONAMI)

/* the PC's builds: no wheel */
void wheel_start(void) {}
void wheel_stop(void) {}
uint32_t wheel_menu_buttons(void)
{
    return 0;
}
int wheel_dial_steps(void)
{
    return 0;
}
bool wheel_get(WheelState *out)
{
    (void)out;
    return false;
}
void wheel_force(float pull, bool driven, int strength)
{
    (void)pull, (void)driven, (void)strength;
}

#endif
