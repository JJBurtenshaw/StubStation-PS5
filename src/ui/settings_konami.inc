/*
 * KonamiStation - Settings' rows (ChihiroStation's, the arcade shelf's: Supermodel-PS5's way), included by settings_screen.c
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

static const Row KONAMI_PADS[] = {
    {NULL, "Left stick as D-pad", "The left stick moves the D-pad too.",
     K_TOGGLE, APPLY_NOW, SP_NONE, false, INT_FIELD(stick_dpad), STATION_STICK, 2, 0, STATION_STICK_ORDER},
};

static const char *const KONAMI_TRIGGER_FEELS[] = {"Off", "On"};

static const Row KONAMI_TRIGGERS[] = {
    {NULL, "Trigger effects", "The adaptive triggers in the light gun games: {R2} resists, then clicks like a gun's trigger. Off: no effect.",
     K_TOGGLE, APPLY_NOW, SP_NONE, false, INT_FIELD(trigger_effects), KONAMI_TRIGGER_FEELS, 2, 0, NULL},
};

static const char *const KONAMI_STEERING[] = {"Automatic", "Direct", "Gradual"};

static const char *const KONAMI_WHEEL_TURN[] = {"180 degrees", "270 degrees", "360 degrees", "540 degrees", "900 degrees"};
static const char *const KONAMI_WHEEL_FORCE[] = {"Off", "Light", "Medium", "Strong"};
static const char *const KONAMI_WHEEL_WAY[] = {"Normal", "Reversed"};

static const Row KONAMI_STEER[] = {
    {NULL, "Steering", "How the left stick turns a cabinet's wheel. Gradual: the wheel takes a quarter of a second to full lock, as a real one would. Direct: it goes where the stick is at once. Automatic: Gradual in GTI Club 2, whose cars roll over in sharp turns, and Direct in the other games.",
     K_CHOICE, APPLY_NOW, SP_NONE, false, INT_FIELD(steering), KONAMI_STEERING, 3, 0, NULL},
    {NULL, "Racing wheel turn", "A Logitech G29 (its switch on PS4) plays the driving games. How far it turns from full left to full right: less makes the steering quicker, more makes it finer. The arcade's wheels turned about 270 degrees.",
     K_CHOICE, APPLY_NOW, SP_NONE, false, INT_FIELD(wheel_turn), KONAMI_WHEEL_TURN, 5, 0, NULL},
    {NULL, "Racing wheel force", "How hard the wheel pulls: the games' own signals to their cabinet's steering motor. Off: no force.",
     K_CHOICE, APPLY_NOW, SP_NONE, false, INT_FIELD(wheel_force), KONAMI_WHEEL_FORCE, 4, 0, NULL},
    {NULL, "Racing wheel force direction", "Reversed, if the wheel pulls away from the centre in a game when it should pull back.",
     K_TOGGLE, APPLY_NOW, SP_NONE, false, BOOL_FIELD(wheel_reversed), KONAMI_WHEEL_WAY, 2, 0, NULL},
};

static const char *const KONAMI_GYRO[] = {"Automatic", "Off", "On"};

static const Row KONAMI_AIM[] = {
    {NULL, "Gyro aiming", "The light gun games aimed by tilting the controller (its motion sensor); {L3} centres the sight where you point. Off: the left stick aims. Automatic: tilting in every gun game, and the left stick for Tsurugi's sword. Mocap Golf's club is swung with the controller too, unless this is Off.",
     K_CHOICE, APPLY_NEXT_GAME, SP_NONE, false, INT_FIELD(lightgun), KONAMI_GYRO, 3, 0, NULL},
    STATION_CROSSHAIR_ROWS,
};

/* the launch: a disc's (SwanStationPS5's rows) and a cartridge's (the snap case and box tests), each on its own */
static const char *const KONAMI_HELP_TIMES[] = {"Off", "3 seconds", "5 seconds", "10 seconds", "15 seconds"};

static const Row KONAMI_HELP[] = {
    {NULL, "Help when a game starts", "The buttons, shown at the bottom left as each game starts: the game menu's combination, the {Touchpad} for a coin, {Options} for Start, and, with Enable Test Menu on in the game menu, {Up} for Test and {Down} for Service. How long it stays, or Off.",
     K_CHOICE, APPLY_NOW, SP_NONE, true, INT_FIELD(game_help), KONAMI_HELP_TIMES, 5, 0, NULL},
};

