/*
 * SystemStation's game list: every Namco System 246, 256 and Super System 256 game that PCSX2X6 knows, by its NM number
 * (system246_games.inc, made by tools/make-system246-games.py). A game on the shelf is its dongle's dump, whose name
 * starts with that number, as it is or gzipped (.bin.gz); its CD, DVD or hard disk is a .chd, .iso or .img beside it, or
 * either of those gzipped, in any mix. The rest of the dongle's name is its version, and a game's dongles (its regions
 * and revisions) are one game on the shelf.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../SwanStationPS5.h"
#if defined(STATION_SYSTEM246)
#include "../arcade.h"
#include "system246_games.h"

#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static const System246Game GAMES[] = {
#include "system246_games.inc"
};

#define NUMBER_LEN 7 /* "NM00004" */

static const char *name_of(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

/* Where a dongle's name ends and its extension starts (.ps2 or .bin, or either gzipped); NULL for another file, a
 * disc's .iso.gz among them */
static const char *dongle_extension(const char *name)
{
    static const char *const EXTENSIONS[] = {".ps2", ".bin", ".ps2.gz", ".bin.gz"};
    const size_t len = strlen(name);
    for (size_t i = 0; i < sizeof(EXTENSIONS) / sizeof(EXTENSIONS[0]); ++i)
    {
        const size_t n = strlen(EXTENSIONS[i]);
        if (len > n && !strcasecmp(name + len - n, EXTENSIONS[i]))
            return name + len - n;
    }
    return NULL;
}

/* Whether a file's name starts with a game's number. Technic Beat's dongle says NM00003, Vampire Night's number: PCSX2X6
 * calls it NM10003 (cores/pcsx2x6/MediaFinder.h does the same). */
static bool has_number(const char *name, const char *number)
{
    const bool technic_beat = !strncasecmp(name, "NM00003", NUMBER_LEN) && name[NUMBER_LEN] &&
                              !strncasecmp(name + NUMBER_LEN + 1, "TNB", 3);
    return !strncasecmp(technic_beat ? "NM10003" : name, number, NUMBER_LEN) && !isdigit((unsigned char)name[NUMBER_LEN]);
}

const System246Game *system246_game(const char *path)
{
    if (!path)
        return NULL;
    const char *name = name_of(path);
    if (!dongle_extension(name))
        return NULL;
    for (size_t i = 0; i < sizeof(GAMES) / sizeof(GAMES[0]); ++i)
        if (has_number(name, GAMES[i].number))
            return &GAMES[i];
    return NULL;
}

static bool cabinet_has(const char *path, const char *controls)
{
    const System246Game *g = system246_game(path);
    return g && !strcmp(g->controls, controls);
}

bool system246_game_guns(const char *path)
{
    return cabinet_has(path, "Light guns");
}

bool system246_game_two_guns(const char *path)
{
    const System246Game *g = system246_game(path);
    return g && !strcmp(g->number, "NM00003");
}

bool system246_game_touchscreen(const char *path)
{
    return cabinet_has(path, "Touchscreen");
}

bool system246_game_wheel(const char *path)
{
    return cabinet_has(path, "Steering wheel and pedals");
}

bool system246_game_drums(const char *path)
{
    return cabinet_has(path, "Taiko drums");
}

/* The version a dongle's name gives after the number: "NM00004 TEF1, Ver.D a025671225212a.bin" is "TEF1, Ver.D" (the last
 * word there is the dongle's own serial number, the same length in every dump: a letter, 12 digits, a letter) */
static void version_of(const char *path, char *out, size_t size)
{
    const char *name = name_of(path) + NUMBER_LEN;
    const char *dot = dongle_extension(name);
    size_t n = dot ? (size_t)(dot - name) : strlen(name);
    char text[256];
    if (n >= sizeof(text))
        n = sizeof(text) - 1;
    memcpy(text, name, n);
    text[n] = '\0';
    char *at = text;
    out[0] = '\0';
    for (char *word = strtok_r(text, " _", &at); word; word = strtok_r(NULL, " _", &at))
    {
        const size_t len = strlen(word);
        if (len == 14 && tolower((unsigned char)word[0]) == 'a' && strspn(word + 1, "0123456789") == 12)
            continue;
        const size_t used = strlen(out);
        snprintf(out + used, size - used, "%s%s", used ? " " : "", word);
    }
}

/* Why a game can't be played on one cabinet; NULL for one that can. The others that link (the Gundams, the driving games,
 * Zoids Infinity, Time Crisis) play alone too. MAME's namcops2.cpp has the satellites' notes. */
static const char *needs_link(const char *number)
{
    static const char *const SATELLITES[] = {"NM00014", "NM00020", "NM00028"}; /* Dragon Chronicle, its Online, Druaga Online */
    for (size_t i = 0; i < sizeof(SATELLITES) / sizeof(SATELLITES[0]); ++i)
        if (!strcmp(number, SATELLITES[i]))
            return "The cabinet is one of several seats linked to a server, which isn't emulated: it can't be played alone.";
    if (!strcmp(number, "NM00022")) /* THE IDOLM@STER */
        return "The cabinet is a station linked to a tower and a server, which aren't emulated: it can't be played alone.";
    return NULL;
}

/* A game's disc is read as it plays, as the Chihiro's (chihiro_games.c): nothing is copied from an NFS share before it
 * starts (src/main.c, nfs_copy_begin). 0 for a game on the list, -1 for another file. */
int arcade_sets_of(const char *name, char *out, size_t size)
{
    (void)out, (void)size;
    return system246_game(name) ? 0 : -1;
}

bool arcade_game_info(const char *path, ArcadeGame *out)
{
    const System246Game *g = system246_game(path);
    if (!g || !out)
        return false;
    memset(out, 0, sizeof(*out));
    str_copy(out->title, sizeof(out->title), g->title);
    str_copy(out->set, sizeof(out->set), g->number);
    version_of(path, out->version, sizeof(out->version));
    str_copy(out->maker, sizeof(out->maker), g->maker);
    out->year = g->year;
    out->players = g->players;
    str_copy(out->board, sizeof(out->board), g->board);
    str_copy(out->media, sizeof(out->media), g->media);
    str_copy(out->controls, sizeof(out->controls), g->controls);
    const char *link = needs_link(g->number);
    if (link)
    {
        out->non_game = true; /* Settings > Library > Hide games that need a link */
        str_copy(out->about, sizeof(out->about), link);
    }
    return true;
}

/* ------------------------------------------------------------------------------------------------ the BIOS */

#define BIOS_HEAD (512 * 1024) /* the ROM's directory and its version are in its first half megabyte */

/* An arcade board's BIOS: a PS2 ROM whose ROMVER says a development board (T) of no region (Z), as PCSX2X6 looks for */
static bool is_arcade_bios(const uint8_t *rom, size_t size)
{
    static const uint8_t RESET[10] = "RESET"; /* the directory's first entry: 10 bytes of name, 2, 4 of size */
    size_t dir = 0;
    while (dir + 16 <= size && memcmp(rom + dir, RESET, sizeof(RESET)))
        dir += 16;
    size_t file = 0;
    for (; dir + 16 <= size && rom[dir]; dir += 16)
    {
        const uint32_t bytes = (uint32_t)rom[dir + 12] | (uint32_t)rom[dir + 13] << 8 | (uint32_t)rom[dir + 14] << 16 |
                               (uint32_t)rom[dir + 15] << 24;
        if (!strncmp((const char *)rom + dir, "ROMVER", 10))
            return file + 6 <= size && rom[file + 4] == 'T' && rom[file + 5] == 'Z';
        if (bytes > 8u * 1024 * 1024 || file > size)
            return false;
        file += (bytes + 15u) & ~(size_t)15;
    }
    return false;
}

int system246_bios_list(const char *folder, char *out, size_t size)
{
    int count = 0;
    if (size)
        out[0] = '\0';
    DIR *d = opendir(folder);
    uint8_t *rom = d ? malloc(BIOS_HEAD) : NULL;
    struct dirent *e;
    while (rom && (e = readdir(d)))
    {
        char path[SwanStationPS5_PATH_MAX];
        if (e->d_name[0] == '.')
            continue;
        path_join(path, sizeof(path), folder, e->d_name);
        FILE *f = fopen(path, "rb");
        if (!f)
            continue;
        const size_t got = fread(rom, 1, BIOS_HEAD, f);
        long bytes = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : 0;
        fclose(f);
        if (got != BIOS_HEAD || bytes < 2 * 1024 * 1024 || bytes > 8 * 1024 * 1024 || !is_arcade_bios(rom, got))
            continue;
        const size_t used = strlen(out);
        if (used < size)
            snprintf(out + used, size - used, "%s%s", count ? ", " : "", e->d_name);
        ++count;
    }
    free(rom);
    if (d)
        closedir(d);
    return count;
}
#endif
