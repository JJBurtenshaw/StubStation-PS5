/*
 * SystemStation - the system246 profile (make SYSTEM=system246): Namco's System 246, System 256 and Super System 256
 * arcade boards (a PlayStation 2 inside), with PCSX2X6 (docs/SYSTEM246.md). Started
 * from StubStation's by tools/new-station.py, its shelf ChihiroStation's.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef STATION_PROFILE_H
#define STATION_PROFILE_H

#define STATION_SYSTEM246 1                            /* this system's own code: #if defined(STATION_SYSTEM246) */
#define STATION_ARCADE_SHELF 1                         /* the arcade shelf, as Supermodel's: title screens as posters */
#define STATION_ARCADE_SETS 1                          /* a game's dongles (its versions) are one game, picked from a
                                                        * menu as it starts (src/ui/coverflow.c) */
/* no STATION_ARCADE_ART: MAME doesn't run these games, so ArcadeDB has no pictures of them; the shelf takes them from
 * the NFS shares and the console only */
#define STATION_ARCADE_PADS 1                          /* a coin on a touchpad press; Test and Service on the D-pad */
#define STATION_NON_GAMES 1                            /* Settings > Library > Hide games that need a link */
#define STATION_TEST_MENU 1                            /* Enable Test Menu in the game menu: D-pad up Test, down Service */
#define STATION_GAME_BUTTONS 1                         /* Buttons in the game menu: the game's own controls, moved for it */
#define STATION_GAME_HELP 1                            /* the buttons' help as a game starts (Settings > Controls) */
#define STATION_ARCADE_SYSTEMS "Namco System 246 and 256" /* under the logo as it starts */
#define SwanStationPS5_NAME "SystemStation"            /* identifiers: network requests' User-Agent, Vulkan's app name */
#define SwanStationPS5_TITLE "SystemStation"           /* what is shown on screen */
#define SwanStationPS5_TITLE_ID "PPSA97246"            /* also in systems/system246/sce_sys/param.json */
#define SwanStationPS5_DATA_ROOT "/data/SystemStation" /* the data folder on the PS5 */
#define SwanStationPS5_VERSION "0.3.19" STATION_RC_SUFFIX
#define STATION_VRR 1 /* 120 Hz and VRR: the game's frames by its own clock (src/main.c, clock_wait) */
#define STATION_SYSTEM_NAME "System 246"               /* the system, in the interface's texts */
#if defined(STATION_PCSX2X6)
#define STATION_CORE_NAME "PCSX2X6"                    /* the emulator */
#define STATION_CREDITS_EMULATOR "PCSX2X6 by PS2Homebrew-arcade, from PCSX2"
#else
#define STATION_CORE_NAME "Stub test core"
#define STATION_CREDITS_EMULATOR "the built-in test core"
#endif
#define STATION_USB_FOLDER "system246"                 /* games on a USB drive or extended storage: /mnt/usb0/system246... */
#define STATION_THEME_MAIN "System 246"                /* the names of the first two themes (src/ui/theme.c) */
#define STATION_THEME_LIGHT "Cabinet"
#define STATION_SAVE_SUFFIX ".sav"                     /* a game's save RAM: <saves>/<game file's name>.sav */
#define STATION_NO_QUICK_RESUME 1                      /* Quick resume off at first: a state will hold the board's 128 MB */

/* What kind of system it is (the shared code's switches; leave one out to get YmirStation's way) */
#define STATION_ROM_EXTENSIONS "ps2;bin;gz" /* a game is its dongle's dump, named by its NM number (NM00004.ps2), its disc
                                             * beside it: src/core/system246_games.c says which files are */
#define STATION_NAME_REGIONS 1         /* no serials: a game's region comes from its file name, "(USA)" or "(JP)" */
#define STATION_SAV_SAVES 1            /* the Saves screen lists <saves>/<game>.sav (src/ui/sav_saves.inc) */
#define STATION_NO_SAVES_SCREEN 1      /* ...but it isn't offered: the board's memory is PCSX2X6's to keep */
/* no STATION_CASE_CHOICE: the games are posters (coverflow.c, draw_poster), not cases */
#define STATION_NO_CHD 1               /* the core shares no libchdr (src/ra/chd_reader.c: no .chd hashes) */
#define STATION_TEST_CORE 1            /* APP_CORE=stub: the built-in test core (src/core/stub_core.c) in PCSX2X6's place */

/* Its settings rows (src/ui/) and its credits (Settings > About) */
#define STATION_SETTINGS_INC "settings_system246.inc"
#define STATION_CREDITS_AUTHOR "JJBurtenshaw"

/* Art: libretro-thumbnails' folder for covers, title screens and gameplay pictures, and The Bezel Project's: none */
#define STATION_ART_PREFIX "system246"
#define STATION_THUMBNAILS ""
#define STATION_BEZELS ""
#define STATION_BEZEL_FOLDER ""

/* The empty shelf's lines (src/ui/coverflow.c) */
#define STATION_SHELF_TIP "Copy your games (each dongle's dump and its disc's or hard disk's .chd, .iso or .img, zipped or not, both named by the NM number) over FTP, or add NFS shares in Settings > System."
#define STATION_DRIVES_TIP "Also: SystemStation or system246 folders in /mnt/usb0, /mnt/ext1"
#define STATION_BIOS_TIP "The games need an arcade (COH-H) BIOS, under any name: %s/"

#endif