static const Row KONAMI_COVERS_ALL[] = {
    {NULL, "Look for missing covers", "Goes through the whole library now, in the background, looking again for each game's title screen on the console and your NFS shares (Skraper's screenshottitle beside the sets, or its screenshot when there's none). Another picture (a flyer, a logo) can be picked by hand: on the shelf, Details, then {Square}.", K_ACTION,
     APPLY_NOW, SP_COVERS_ALL, true, NO_FIELD, NULL, 0, 0, NULL},
    {NULL, "Export pictures", "Puts every game's pictures kept on the console in one zip in " SwanStationPS5_DATA_ROOT ": the title screens and the shelf's pictures you picked (media/screenshottitle), gameplay pictures (media/screenshot), cabinets (media/support), named as the shelf finds them. Unzip it into the folder that holds your sets, on your NFS share or another console, and the shelf there shows them.", K_ACTION,
     APPLY_NOW, SP_EXPORT_ART, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const Row KONAMI_VERSION[] = {
    {SwanStationPS5_TITLE, "Version", SwanStationPS5_TITLE "-PS5 by JJBurtenshaw: Konami's 3D arcade games with MAME's emulation, on the Station interface. A test build.",
     K_INFO, APPLY_NOW, SP_VERSION, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const Row KONAMI_PEOPLE[] = {
    {"People", "Who's playing", "Profiles: each person keeps their own saves, save states, settings, play time and favourites. Games and covers are shared.",
     K_ACTION, APPLY_NOW, SP_WHO, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const StationSwap STATION_SWAPS[] = {
    DROP(DISPLAY, "Load HD textures"),
    DROP(DISPLAY, "Black frame insertion"), /* no black frame insertion until a fixed 120 Hz is known to work */
    DROP(DISPLAY, "BFI intensity"),
    /* Graphics: SwanStation's renderer and its enhancements; Upscale (CPU) stays */
    DROP(GRAPHICS, "Renderer"),
    DROP(GRAPHICS, "Internal resolution"), /* MAME draws the boards' 3D in software, at their own resolution */
    DROP(GRAPHICS, "Precise geometry (PGXP)"),
    DROP(GRAPHICS, "True colour"),
    DROP(GRAPHICS, "Supersampling"),
    DROP(CONTROLS, "Vibration"), /* no rumble on these cabinets */
    DROP(CONTROLS, "Rumble feel"),
    DROP(CONTROLS, "Controller"),
    SWAP(CONTROLS, "Left stick as D-pad", KONAMI_PADS),
    SWAP(CONTROLS, "Light bar", STATION_LIGHTBAR),
    DROP(CONTROLS, "Players"), /* two players at most on these cabinets */
    SWAP(CONTROLS, "Trigger effects", KONAMI_TRIGGERS), /* On / Off: the light gun's click is the only effect */
    DROP(CONTROLS, "Swap {R2} / {L2} with {Cross} / {Square}"),
    DROP(CONTROLS, "NeGcon in compatible games"),
    DROP(CONTROLS, "Touchpad as a mouse"),
    SWAP(CONTROLS, "Light gun", KONAMI_AIM),
    SWAP(CONTROLS, "Stick response", KONAMI_STEER),
    DROP(CONTROLS, "Touchpad shortcuts"),
    DROP(LIBRARY, "Memory cards"), /* no Saves screen (STATION_NO_SAVES_SCREEN): MAME keeps its own */
    /* the arcade shelf (Supermodel-PS5's): title screens as posters, no discs or cases */
    DROP(LIBRARY, "Disc animation"),
    DROP(LIBRARY, "Disc in tray"),
    DROP(LIBRARY, "Jewel cases"),
    DROP(LIBRARY, "Case size"),
    DROP(LIBRARY, "Box backs"),
    DROP(LIBRARY, "Game logos"), /* (the title screens have the logo) */
    DROP(LIBRARY, "Spines"),
    DROP(LIBRARY, "Cover lighting"),
    DROP(LIBRARY, "Download missing covers"), /* nothing online has these sets' pictures yet: the shares' own only */
    SWAP(LIBRARY, "Look for every missing cover", KONAMI_COVERS_ALL),
    DROP(SYSTEM, "Start BIOS"),
    DROP(SYSTEM, "Region"), /* a new system's emulation rows go in its place: SWAP(SYSTEM, "Region", ...) */
    DROP(SYSTEM, "Fast CD loading"),
    DROP(SYSTEM, "PS1 startup intro"),
    DROP(SYSTEM, "Known game fixes"),
    DROP(SYSTEM, "Rewind"),
    DROP(SYSTEM, "Run-ahead"),
    DROP(SYSTEM, "Ask when a disc is put in"),
    DROP(SYSTEM, "Install to external memory"),
    SWAP(SYSTEM, "Who's playing", KONAMI_PEOPLE),
    SWAP(ABOUT, "Version", KONAMI_VERSION),
    DROP(ABOUT, "BIOS"),
    DROP(ABOUT, "Created by"),
    DROP(ABOUT, "Check for updates"),
    DROP(ABOUT, "Check when " SwanStationPS5_TITLE " starts"),
};

static const StationAdd STATION_ADDS[] = {
    ADD(ABOUT, true, STATION_CREDITS_FIRST),
    ADD(DISPLAY, true, STATION_PICTURE),
    ADD(CONTROLS, false, STATION_GAME_MENU),
    ADD(CONTROLS, false, KONAMI_HELP),
};
