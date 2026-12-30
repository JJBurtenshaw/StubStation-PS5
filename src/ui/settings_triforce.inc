/*
 * TriforceStation - Settings' rows (ChihiroStation's, the arcade shelf's: Supermodel-PS5's way), included by settings_screen.c
 * (STATION_SETTINGS_INC in the profile).
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * A system's rows: STATION_SWAPS (SwanStationPS5's rows taken out, and the ones put in their places) and STATION_ADDS
 * (rows added at the start or the end of a tab), which station_rows (settings_screen.c) applies to each tab. A row:
 *   {section (a heading above it, or NULL), name, help, kind (K_TOGGLE, K_CHOICE, K_SLIDER, K_INFO, K_ACTION),
 *    when it applies (APPLY_NOW, APPLY_NEXT_GAME), special (SP_NONE, or a screen it opens), per-game (false) or
 *    global (true), the Settings field (BOOL_FIELD(x), INT_FIELD(x): src/SwanStationPS5.h, read and written by
 *    src/config.c), the choices' names and their count, a slider's base, and an order for the choices (or NULL)}
 * A system's settings reach its core as libretro options in src/core/host.c (apply_pce_options is TurboStation's).
 * settings_pce.inc and settings_saturn.inc are the two full examples.
 */

static const Row TRIFORCE_TRIGGERS[] = {
    {NULL, "Trigger effects", "The adaptive triggers. Automatic: {L2} and {R2} firm up like a brake and a gas pedal in the driving games. Off: no effect. The others give {L2} and {R2} that feel in every game.",
     K_CHOICE, APPLY_NOW, SP_NONE, false, INT_FIELD(trigger_effects), TRIGGER_FEELS, 6, 0, NULL},
};

static const char *const TRIFORCE_RES_NAMES[] = {"Auto (by screen)", "Native (640x480)", "2x (1280x960)", "3x (1920x1440)", "4x (2560x1920)"};

static const Row TRIFORCE_RES[] = {
    {NULL, "Internal resolution", "How sharply Dolphin draws the game's 3D: its own 640x480, or 2, 3 or 4 times that, for a sharper picture on a 4K screen. Auto picks by the screen: 4x on 4K, 3x on 1440p, 2x on 1080p. Higher takes more of the GPU: if a game slows down, step it down. Takes effect when the game starts; each game keeps its own.",
     K_CHOICE, APPLY_NEXT_GAME, SP_NONE, false, INT_FIELD(xbased_res), TRIFORCE_RES_NAMES, 5, 0, NULL},
};

static const char *const TRIFORCE_WHEEL_TURNS[] = {"180 degrees", "270 degrees", "360 degrees", "540 degrees", "900 degrees"};

static const Row TRIFORCE_WHEEL[] = {
    {"Steering wheel", "Steering wheel", "A Logitech G29 plays the driving games (F-Zero AX, Mario Kart Arcade GP) with its wheel and pedals; pressing the red dial puts a coin in, and {L3} + {R3} held on the wheel open the game menu. Let it finish turning by itself before a game starts. The controller still works.",
     K_TOGGLE, APPLY_NOW, SP_NONE, false, BOOL_FIELD(wheel), OFF_ON, 2, 0, NULL},
    {NULL, "Wheel rotation", "How far the wheel turns from full left to full right in the game. Less steers quicker. The cabinets turn about 270 degrees.",
     K_CHOICE, APPLY_NOW, SP_NONE, false, INT_FIELD(wheel_range), TRIFORCE_WHEEL_TURNS, 5, 0, NULL},
    {NULL, "Wheel force feedback", "How hard the wheel pulls and shakes, as the game asks of its cabinet's wheel. In a game, the wheel's red dial changes it by 5% a click. 0% turns it off.",
     K_SLIDER, APPLY_NOW, SP_NONE, false, INT_FIELD(wheel_force), NULL, 101, 0, NULL},
    {NULL, "Reverse wheel force", "Turn this on if the wheel pulls away from the middle, or the wrong way in a turn.",
     K_TOGGLE, APPLY_NOW, SP_NONE, false, BOOL_FIELD(wheel_force_invert), OFF_ON, 2, 0, NULL},
};

static const char *const TRIFORCE_HELP_TIMES[] = {"Off", "3 seconds", "5 seconds", "10 seconds", "15 seconds"};

static const Row TRIFORCE_HELP[] = {
    {NULL, "Help when a game starts", "The buttons, shown at the bottom left as each game starts: the game menu's combination, the {Touchpad} for a coin, {Options} for Start, and with Enable Test Menu on in the game menu {Up} for Test and {Down} for Service. The sticks never press Test, Service or a coin. How long it stays, or Off.",
     K_CHOICE, APPLY_NOW, SP_NONE, true, INT_FIELD(game_help), TRIFORCE_HELP_TIMES, 5, 0, NULL},
};

