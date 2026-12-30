/*
 * TriforceStation - the triforce profile (make SYSTEM=triforce): Sega, Namco and Nintendo's Triforce arcade board, with
 * Dolphin (cores/dolphin, tools/build-dolphin.sh; APP_CORE=stub for the test core). Started from StubStation's by
 * tools/new-station.py, its shelf ChihiroStation's: MAME's sets and disc images, their title screens as posters.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef STATION_PROFILE_H
#define STATION_PROFILE_H

#define STATION_TRIFORCE 1                              /* this system's own code: #if defined(STATION_TRIFORCE) */
#define STATION_ARCADE_SHELF 1                          /* the arcade shelf, as Supermodel's: ROM sets, title screens as posters */
#define STATION_ARCADE_SETS 1                           /* an arcade app of its own: a game's sets one game, picked from a
                                                         * menu as it starts (src/ui/coverflow.c) */
#define STATION_MAME_FOLDER 1                           /* a MAME ROMs folder read as it is: the sets on the game list, a
                                                         * GD-ROM's CHD in a folder of its set's name (src/library.c) */
#define STATION_BIOS_SETS "triforce"                    /* the board's BIOS sets: beside the games, not games */
/* no STATION_ARCADE_ART: MAME doesn't run the Triforce, so its pictures (ArcadeDB's) would be blank: the shelf
 * takes them from the NFS shares and the console only */
#define STATION_ARCADE_PADS 1                           /* a coin on a touchpad press; Test and Service on the D-pad */
#define STATION_TEST_MENU 1                             /* Enable Test Menu in the game menu: D-pad up Test, down Service */
#define STATION_WHEEL 1                                 /* a Logitech G29 in the driving games (src/platform/ps5_wheel_game.c) */
#define STATION_GAME_HELP 1                             /* the buttons' help as a game starts (Settings > Controls) */
#define STATION_SPLIT_SCREEN 2                          /* Settings > Controls > Split screen: Dolphin is in the app twice
                                                         * (tools/build-dolphin.sh), so two linked cabinets at most */
#define STATION_SPLIT_DEFAULT SPLIT_AUTO
#define STATION_SPLIT_HELP "Two players race each other in Mario Kart Arcade GP 2 (USA), side by side, one controller each: two linked cabinets. Each player puts in a coin and presses Start; save states are off meanwhile. Auto: when two controllers are on as the game starts. Other games start as usual."
#define STATION_NON_GAMES 1                             /* Settings > Library > Hide non-working games and non-games */
#define STATION_ARCADE_SYSTEMS "Triforce"               /* under the logo as it starts */
#define SwanStationPS5_NAME "TriforceStation"            /* identifiers: network requests' User-Agent, Vulkan's app name */
#define SwanStationPS5_TITLE "TriforceStation"           /* what is shown on screen */
#define SwanStationPS5_TITLE_ID "PPSA98664"             /* also in systems/triforce/sce_sys/param.json */
#define SwanStationPS5_DATA_ROOT "/data/TriforceStation" /* the data folder on the PS5 */
#define SwanStationPS5_VERSION "0.1.21" STATION_RC_SUFFIX
#define STATION_VRR 1 /* 120 Hz and VRR: the game's frames by its own clock (src/main.c, clock_wait) */
#define STATION_SYSTEM_NAME "Triforce"                  /* the system, in the interface's texts */
#define STATION_CORE_NAME "Dolphin"                    /* the emulator */
#define STATION_USB_FOLDER "triforce"                    /* games on a USB drive or extended storage: /mnt/usb0/triforce... */
#define STATION_THEME_MAIN "Triforce"                     /* the names of the first two themes (src/ui/theme.c) */
#define STATION_THEME_LIGHT "Cabinet"
#define STATION_SAVE_SUFFIX ".sav"                      /* a game's save RAM: <saves>/<game file's name>.sav */
#define STATION_NO_QUICK_RESUME 1                       /* Quick resume off at first: a state holds the whole board's memory */

/* What kind of system it is (the shared code's switches; leave one out to get YmirStation's way) */
#define STATION_ROM_EXTENSIONS "zip;iso;gcm;rvz;ciso;gcz;wia" /* MAME's sets (a game's zip, its PIC, the disc's key,
                                          * with its CHD in a folder of the same name beside it: vs4.zip,
                                          * vs4/gdt-0015a.chd), and disc images as Dolphin reads them */
#define STATION_NAME_REGIONS 1         /* no serials: a game's region comes from its file name, "(USA)" or "(JP)" */
#define STATION_SAV_SAVES 1            /* the Saves screen lists <saves>/<game>.sav (src/ui/sav_saves.inc) */
#define STATION_NO_SAVES_SCREEN 1      /* ...but it isn't offered: the board's memory cards and settings are Dolphin's own
                                        * files, in <saves>/dolphin/Triforce */
/* no STATION_CASE_CHOICE: the games are posters (coverflow.c, draw_poster), not cases */
#define STATION_NO_CHD 1               /* the core shares no libchdr (src/ra/chd_reader.c: no .chd hashes) */
#define STATION_NO_BIOS 1              /* no BIOS to describe (src/main.c, app_describe_bios): Dolphin starts the games
                                        * without the board's firmware; segaboot.gcm in the BIOS folder adds its test menu */
#if defined(STATION_DOLPHIN)
#define STATION_RESTART_TO_RESET 1     /* a reset starts the title again with the game (src/main.c) */
#else
#define STATION_TEST_CORE 1            /* APP_CORE=stub: the built-in test core (src/core/stub_core.c) in Dolphin's place */
#endif

/* Its settings rows (src/ui/) and its credits (Settings > About) */
#define STATION_SETTINGS_INC "settings_triforce.inc"
#define STATION_CREDITS_AUTHOR "JJBurtenshaw"
#define STATION_CREDITS_EMULATOR "Dolphin, by the Dolphin Emulator Project"

/* Art: libretro-thumbnails' folder for covers, title screens and gameplay pictures, and The Bezel Project's
 * (tools/make-art-index.py --system <prefix> <thumbnails> <bezels> <bezel folder> lists them; none for the stub) */
#define STATION_ART_PREFIX "triforce"
#define STATION_THUMBNAILS ""          /* e.g. "Sega_-_Mega_Drive_-_Genesis" */
#define STATION_BEZELS ""              /* e.g. "MegaDrive" (thebezelproject/bezelproject-MegaDrive) */
#define STATION_BEZEL_FOLDER ""        /* e.g. "MegaDrive" (retroarch/overlay/GameBezels/MegaDrive) */

/* The empty shelf's lines (src/ui/coverflow.c) */
#define STATION_SHELF_TIP "Copy your games (disc images, or MAME's .zip sets, each with its CHD in a folder of its name) over FTP, or add NFS shares in Settings > System."
#define STATION_DRIVES_TIP "Also: TriforceStation or triforce folders in /mnt/usb0, /mnt/ext1"
#define STATION_BIOS_TIP "No BIOS needed; segaboot.gcm adds the test menu (BIOS folder: %s/)"

#endif
