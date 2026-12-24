/*
 * KonamiStation's game list: the sets of the games MAME runs on Konami's GTI Club (gticlub.cpp), ZR107 (zr107.cpp) and
 * Hornet (hornet.cpp) boards, by their names in MAME (the zip's name).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../SwanStationPS5.h"
#if defined(STATION_KONAMI)
#include "../arcade.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

/* A game's sets one after the other, in the order its version menu shows them: the USA's first, the newest first, then the
 * others (rank: a set's place among them) */
static const struct
{
    const char *name, *parent, *title, *version;
    int year;
    const char *board, *controls;
    int buttons, players;
} GAMES[] = {
    {"gticlubu", "gticlub", "GTI Club", "USA, UAA", 1996, "GTI Club", "Steering wheel, pedals, handbrake", 0, 1},
    {"gticlub", "", "GTI Club", "Europe, EAA", 1996, "GTI Club", "Steering wheel, pedals, handbrake", 0, 1},
    {"gticluba", "gticlub", "GTI Club", "Asia, AAA", 1996, "GTI Club", "Steering wheel, pedals, handbrake", 0, 1},
    {"gticlubj", "gticlub", "GTI Club", "Japan, JAA", 1996, "GTI Club", "Steering wheel, pedals, handbrake", 0, 1},
    {"slrasslt", "", "Solar Assault", "USA, UAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1},
    {"slrassltj", "slrasslt", "Solar Assault", "Japan, Revised, JAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1},
    {"slrassltj1", "slrasslt", "Solar Assault", "Japan, JAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1},
    {"hangpltu", "hangplt", "Hang Pilot", "USA, UAA", 1997, "GTI Club", "Control bar, two screens", 0, 1},
    {"hangplt", "", "Hang Pilot", "Japan, JAB", 1997, "GTI Club", "Control bar, two screens", 0, 1},
    {"midnrun", "", "Midnight Run: Road Fighter 2", "Europe, 1.11, EAA", 1995, "ZR107", "Steering wheel, pedals", 0, 1},
    {"midnruna2", "midnrun", "Midnight Run: Road Fighter 2", "Asia, 1.10, AAA, newer sound", 1995, "ZR107", "Steering wheel, pedals", 0, 1},
    {"midnruna", "midnrun", "Midnight Run: Road Fighter 2", "Asia, 1.10, AAA, older sound", 1995, "ZR107", "Steering wheel, pedals", 0, 1},
    {"midnrunj", "midnrun", "Midnight Run: Road Fighter 2", "Japan, 1.10, JAD", 1995, "ZR107", "Steering wheel, pedals", 0, 1},
    {"windheatu", "windheat", "Winding Heat", "USA, 2.22, UBC", 1996, "ZR107", "Steering wheel, pedals", 0, 1},
    {"windheat", "", "Winding Heat", "Europe, 2.11, EAA", 1996, "ZR107", "Steering wheel, pedals", 0, 1},
    {"windheata", "windheat", "Winding Heat", "Asia, 2.11, AAA", 1996, "ZR107", "Steering wheel, pedals", 0, 1},
    {"windheatj", "windheat", "Winding Heat", "Japan, 2.11, JAA", 1996, "ZR107", "Steering wheel, pedals", 0, 1},
    {"waveshrk", "jetwave", "Jet Wave", "USA, Wave Shark, 1.04, UAB", 1996, "ZR107", "Handlebar, throttle, %d button", 1, 1},
    {"jetwave", "", "Jet Wave", "Europe, 1.04, EAB", 1996, "ZR107", "Handlebar, throttle, %d button", 1, 1},
    {"jetwavej", "jetwave", "Jet Wave", "Japan, 1.04, JAB", 1996, "ZR107", "Handlebar, throttle, %d button", 1, 1},
    {"gradius4u", "gradius4", "Gradius IV", "USA, UAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4ua", "gradius4", "Gradius IV", "USA, UAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4", "", "Gradius IV", "Japan, JAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4a", "gradius4", "Gradius IV", "Asia, AAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4ja", "gradius4", "Gradius IV", "Japan, JAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4aa", "gradius4", "Gradius IV", "Asia, AAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"nbapbp", "", "NBA Play By Play", "USA, UAB", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"nbapbpua", "nbapbp", "NBA Play By Play", "USA, UAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"nbaatw", "nbapbp", "NBA Play By Play", "Europe, NBA All The Way, EAB", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"nbaatwa", "nbapbp", "NBA Play By Play", "Europe, NBA All The Way, EAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"nbapbpa", "nbapbp", "NBA Play By Play", "Asia, AAB", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"nbapbpaa", "nbapbp", "NBA Play By Play", "Asia, AAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"nbapbpj", "nbapbp", "NBA Play By Play", "Japan, JAB", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"nbapbpja", "nbapbp", "NBA Play By Play", "Japan, JAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
};

/* the set: a path's file name without its folder and extension (gradius4.zip, gradius4.7z, gradius4); -1 not listed */
static int find(const char *path)
{
    if (!path)
        return -1;
    const char *slash = strrchr(path, '/');
    const char *name = slash ? slash + 1 : path;
    const char *dot = strrchr(name, '.');
    const size_t n = dot ? (size_t)(dot - name) : strlen(name);
    for (size_t i = 0; i < sizeof(GAMES) / sizeof(GAMES[0]); ++i)
        if (strlen(GAMES[i].name) == n && !strncasecmp(GAMES[i].name, name, n))
            return (int)i;
    return -1;
}

/* The sets a game on an NFS share is copied with before it starts (src/main.c, nfs_copy_begin): its own and its parent's,
 * one a line; -1 for a set not on the list */
int arcade_sets_of(const char *name, char *out, size_t size)
{
    const int i = find(name);
    if (i < 0)
        return -1;
    return snprintf(out, size, GAMES[i].parent[0] ? "%s\n%s\n" : "%s\n", GAMES[i].name, GAMES[i].parent);
}

bool arcade_game_info(const char *path, ArcadeGame *out)
{
    const int i = find(path);
    if (i < 0 || !out)
        return false;
    memset(out, 0, sizeof(*out));
    str_copy(out->title, sizeof(out->title), GAMES[i].title);
    str_copy(out->set, sizeof(out->set), GAMES[i].parent[0] ? GAMES[i].parent : GAMES[i].name);
    str_copy(out->version, sizeof(out->version), GAMES[i].version);
    str_copy(out->maker, sizeof(out->maker), "Konami");
    out->year = GAMES[i].year;
    for (int k = i; k > 0 && !strcmp(GAMES[k - 1].title, GAMES[i].title); --k)
        ++out->rank;
    str_copy(out->board, sizeof(out->board), GAMES[i].board);
    str_copy(out->controls, sizeof(out->controls), GAMES[i].controls);
    out->buttons = GAMES[i].buttons;
    out->players = GAMES[i].players;
    return true;
}

/* a game with a wheel, a handlebar or an analog stick: the left stick is that alone, never the D-pad too */
bool konami_analog_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && strncmp(GAMES[i].controls, "Joystick", 8) != 0;
}

/* Solar Assault stops at "24G BAD : EEPROM PARAMETER IS ILLIGAL." with the EEPROM MAME starts it with, on a PC too
 * (mametesters.org 9299), until Test is held through a reset: the game then writes its EEPROM anew */
bool konami_needs_setup(const char *path)
{
    const int i = find(path);
    return i >= 0 && !strcmp(GAMES[i].title, "Solar Assault");
}
#endif