static const Row TRIFORCE_COVERS_ALL[] = {
    {NULL, "Look for missing covers", "Goes through the whole library now, in the background, looking again for each game's title screen on the console and your NFS shares (Skraper's screenshottitle beside the sets, or its screenshot when there's none). Another picture (a flyer, a logo) can be picked by hand: on the shelf, Details, then {Square}.", K_ACTION,
     APPLY_NOW, SP_COVERS_ALL, true, NO_FIELD, NULL, 0, 0, NULL},
    {NULL, "Export pictures", "Puts every game's pictures kept on the console in one zip in " SwanStationPS5_DATA_ROOT ": the title screens and the shelf's pictures you picked (media/screenshottitle), gameplay pictures (media/screenshot), cabinets (media/support), named as the shelf finds them. Unzip it into the folder that holds your sets, on your NFS share or another console, and the shelf there shows them.", K_ACTION,
     APPLY_NOW, SP_EXPORT_ART, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const Row TRIFORCE_VERSION[] = {
    {SwanStationPS5_TITLE, "Version", SwanStationPS5_TITLE "-PS5 by JJBurtenshaw: Triforce arcade games with Dolphin, on the Station interface.",
     K_INFO, APPLY_NOW, SP_VERSION, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const Row TRIFORCE_PEOPLE[] = {
    {"People", "Who's playing", "Profiles: each person keeps their own saves, save states, settings, play time and favourites. Games and covers are shared.",
     K_ACTION, APPLY_NOW, SP_WHO, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const StationSwap STATION_SWAPS[] = {
    DROP(DISPLAY, "Load HD textures"),
    /* Dolphin draws through Vulkan, so the CPU prescalers never see its picture: Internal resolution is the sharpness
     * control. A value saved for them is left unused (the GPU path ignores it). */
    DROP(DISPLAY, "Upscale filter"),
    DROP(DISPLAY, "Black frame insertion"), /* no black frame insertion until a fixed 120 Hz is known to work */
    DROP(DISPLAY, "BFI intensity"),
    /* Graphics: SwanStation's renderer and its enhancements, and the CPU Upscale (see Upscale filter above) */
    DROP(GRAPHICS, "Renderer"),
    SWAP(GRAPHICS, "Internal resolution", TRIFORCE_RES),
    DROP(GRAPHICS, "Precise geometry (PGXP)"),
    DROP(GRAPHICS, "True colour"),
    DROP(GRAPHICS, "Supersampling"),
    DROP(GRAPHICS, "Upscale"),
    /* Controls: Vibration and Rumble feel stay (the driving games' hits shake the controller: force_frame in
     * cores/dolphin/dolphin_libretro.cpp) */
    DROP(CONTROLS, "Controller"),
    DROP(CONTROLS, "Left stick as D-pad"), /* the core gives each cabinet its lever or its wheel */
    SWAP(CONTROLS, "Light bar", STATION_LIGHTBAR),
    DROP(CONTROLS, "Players"), /* two players at most on a Triforce cabinet */
    SWAP(CONTROLS, "Trigger effects", TRIFORCE_TRIGGERS),
    DROP(CONTROLS, "Swap {R2} / {L2} with {Cross} / {Square}"),
    DROP(CONTROLS, "NeGcon in compatible games"),
    DROP(CONTROLS, "Touchpad as a mouse"),
    DROP(CONTROLS, "Light gun"),
    DROP(CONTROLS, "Stick response"),
    DROP(CONTROLS, "Touchpad shortcuts"),
    DROP(LIBRARY, "Memory cards"), /* no Saves screen (STATION_NO_SAVES_SCREEN): Dolphin keeps the board's own */
    /* the arcade shelf (Supermodel-PS5's): title screens as posters, no discs or cases */
    DROP(LIBRARY, "Disc animation"),
    DROP(LIBRARY, "Disc in tray"),
    DROP(LIBRARY, "Jewel cases"),
    DROP(LIBRARY, "Case size"),
    DROP(LIBRARY, "Box backs"),
    DROP(LIBRARY, "Game logos"), /* (the title screens have the logo) */
    DROP(LIBRARY, "Spines"),
    DROP(LIBRARY, "Cover lighting"),
    DROP(LIBRARY, "Download missing covers"), /* nothing online has the Triforce sets' pictures: the shares' own only */
    SWAP(LIBRARY, "Look for every missing cover", TRIFORCE_COVERS_ALL),
    DROP(SYSTEM, "Start BIOS"),
    DROP(SYSTEM, "Region"), /* a new system's emulation rows go in its place: SWAP(SYSTEM, "Region", ...) */
    DROP(SYSTEM, "Fast CD loading"),
    DROP(SYSTEM, "PS1 startup intro"),
    DROP(SYSTEM, "Known game fixes"),
    DROP(SYSTEM, "Rewind"),
    DROP(SYSTEM, "Run-ahead"),
    DROP(SYSTEM, "Ask when a disc is put in"),
    DROP(SYSTEM, "Install to external memory"),
    DROP(SYSTEM, "Load whole disc into memory"), /* Dolphin does by itself */
    DROP(SYSTEM, "Keep disc copies on the console"),
    SWAP(SYSTEM, "Who's playing", TRIFORCE_PEOPLE),
    SWAP(ABOUT, "Version", TRIFORCE_VERSION),
    DROP(ABOUT, "BIOS"),
    DROP(ABOUT, "Created by"),
    DROP(ABOUT, "Check for updates"),
    DROP(ABOUT, "Check when " SwanStationPS5_TITLE " starts"),
};

static const StationAdd STATION_ADDS[] = {
    ADD(ABOUT, true, STATION_CREDITS_FIRST),
    ADD(DISPLAY, true, STATION_PICTURE),
    ADD(CONTROLS, false, STATION_GAME_MENU),
    ADD(CONTROLS, false, TRIFORCE_HELP),
    ADD(CONTROLS, false, TRIFORCE_WHEEL),
};
