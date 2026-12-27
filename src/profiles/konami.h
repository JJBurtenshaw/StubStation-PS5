/*
 * KonamiStation - the konami profile (make SYSTEM=konami): Konami's arcade boards, 1989 to 2002, with a small part
 * of MAME (MAME_SUBSET=konami tools/build-mame.sh; APP_CORE=stub for the test core). Its shelf is NaomiStation's and
 * Supermodel's: MAME's sets. A test build, with
 * the games' speed on screen.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef STATION_PROFILE_H
#define STATION_PROFILE_H

#define STATION_KONAMI 1                               /* this system's own code: #if defined(STATION_KONAMI) */
#define STATION_ARCADE_SHELF 1                         /* the arcade shelf, as Supermodel's: ROM sets, title screens as posters */
#define STATION_ARCADE_SETS 1                          /* an arcade app of its own: a game's sets one game, picked from a
                                                        * menu as it starts; a set on an NFS share is copied, with its
                                                        * parent's, before it starts (src/main.c, nfs_copy_begin) */
#define STATION_MAME_FOLDER 1                          /* a MAME ROMs folder read as it is: the sets on the game list */
#define STATION_BIOS_SETS "kviper", "konamigx"         /* the Viper and System GX boards' own zips, beside their games */
#define STATION_ARCADE_PADS 1                          /* a coin on a touchpad press */
#define STATION_TEST_MENU 1                            /* Enable Test Menu in the game menu: D-pad up Test, down Service */
#define STATION_ARCADE_ART 1                           /* title screens and in-game pictures downloaded (arcade_art_url) */
#define STATION_GAME_HELP 1                            /* the buttons' help as a game starts (Settings > Controls) */
#define STATION_NO_QUICK_RESUME 1                      /* Quick resume off at first: MAME's states of these boards aren't sure to work */
#define STATION_SPEED_READOUT 1                        /* Show FPS says the game's speed and how much faster it could run,
                                                        * and is on at first */
#define STATION_ARCADE_SYSTEMS "Konami's arcade boards, 1989 to 2002" /* under the logo as it starts */
#define SwanStationPS5_NAME "KonamiStation"            /* identifiers: network requests' User-Agent, Vulkan's app name */
#define SwanStationPS5_TITLE "KonamiStation"           /* what is shown on screen */
#define SwanStationPS5_TITLE_ID "PPSA98665"          /* also in systems/konami/sce_sys/param.json */
#define SwanStationPS5_DATA_ROOT "/data/KonamiStation" /* the data folder on the PS5 */
#define SwanStationPS5_VERSION "0.2.25" STATION_RC_SUFFIX
#define STATION_VRR 1 /* 120 Hz and VRR: the game's frames by its own clock (src/main.c, clock_wait) */
#define STATION_SYSTEM_NAME "Konami"                   /* the system, in the interface's texts */
#define STATION_CORE_NAME "MAME"                     /* the emulator */
#define STATION_USB_FOLDER "konami"                    /* games on a USB drive or extended storage: /mnt/usb0/konami... */
#define STATION_THEME_MAIN "Station"                 /* the names of the first two themes (src/ui/theme.c) */
#define STATION_THEME_LIGHT "Station Grey"
#define STATION_SAVE_SUFFIX ".sav"                   /* a game's save RAM: <saves>/<game file's name>.sav */

/* What kind of system it is (the shared code's switches; leave one out to get YmirStation's way) */
#define STATION_ROM_EXTENSIONS "zip;7z" /* MAME's sets */
#define STATION_NAME_REGIONS 1         /* no serials: a game's region comes from its file name, "(USA)" or "(JP)" */
#define STATION_SAV_SAVES 1            /* the Saves screen lists <saves>/<game>.sav (src/ui/sav_saves.inc) */
#define STATION_NO_SAVES_SCREEN 1      /* ...but it isn't offered: MAME reports no save RAM. It keeps a game's own data
                                        * (its EEPROM, its battery-backed memory) itself */
#define STATION_NO_CHD 1               /* the core shares no libchdr (src/ra/chd_reader.c: no .chd hashes) */
#define STATION_NO_BIOS 1              /* no BIOS to describe (src/main.c, app_describe_bios) */
#if !defined(STATION_MAME)
#define STATION_TEST_CORE 1            /* APP_CORE=stub: the built-in test core (src/core/stub_core.c) in MAME's place */
#endif

/* Its settings rows (src/ui/) and its credits (Settings > About) */
#define STATION_SETTINGS_INC "settings_konami.inc"
#define STATION_CREDITS_AUTHOR "JJBurtenshaw"
#define STATION_CREDITS_EMULATOR "MAME, by the MAME team, with libretro's core"

/* Art: libretro-thumbnails' folder for covers, title screens and gameplay pictures, and The Bezel Project's
 * (tools/make-art-index.py --system <prefix> <thumbnails> <bezels> <bezel folder> lists them; none for the stub) */
#define STATION_ART_PREFIX "konami"
#define STATION_THUMBNAILS ""          /* e.g. "Sega_-_Mega_Drive_-_Genesis" */
#define STATION_BEZELS ""              /* e.g. "MegaDrive" (thebezelproject/bezelproject-MegaDrive) */
#define STATION_BEZEL_FOLDER ""        /* e.g. "MegaDrive" (retroarch/overlay/GameBezels/MegaDrive) */

/* The empty shelf's lines (src/ui/coverflow.c) */
#define STATION_SHELF_TIP "Copy your games (MAME 0.289's .zip sets, such as gradius4.zip) over FTP, or add NFS shares in Settings > System."
#define STATION_DRIVES_TIP "Also: KonamiStation or konami folders in /mnt/usb0, /mnt/ext1"
#define STATION_BIOS_TIP "No BIOS needed (BIOS folder: %s/)"

#endif
