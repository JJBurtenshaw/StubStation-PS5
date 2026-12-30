/*
 * TriforceStation's game list: every Triforce set in MAME's driver, by its set name (the zip's name), and a disc image
 * (.iso, .gcm, .rvz...) by the title in its file name (triforce_games.inc, made by tools/make-triforce-games.py).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../SwanStationPS5.h"
#if defined(STATION_TRIFORCE)
#include "../arcade.h"
#include "../library.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

typedef struct
{
    const char *name, *parent, *title, *version, *maker;
    int year;
    const char *media; /* "GD-ROM" or "Cartridge" (NAND flash) */
    int non_game;      /* a firmware or update disc */
    const char *controls;
    int buttons, players;
} TriforceGame;

static const TriforceGame GAMES[] = {
#include "triforce_games.inc"
};

static const TriforceGame *by_set(const char *name, size_t n)
{
    for (size_t i = 0; i < sizeof(GAMES) / sizeof(GAMES[0]); ++i)
        if (strlen(GAMES[i].name) == n && !strncasecmp(GAMES[i].name, name, n))
            return &GAMES[i];
    return NULL;
}

/* A disc image's game, by its file name's letters and digits ("Mario Kart Arcade GP 2 (Japan).iso": the first line whose
 * words are all in it) */
static const TriforceGame *by_title(const char *name, size_t n)
{
    static const struct
    {
        const char *a, *b, *set;
    } NAMES[] = {
        {"mariokart", "gp2", "mkartag2"},       {"mariokart", "", "mkartagp"},
        {"fzeroax", "monster", "fzeroaxm"},     {"fzeroax", "", "fzeroax"},
        {"virtuastriker4", "2006", "vs42006"},  {"virtuastriker4", "", "vs4"},
        {"virtuastriker", "2002", "vs2002ex"},  {"virtuastriker3", "", "vs2002ex"},
        {"gekitou", "", "gekpurya"},            {"avalon", "client", "avalonc"},
        {"avalon", "", "avalons"},
    };
    char plain[128];
    size_t k = 0;
    for (size_t i = 0; i < n && k + 1 < sizeof(plain); ++i)
        if (isalnum((unsigned char)name[i]))
            plain[k++] = (char)tolower((unsigned char)name[i]);
    plain[k] = '\0';
    for (size_t i = 0; i < sizeof(NAMES) / sizeof(NAMES[0]); ++i)
        if (strstr(plain, NAMES[i].a) && strstr(plain, NAMES[i].b))
            return by_set(NAMES[i].set, strlen(NAMES[i].set));
    return NULL;
}

/* image: the path is a disc image, known by its title and not by a set's name */
static const TriforceGame *find(const char *path, bool *image)
{
    *image = false;
    if (!path)
        return NULL;
    const char *slash = strrchr(path, '/');
    const char *name = slash ? slash + 1 : path;
    const char *dot = strrchr(name, '.');
    const size_t n = dot ? (size_t)(dot - name) : strlen(name);
    const bool set_file = !dot || !strcasecmp(dot, ".zip") || !strcasecmp(dot, ".chd");
    const TriforceGame *g = by_set(name, n);
    if (set_file)
        return g;
    *image = true;
    return g ? g : by_title(name, n);
}

/* Every Triforce game is a disc read as it plays: nothing is copied from an NFS share before it starts (src/main.c,
 * nfs_copy_begin). 0 for a set on the list, -1 for one that isn't. */
int arcade_sets_of(const char *name, char *out, size_t size)
{
    (void)out, (void)size;
    bool image;
    return find(name, &image) ? 0 : -1;
}

/* The Key of Avalon: a player's cabinet (a client) does nothing without the server of the same version, a set of its own
 * (avalnc25a: avalns25a, avaloncf: avalonsf). False for any other game, and for a client whose server isn't in MAME. */
static bool server_set(const TriforceGame *g, char *out, size_t size)
{
    if (strncmp(g->version, "client", 6) || strlen(g->name) >= size)
        return false;
    str_copy(out, size, g->name);
    char *c = strchr(out, 'c');
    if (!c)
        return false;
    *c = 's';
    return by_set(out, strlen(out)) != NULL;
}

/* The zip of `set`, or of another revision of the title in the same role ("client", "server"), beside the game at `path`
 * or in a games folder: false, and `out` empty, when there is none */
