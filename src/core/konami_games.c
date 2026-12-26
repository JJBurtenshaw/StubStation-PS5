/*
 * KonamiStation's game list: the sets of the games MAME runs on Konami's GTI Club (gticlub.cpp), ZR107 (zr107.cpp),
 * NWK-TR (nwk-tr.cpp), Hornet (hornet.cpp), Viper (viper.cpp) and M2 (konamim2.cpp) boards, by their names in MAME
 * (the zip's name).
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
    const char *disk; /* a Viper game's memory card or an M2 game's CD, a disk image beside the zips: <set>/<disk>.chd */
} GAMES[] = {
    {"gticlubu", "gticlub", "GTI Club", "USA, UAA", 1996, "GTI Club", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"gticlub", "", "GTI Club", "Europe, EAA", 1996, "GTI Club", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"gticluba", "gticlub", "GTI Club", "Asia, AAA", 1996, "GTI Club", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"gticlubj", "gticlub", "GTI Club", "Japan, JAA", 1996, "GTI Club", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"slrasslt", "", "Solar Assault", "USA, UAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1, NULL},
    {"slrassltj", "slrasslt", "Solar Assault", "Japan, Revised, JAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1, NULL},
    {"slrassltj1", "slrasslt", "Solar Assault", "Japan, JAA", 1997, "GTI Club", "Analog stick, %d buttons", 3, 1, NULL},
    {"hangpltu", "hangplt", "Hang Pilot", "USA, UAA", 1997, "GTI Club", "Control bar, two screens", 0, 1, NULL},
    {"hangplt", "", "Hang Pilot", "Japan, JAB", 1997, "GTI Club", "Control bar, two screens", 0, 1, NULL},
    {"thunderhu", "thunderh", "Operation Thunder Hurricane", "USA, UAA", 1997, "GTI Club", "Light gun, %d buttons", 2, 2, NULL},
    {"thunderh", "", "Operation Thunder Hurricane", "Europe, EAA", 1997, "GTI Club", "Light gun, %d buttons", 2, 2, NULL},
    {"midnrun", "", "Midnight Run: Road Fighter 2", "Europe, 1.11, EAA", 1995, "ZR107", "Steering wheel, pedals", 0, 1, NULL},
    {"midnruna2", "midnrun", "Midnight Run: Road Fighter 2", "Asia, 1.10, AAA, newer sound", 1995, "ZR107", "Steering wheel, pedals", 0, 1, NULL},
    {"midnruna", "midnrun", "Midnight Run: Road Fighter 2", "Asia, 1.10, AAA, older sound", 1995, "ZR107", "Steering wheel, pedals", 0, 1, NULL},
    {"midnrunj", "midnrun", "Midnight Run: Road Fighter 2", "Japan, 1.10, JAD", 1995, "ZR107", "Steering wheel, pedals", 0, 1, NULL},
    {"windheatu", "windheat", "Winding Heat", "USA, 2.22, UBC", 1996, "ZR107", "Steering wheel, pedals", 0, 1, NULL},
    {"windheat", "", "Winding Heat", "Europe, 2.11, EAA", 1996, "ZR107", "Steering wheel, pedals", 0, 1, NULL},
    {"windheata", "windheat", "Winding Heat", "Asia, 2.11, AAA", 1996, "ZR107", "Steering wheel, pedals", 0, 1, NULL},
    {"windheatj", "windheat", "Winding Heat", "Japan, 2.11, JAA", 1996, "ZR107", "Steering wheel, pedals", 0, 1, NULL},
    {"waveshrk", "jetwave", "Jet Wave", "USA, Wave Shark, 1.04, UAB", 1996, "ZR107", "Handlebar, throttle, %d button", 1, 1, NULL},
    {"jetwave", "", "Jet Wave", "Europe, 1.04, EAB", 1996, "ZR107", "Handlebar, throttle, %d button", 1, 1, NULL},
    {"jetwavej", "jetwave", "Jet Wave", "Japan, 1.04, JAB", 1996, "ZR107", "Handlebar, throttle, %d button", 1, 1, NULL},
    {"racingj", "", "Racing Jam", "USA, GQ676UAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjm", "racingj", "Racing Jam", "USA, GM676UAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjn", "racingj", "Racing Jam", "USA, GN676UAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingje", "racingj", "Racing Jam", "Europe, GQ676EAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjme", "racingj", "Racing Jam", "Europe, GM676EAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjne", "racingj", "Racing Jam", "Europe, GN676EAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingja", "racingj", "Racing Jam", "Asia, GQ676AAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjma", "racingj", "Racing Jam", "Asia, GM676AAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjna", "racingj", "Racing Jam", "Asia, GN676AAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjj", "racingj", "Racing Jam", "Japan, GQ676JAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjmj", "racingj", "Racing Jam", "Japan, GM676JAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingjnj", "racingj", "Racing Jam", "Japan, GN676JAC", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2", "", "Racing Jam: Chapter II", "USA, GQ888UAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2m", "racingj2", "Racing Jam: Chapter II", "USA, GM888UAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2n", "racingj2", "Racing Jam: Chapter II", "USA, GN888UAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2e", "racingj2", "Racing Jam: Chapter II", "Europe, GQ888EAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2me", "racingj2", "Racing Jam: Chapter II", "Europe, GM888EAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2ne", "racingj2", "Racing Jam: Chapter II", "Europe, GN888EAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2a", "racingj2", "Racing Jam: Chapter II", "Asia, GQ888AAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2ma", "racingj2", "Racing Jam: Chapter II", "Asia, GM888AAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2na", "racingj2", "Racing Jam: Chapter II", "Asia, GN888AAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2j", "racingj2", "Racing Jam: Chapter II", "Japan, GQ888JAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2mj", "racingj2", "Racing Jam: Chapter II", "Japan, GM888JAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"racingj2nj", "racingj2", "Racing Jam: Chapter II", "Japan, GN888JAA", 1998, "NWK-TR", "Steering wheel, pedals, handbrake", 0, 1, NULL},
    {"thrilld", "", "Thrill Drive", "USA, UDE", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldb", "thrilld", "Thrill Drive", "USA, UDB", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrillde", "thrilld", "Thrill Drive", "Europe, EDE", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldbe", "thrilld", "Thrill Drive", "Europe, EDB", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrillda", "thrilld", "Thrill Drive", "Asia, ACE", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldab", "thrilld", "Thrill Drive", "Asia, ABE", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldba", "thrilld", "Thrill Drive", "Asia, ACB", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldbab", "thrilld", "Thrill Drive", "Asia, ABB", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldj", "thrilld", "Thrill Drive", "Japan, JCE", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldja", "thrilld", "Thrill Drive", "Japan, JAE", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldbj", "thrilld", "Thrill Drive", "Japan, JCB", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"thrilldbja", "thrilld", "Thrill Drive", "Japan, JAB", 1998, "NWK-TR", "Steering wheel, pedals", 0, 1, NULL},
    {"gradius4u", "gradius4", "Gradius IV", "USA, UAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"gradius4ua", "gradius4", "Gradius IV", "USA, UAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"gradius4", "", "Gradius IV", "Japan, JAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"gradius4a", "gradius4", "Gradius IV", "Asia, AAC", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"gradius4ja", "gradius4", "Gradius IV", "Japan, JAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"gradius4aa", "gradius4", "Gradius IV", "Asia, AAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"nbapbp", "", "NBA Play By Play", "USA, UAB", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"nbapbpua", "nbapbp", "NBA Play By Play", "USA, UAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"nbaatw", "nbapbp", "NBA Play By Play", "Europe, NBA All The Way, EAB", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"nbaatwa", "nbapbp", "NBA Play By Play", "Europe, NBA All The Way, EAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"nbapbpa", "nbapbp", "NBA Play By Play", "Asia, AAB", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"nbapbpaa", "nbapbp", "NBA Play By Play", "Asia, AAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"nbapbpj", "nbapbp", "NBA Play By Play", "Japan, JAB", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"nbapbpja", "nbapbp", "NBA Play By Play", "Japan, JAA", 1998, "Hornet", "Joystick, %d buttons", 3, 2, NULL},
    {"sscope", "", "Silent Scope", "USA, 1.33, UAD", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeuc", "sscope", "Silent Scope", "USA, 1.30, UAC", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeub", "sscope", "Silent Scope", "USA, 1.20, UAB", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeua", "sscope", "Silent Scope", "USA, 1.00, UAA", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopee", "sscope", "Silent Scope", "Europe, 1.33, EAD", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeec", "sscope", "Silent Scope", "Europe, 1.30, EAC", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeeb", "sscope", "Silent Scope", "Europe, 1.20, EAB", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeea", "sscope", "Silent Scope", "Europe, 1.00, EAA", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopea", "sscope", "Silent Scope", "Asia, 1.33, AAD", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeac", "sscope", "Silent Scope", "Asia, 1.30, AAC", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeab", "sscope", "Silent Scope", "Asia, 1.20, AAB", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeaa", "sscope", "Silent Scope", "Asia, 1.00, AAA", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopejb", "sscope", "Silent Scope", "Japan, 1.20, JAB", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscopeja", "sscope", "Silent Scope", "Japan, 1.00, JAA", 1999, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2", "", "Silent Scope 2", "USA, Dark Silhouette, 1.03, UAD", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2uc", "sscope2", "Silent Scope 2", "USA, Dark Silhouette, 1.02, UAC", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2ub", "sscope2", "Silent Scope 2", "USA, Dark Silhouette, 1.01, UAB", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2e", "sscope2", "Silent Scope 2", "Europe, Fatal Judgement, 1.03, EAD", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2ec", "sscope2", "Silent Scope 2", "Europe, Fatal Judgement, 1.02, EAC", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2eb", "sscope2", "Silent Scope 2", "Europe, Fatal Judgement, 1.01, EAB", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2a", "sscope2", "Silent Scope 2", "Asia, Innocent Sweeper, 1.03, AAD", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2ac", "sscope2", "Silent Scope 2", "Asia, Innocent Sweeper, 1.02, AAC", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2ab", "sscope2", "Silent Scope 2", "Asia, Innocent Sweeper, 1.01, AAB", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2j", "sscope2", "Silent Scope 2", "Japan, Innocent Sweeper, 1.03, JAD", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2jc", "sscope2", "Silent Scope 2", "Japan, Innocent Sweeper, 1.02, JAC", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"sscope2jb", "sscope2", "Silent Scope 2", "Japan, Innocent Sweeper, 1.01, JAB", 2000, "Hornet", "Light gun, scope, %d button", 1, 1, NULL},
    {"terabrst", "", "Teraburst", "USA, 1998/07/17, UEL", 1998, "Hornet", "Light gun, %d buttons", 2, 2, NULL},
    {"terabrstua", "terabrst", "Teraburst", "USA, 1998/02/25, UAA", 1998, "Hornet", "Light gun, %d buttons", 2, 2, NULL},
    {"terabrstj", "terabrst", "Teraburst", "Japan, 1998/07/17, JEL", 1998, "Hornet", "Light gun, %d buttons", 2, 2, NULL},
    {"terabrstja", "terabrst", "Teraburst", "Japan, 1998/02/25, JAA", 1998, "Hornet", "Light gun, %d buttons", 2, 2, NULL},
    {"terabrsta", "terabrst", "Teraburst", "Asia, 1998/07/17, HEL", 1998, "Hornet", "Light gun, %d buttons", 2, 2, NULL},
    {"terabrstaa", "terabrst", "Teraburst", "Asia, 1998/02/25, HAA", 1998, "Hornet", "Light gun, %d buttons", 2, 2, NULL},
    {"thrild2", "", "Thrill Drive 2", "Europe, EBB", 2001, "Viper", "Steering wheel, pedals", 0, 1, "a41b02"},
    {"thrild2a", "thrild2", "Thrill Drive 2", "Asia, AAA", 2001, "Viper", "Steering wheel, pedals", 0, 1, "a41a02"},
    {"thrild2j", "thrild2", "Thrill Drive 2", "Japan, JAA", 2001, "Viper", "Steering wheel, pedals", 0, 1, "a41a02"},
    {"gticlub2ea", "gticlub2", "GTI Club 2: Corso Italiano", "Europe, Driving Party, EAA", 2000, "Viper", "Steering wheel, pedals, handbrake", 0, 1, "941a02"},
    {"gticlub2", "", "GTI Club 2: Corso Italiano", "Japan, JAB", 2000, "Viper", "Steering wheel, pedals, handbrake", 0, 1, "941b02"},
    {"xtrial", "", "Xtrial Racing", "Japan, JAB", 2002, "Viper", "Steering wheel, pedals, handbrake", 0, 1, "b4xb02"},
    {"code1d", "", "Code One Dispatch", "USA, 1.21, UAD", 2000, "Viper", "Steering wheel, pedals, %d button", 1, 1, "922d02"},
    {"code1db", "code1d", "Code One Dispatch", "USA, 1.16, UAB", 2000, "Viper", "Steering wheel, pedals, %d button", 1, 1, "922b02"},
    {"jpark3u", "jpark3", "Jurassic Park III", "USA, UBC", 2001, "Viper", "Light gun, %d button", 1, 2, "b41c02"},
    {"jpark3", "", "Jurassic Park III", "Europe, EBC", 2001, "Viper", "Light gun, %d button", 1, 2, "b41c02"},
    {"wcombatu", "wcombat", "Warzaid", "USA, UCD", 2002, "Viper", "Light gun, %d button", 1, 2, "c22d02"},
    {"p911ud", "p911", "Police 911", "USA, UAD", 2000, "Viper", "Light gun, body sensor, %d button", 1, 1, "a00eaa02"},
    {"p911ed", "p911", "Police 911", "Europe, Police 24/7, EAD", 2000, "Viper", "Light gun, body sensor, %d button", 1, 1, "a00eaa02"},
    {"p911", "", "Police 911", "Asia, The Keisatsukan, AAE", 2000, "Viper", "Light gun, body sensor, %d button", 1, 1, "a00uad02"},
    {"sscopexu", "sscopex", "Silent Scope EX", "USA, 1.20, UAC", 2001, "Viper", "Light gun, scope, %d button", 1, 1, "a13c02"},
    {"sscopex", "", "Silent Scope EX", "Europe, 1.20, EAC", 2001, "Viper", "Light gun, scope, %d button", 1, 1, "a13c02"},
    {"tsurugi", "", "Tsurugi", "Europe, EAB", 2002, "Viper", "Light gun as the sword, %d buttons", 3, 1, "a30b02"},
    {"p9112", "", "Police 911 2", "USA, UAA:B", 2001, "Viper", "Light gun, body sensor, %d button", 1, 1, "b11a02"},
    {"sscopefh", "", "Silent Scope Fortune Hunter", "Europe, EAA", 2002, "Viper", "Light gun, scope, %d button", 1, 1, "ccca02"},
    {"mocapb", "", "Mocap Boxing", "Asia, AAB", 2001, "Viper", "Motion gloves, %d buttons", 6, 1, "a29b02"},
    {"mocapbj", "mocapb", "Mocap Boxing", "Japan, JAA", 2001, "Viper", "Motion gloves, %d buttons", 6, 1, "a29a02"},
    {"boxingm", "", "Boxing Mania", "Japan, Ashita no Joe, JAA", 2001, "Viper", "Punch pads, body sensor, %d buttons", 9, 1, "a45a02"},
    {"mocapglf", "", "Mocap Golf", "Europe, EAA:B", 2001, "Viper", "Golf club: swing the controller", 0, 4, "b33a02"},
    {"totlvice", "", "Total Vice", "Europe, EBA", 1997, "M2", "Light gun, %d button", 1, 2, "639eba01"},
    {"evilngt", "", "Evil Night", "USA, UBA", 1998, "M2", "Light gun, %d button", 1, 3, "810uba02"},
    {"hellngt", "evilngt", "Evil Night", "Europe, Hell Night, EAA", 1998, "M2", "Light gun, %d button", 1, 3, "810eaa02"},
    {"polystar", "", "Tobe! Polystars", "Japan, JAA", 1997, "M2", "Joystick, %d buttons", 3, 2, "623jaa02"},
    {"heatof11", "", "Heat of Eleven '98", "Europe, EAA", 1998, "M2", "Joystick, %d buttons", 3, 2, "703eaa02"},
    {"btltryst", "", "Battle Tryst", "Japan, JAC", 1998, "M2", "Joystick, %d buttons", 3, 2, "636jac02"},
    {"le2u", "le2", "Lethal Enforcers II", "USA, Gun Fighters, UAA", 1994, "System GX", "Light gun, %d button", 1, 2, NULL},
    {"le2", "", "Lethal Enforcers II", "Europe, Gun Fighters, EAA", 1994, "System GX", "Light gun, %d button", 1, 2, NULL},
    {"le2j", "le2", "Lethal Enforcers II", "Japan, The Western, JAA", 1994, "System GX", "Light gun, %d button", 1, 2, NULL},
    {"fantjour", "", "Fantastic Journey", "Europe, EAA", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"fantjoura", "fantjour", "Fantastic Journey", "Asia, AAA", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"gokuparo", "fantjour", "Fantastic Journey", "Japan, Gokujou Parodius, JAD", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"crzcross", "", "Crazy Cross", "Europe, EAA", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"puzldama", "crzcross", "Crazy Cross", "Japan, Taisen Puzzle-dama, JAA", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"soccerssu", "soccerss", "Soccer Superstars", "USA, UAC", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"soccerss", "", "Soccer Superstars", "Europe, EAC", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"soccerssj", "soccerss", "Soccer Superstars", "Japan, JAC", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"soccerssja", "soccerss", "Soccer Superstars", "Japan, JAA", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"soccerssa", "soccerss", "Soccer Superstars", "Asia, AAA", 1994, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"mtwinbee", "tbyahhoo", "Twin Bee Yahhoo!", "Europe, Magical Twin Bee, EAA", 1995, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"tbyahhoo", "", "Twin Bee Yahhoo!", "Japan, JAA", 1995, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"dragoona", "", "Dragoon Might", "Asia, AAB", 1995, "System GX", "Joystick, %d buttons", 6, 2, NULL},
    {"dragoonj", "dragoona", "Dragoon Might", "Japan, JAA", 1995, "System GX", "Joystick, %d buttons", 6, 2, NULL},
    {"tkmmpzdm", "", "Tokimeki Memorial Taisen Puzzle-dama", "Japan, JAB", 1995, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"salmndr2", "", "Salamander 2", "Japan, JAA", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"salmndr2a", "salmndr2", "Salamander 2", "Asia, AAB", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"sexyparo", "", "Sexy Parodius", "Japan, JAA", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"sexyparoa", "sexyparo", "Sexy Parodius", "Asia, AAA", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"rungun2", "", "Run and Gun 2", "USA, UAA", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"slamdnk2", "rungun2", "Run and Gun 2", "Japan, Slam Dunk 2, JAA", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"rushhero", "", "Rushing Heroes", "USA, UAB", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"vsnetscru", "vsnetscr", "Versus Net Soccer", "USA, UAB", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"vsnetscr", "", "Versus Net Soccer", "Europe, EAD", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"vsnetscreb", "vsnetscr", "Versus Net Soccer", "Europe, EAB", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"vsnetscra", "vsnetscr", "Versus Net Soccer", "Asia, AAA", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"vsnetscrj", "vsnetscr", "Versus Net Soccer", "Japan, JAB", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"daiskiss", "", "Daisu-Kiss", "Japan, JAA", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"tokkae", "", "Taisen Tokkae-dama", "Japan, JAA", 1996, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"winspike", "", "Winning Spike", "Europe, EAA", 1997, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"winspikea", "winspike", "Winning Spike", "Asia, AAA", 1997, "System GX", "Joystick, %d buttons", 3, 2, NULL},
    {"winspikej", "winspike", "Winning Spike", "Japan, JAA", 1997, "System GX", "Joystick, %d buttons", 3, 2, NULL},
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
 * and a Viper or System GX game's board's (kviper, konamigx), one a line; -1 for a set not on the list */
int arcade_sets_of(const char *name, char *out, size_t size)
{
    const int i = find(name);
    if (i < 0)
        return -1;
    return snprintf(out, size, "%s\n%s%s%s", GAMES[i].name, GAMES[i].parent, GAMES[i].parent[0] ? "\n" : "",
                    !strcmp(GAMES[i].board, "Viper") ? "kviper\n"
                    : !strcmp(GAMES[i].board, "System GX") ? "konamigx\n" : "");
}

/* A game's disk image, for `where` 0, 1, 2...: each place it may be in, from the folder `dir` with its zip (MAME's own
 * places, <set>/ and <parent>/, then the same in a chd or chds folder in it or beside it). False past the last one, and
 * for a game without one. `own` gets where MAME looks first, from the zip's folder: <set>/<disk>.chd. */
bool konami_disk_path(const char *name, const char *dir, int where, char *out, size_t size, char *own, size_t own_size)
{
    static const char *const FOLDERS[] = {"", "/chd", "/chds", "/CHD", "/CHDs", "/../chd", "/../chds", "/../CHD", "/../CHDs"};
    const int i = find(name);
    if (i < 0 || !GAMES[i].disk || where < 0 || where >= (int)(sizeof(FOLDERS) / sizeof(FOLDERS[0])) * 2)
        return false;
    snprintf(own, own_size, "%s/%s.chd", GAMES[i].name, GAMES[i].disk);
    const char *folder = FOLDERS[where / 2], *slash = strrchr(dir, '/');
    int up = (int)strlen(dir); /* beside the zip's folder: its own name taken off */
    if (!strncmp(folder, "/..", 3))
    {
        folder += 3;
        up = slash ? (int)(slash - dir) : up;
    }
    snprintf(out, size, "%.*s%s/%s/%s.chd", up, dir, folder,
             where % 2 && GAMES[i].parent[0] ? GAMES[i].parent : GAMES[i].name, GAMES[i].disk);
    return true;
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

bool konami_gun_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && !strncmp(GAMES[i].controls, "Light gun", 9);
}

bool konami_sword_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && !strcmp(GAMES[i].title, "Tsurugi");
}

bool konami_golf_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && !strcmp(GAMES[i].title, "Mocap Golf");
}

bool konami_own_sight_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && (!strncmp(GAMES[i].title, "Silent Scope", 12) || !strcmp(GAMES[i].title, "Teraburst"));
}

bool konami_bomb_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && (!strcmp(GAMES[i].title, "Teraburst") || !strcmp(GAMES[i].title, "Operation Thunder Hurricane"));
}

bool konami_wheel_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && !strncmp(GAMES[i].controls, "Steering wheel", 14);
}

bool konami_handlebar_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && !strncmp(GAMES[i].controls, "Handlebar", 9);
}

bool konami_handbrake_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && strstr(GAMES[i].controls, "handbrake") != NULL;
}

/* GTI Club 2's cars roll over in sharp turns at full lock, on the cabinet too (its demo shows it off: "ROLLING") */
bool konami_tippy_game(const char *path)
{
    const int i = find(path);
    return i >= 0 && (!strcmp(GAMES[i].name, "gticlub2") || !strcmp(GAMES[i].parent, "gticlub2"));
}

/* Solar Assault stops at "24G BAD : EEPROM PARAMETER IS ILLIGAL." with the EEPROM MAME starts it with, on a PC too
 * (mametesters.org 9299), until Test is held through a reset: the game then writes its EEPROM anew */
bool konami_needs_setup(const char *path)
{
    const int i = find(path);
    return i >= 0 && !strcmp(GAMES[i].title, "Solar Assault");
}
#endif
