/*
 * SystemStation's game list (system246_games.c): the Namco System 246, 256 and Super System 256 games by their NM number.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef STATION_SYSTEM246_GAMES_H
#define STATION_SYSTEM246_GAMES_H

#include <stdbool.h>
#include <stddef.h>

typedef struct
{
    const char *number; /* "NM00004": PCSX2X6's gameid */
    const char *title, *board;
    const char *media; /* "CD", "DVD", "HDD": what the game's disc or hard disk image is of */
    const char *controls, *maker;
    int year; /* 0 unknown */
} System246Game;

/* The game a file is a dongle's dump of, by the NM number its name starts with and its extension (NM00004.ps2,
 * "NM00004 TEF1, Ver.D a025671225212a.bin", or either gzipped, .bin.gz); NULL for any other file: a disc or hard disk image is part of a game, not one */
const System246Game *system246_game(const char *path);

/* The arcade (COH-H) BIOSes in `folder`, known by their contents: their names in `out`, and how many there are */
int system246_bios_list(const char *folder, char *out, size_t size);

#endif