static bool find_partner(const char *path, const TriforceGame *set, const char *role, char *out, size_t size)
{
    const char *game_folder(int index); /* src/main.c */
    char beside[SwanStationPS5_PATH_MAX];
    str_copy(beside, sizeof(beside), path);
    char *slash = strrchr(beside, '/');
    if (slash)
        *slash = '\0';
    for (size_t i = 0; i < sizeof(GAMES) / sizeof(GAMES[0]) + 1; ++i)
    {
        /* its own revision first, then the others of the title */
        const TriforceGame *const s = i ? &GAMES[i - 1] : set;
        if (strcmp(s->title, set->title) || strncmp(s->version, role, 6))
            continue;
        const char *folder = slash ? beside : NULL;
        for (int f = 0; folder; folder = game_folder(f++))
        {
            snprintf(out, size, "%s/%s.zip", folder, s->name);
            if (path_exists(out))
                return true;
        }
    }
    out[0] = '\0';
    return false;
}

/* The server's zip for a game that needs one to run beside it: false when it needs none. `set` is its name, `out` its
 * path, empty when it isn't there. */
bool triforce_server(const char *path, char *set, size_t set_size, char *out, size_t size)
{
    bool image;
    const TriforceGame *g = find(path, &image);
    out[0] = '\0';
    if (!g || image || !server_set(g, set, set_size))
        return false;
    find_partner(path, by_set(set, strlen(set)), "server", out, size);
    return true;
}

/* The player's cabinet for a server's set, the one to play when the server was started: false for any other game, and
 * when the cabinet's set isn't there (the server then runs alone, its demo on the screen) */
bool triforce_client(const char *path, char *out, size_t size)
{
    bool image;
    const TriforceGame *g = find(path, &image);
    char name[16];
    if (!g || image || strncmp(g->version, "server", 6) || strlen(g->name) >= sizeof(name))
        return false;
    str_copy(name, sizeof(name), g->name);
    char *s = strchr(name, 's'); /* avalns25: avalnc25 */
    if (!s)
        return false;
    *s = 'c';
    const TriforceGame *const client = by_set(name, strlen(name));
    return client && find_partner(path, client, "client", out, size);
}

bool arcade_game_info(const char *path, ArcadeGame *out)
{
    bool image;
    const TriforceGame *g = find(path, &image);
    if (!g || !out)
        return false;
    memset(out, 0, sizeof(*out));
    str_copy(out->title, sizeof(out->title), g->title);
    /* one game on the shelf for every set of a title: MAME has no parent for some (Virtua Striker 2002's three) */
    const TriforceGame *first = g;
    for (size_t i = sizeof(GAMES) / sizeof(GAMES[0]); i-- > 0;)
        if (!GAMES[i].parent[0] && !strcmp(GAMES[i].title, g->title))
            first = &GAMES[i];
    str_copy(out->set, sizeof(out->set), first->name);
    /* (an image's version isn't known from its title: its file name's region says what it can) */
    str_copy(out->version, sizeof(out->version), image ? "Disc image" : g->version);
    str_copy(out->maker, sizeof(out->maker), g->maker);
    out->year = g->year;
    /* the shelf's copy of a game: a disc image before MAME's sets (some don't start), the USA's before the others */
    const char *slash = strrchr(path, '/');
    const bool usa = image && library_name_region(slash ? slash + 1 : path) == 1;
    out->rank = usa ? -2 : image ? -1 : !strncmp(g->version, "server", 6) ? 2 : g != first ? 1 : 0;
    str_copy(out->board, sizeof(out->board), "Triforce");
    str_copy(out->media, sizeof(out->media), image ? "" : g->media);
    str_copy(out->controls, sizeof(out->controls), g->controls);
    out->buttons = g->buttons;
    out->players = g->players;
    out->non_game = g->non_game != 0;
    if (!image && !strcmp(g->media, "Cartridge") && strstr(g->title, "Mario Kart"))
    {
        out->non_game = true;
        str_copy(out->about, sizeof(out->about),
                 "MAME's dump of this cartridge is incomplete: use a disc image (.iso, .gcm, .rvz) instead.");
    }
    else if (strstr(g->title, "Avalon"))
    {
        char server[16];
        out->non_game = !server_set(g, server, sizeof(server));
        str_copy(out->about, sizeof(out->about),
                 !strncmp(g->version, "server", 6)
                     ? "The server the cabinets ask for: it runs by itself behind the client's set, the one to start."
                     : out->non_game ? "A card game for linked cabinets: one alone waits for the others."
                                     : "It needs its server's set too (avalns25 for avalnc25), which runs behind it.");
    }
    return true;
}

/* The players a game can have on a split screen, each on a linked cabinet (the core checks the disc's revision): 1 for a
 * game that isn't linked. The core's archive has two copies of Dolphin, so two at most. */
int triforce_link_players(const char *path)
{
    bool image;
    const TriforceGame *g = find(path, &image);
    return g && image && !strcmp(g->title, "Mario Kart Arcade GP 2") ? 2 : 1;
}
#endif
