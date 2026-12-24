/*
 * KonamiStation's game list: the sets of Gradius IV (MAME's hornet.cpp) and Solar Assault (gticlub.cpp), by their names
 * in MAME (the zip's name).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../SwanStationPS5.h"
#if defined(STATION_KONAMI)
#include "../arcade.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static const struct
{
    const char *name, *parent, *title, *version;
    int year;
    const char *board, *controls;
    int buttons, players;
} GAMES[] = {
    {"gradius4", "", "Gradius IV", "Japan, JAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4u", "gradius4", "Gradius IV", "USA, UAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4a", "gradius4", "Gradius IV", "Asia, AAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4ja", "gradius4", "Gradius IV", "Japan, JAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4ua", "gradius4", "Gradius IV", "USA, UAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"gradius4aa", "gradius4", "Gradius IV", "Asia, AAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2},
    {"slrasslt", "", "Solar Assault", "USA, UAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1},
    {"slrassltj", "slrasslt", "Solar Assault", "Japan, Revised, JAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1},
    {"slrassltj1", "slrasslt", "Solar Assault", "Japan, JAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1},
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
    out->rank = GAMES[i].parent[0] ? 1 : 0;
    str_copy(out->board, sizeof(out->board), GAMES[i].board);
    str_copy(out->controls, sizeof(out->controls), GAMES[i].controls);
    out->buttons = GAMES[i].buttons;
    out->players = GAMES[i].players;
    return true;
}
#endif
