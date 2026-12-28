/*
 * SystemStation - Settings' rows (ChihiroStation's, the arcade shelf's: Supermodel-PS5's way), included by settings_screen.c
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

static const Row SYSTEM246_PADS[] = {
    {NULL, "Left stick as D-pad", "The left stick moves the D-pad too.",
     K_TOGGLE, APPLY_NOW, SP_NONE, false, INT_FIELD(stick_dpad), STATION_STICK, 2, 0, STATION_STICK_ORDER},
};

static const char *const SYSTEM246_GUN[] = {"Automatic", "Off"};

/* the light gun and touchscreen cabinets (controls_gun_for), with the crosshair the app draws where each player aims */
static const Row SYSTEM246_AIM[] = {
    {NULL, "Light gun", "Light gun games (Time Crisis 3 and 4, Vampire Night, Cobra): point the controller at the screen to aim (motion sensor), {R2} fires, {L2} or {Cross} is the pedal, {Square} shoots off the screen to reload, {L3} re-centres. In Vampire Night {L2} reloads too, and player 2 aims with the second controller. Off: the left stick aims.",
     K_CHOICE, APPLY_NOW, SP_NONE, false, INT_FIELD(lightgun), SYSTEM246_GUN, 2, 0, NULL},
    {NULL, "Touchpad for touchscreen games", "The touchscreen games (Dragon Chronicle, THE IDOLM@STER, Druaga Online...): touch the {Touchpad} where you want to touch the screen. Pressing the {Touchpad} down still puts in a coin. Off: point the controller at the screen, and {R2} touches.",
     K_TOGGLE, APPLY_NOW, SP_NONE, false, BOOL_FIELD(touchpad_aim), OFF_ON, 2, 0, NULL},
    STATION_CROSSHAIR_ROWS,
};

static const char *const SYSTEM246_TRIGGER_FEELS[] = {"Off", "On"};
static const Row SYSTEM246_TRIGGERS[] = {
    {NULL, "Adaptive triggers", "The DualSense's adaptive triggers. On: in the light gun games {R2} resists, then gives way, like a gun's trigger, and in the driving games {L2} and {R2} firm up like a brake and a gas pedal. Off: the triggers always move freely.",
     K_TOGGLE, APPLY_NOW, SP_NONE, false, INT_FIELD(trigger_effects), SYSTEM246_TRIGGER_FEELS, 2, 0, NULL},
};

static const char *const SYSTEM246_HELP_TIMES[] = {"Off", "3 seconds", "5 seconds", "10 seconds", "15 seconds"};

static const char *const SYSTEM246_RES_NAMES[] = {"Auto (by screen)", "Native (640x448)", "2x (1280x896)", "3x (1920x1344)", "4x (2560x1792)", "5x (3200x2240)", "6x (3840x2688)", "7x (4480x3136)", "8x (5120x3584)"};

static const Row SYSTEM246_RES[] = {
    {NULL, "Internal resolution", "How sharply PCSX2X6 draws the game's 3D on the GPU: the board's own 640x448, or up to 8 times that. Auto picks by the screen: 5x on 4K, 4x on 1440p, 3x on 1080p. Higher takes more of the GPU: if a game slows down, step it down. Each game keeps its own.",
     K_CHOICE, APPLY_NOW, SP_NONE, false, INT_FIELD(system246_res), SYSTEM246_RES_NAMES, 9, 0, NULL},
};

static const Row SYSTEM246_HELP[] = {
    {NULL, "Help when a game starts", "The buttons, shown at the bottom left as each game starts: the game menu's combination, the {Touchpad} for a coin, {Options} for Start, and with Enable Test Menu on in the game menu {Up} for Test and {Down} for Service. The sticks never press Test, Service or a coin. How long it stays, or Off.",
     K_CHOICE, APPLY_NOW, SP_NONE, true, INT_FIELD(game_help), SYSTEM246_HELP_TIMES, 5, 0, NULL},
};

static const Row SYSTEM246_COVERS_ALL[] = {
    {NULL, "Look for missing covers", "Goes through the whole library now, in the background, looking again for each game's title screen on the console and your NFS shares (Skraper's screenshottitle beside the sets, or its screenshot when there's none). Another picture (a flyer, a logo) can be picked by hand: on the shelf, Details, then {Square}.", K_ACTION,
     APPLY_NOW, SP_COVERS_ALL, true, NO_FIELD, NULL, 0, 0, NULL},
    {NULL, "Export pictures", "Puts every game's pictures kept on the console in one zip in " SwanStationPS5_DATA_ROOT ": the title screens and the shelf's pictures you picked (media/screenshottitle), gameplay pictures (media/screenshot), cabinets (media/support), named as the shelf finds them. Unzip it into the folder that holds your sets, on your NFS share or another console, and the shelf there shows them.", K_ACTION,
     APPLY_NOW, SP_EXPORT_ART, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const Row SYSTEM246_VERSION[] = {
    {SwanStationPS5_TITLE, "Version", SwanStationPS5_TITLE "-PS5 by JJBurtenshaw: Namco System 246 and 256 arcade games, played by " STATION_CORE_NAME " on the Station interface. In development.",
     K_INFO, APPLY_NOW, SP_VERSION, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const Row SYSTEM246_BIOS[] = {
    {NULL, "BIOS", SwanStationPS5_TITLE " never includes a BIOS: every game needs a dump of an arcade board's (COH-H), under any name. A home PS2's won't do.",
     K_INFO, APPLY_NOW, SP_BIOS, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const Row SYSTEM246_PEOPLE[] = {
    {"People", "Who's playing", "Profiles: each person keeps their own saves, save states, settings, play time and favourites. Games and covers are shared.",
     K_ACTION, APPLY_NOW, SP_WHO, true, NO_FIELD, NULL, 0, 0, NULL},
};

static const StationSwap STATION_SWAPS[] = {
    DROP(DISPLAY, "Load HD textures"),
    DROP(DISPLAY, "Upscale filter"), /* (Upscale's, below) */
    DROP(DISPLAY, "Black frame insertion"), /* no black frame insertion until a fixed 120 Hz is known to work */
    DROP(DISPLAY, "BFI intensity"),
    /* Graphics: Renderer stays (the GPU, or PCSX2X6's software renderer). Upscale only ever touched the software
     * renderer's picture: Internal resolution is the sharpness control */
    SWAP(GRAPHICS, "Internal resolution", SYSTEM246_RES),
    DROP(GRAPHICS, "Precise geometry (PGXP)"),
    DROP(GRAPHICS, "True colour"),
    DROP(GRAPHICS, "Supersampling"),
    DROP(GRAPHICS, "Upscale"),
    /* Controls: Vibration and Rumble feel stay (the racers' motor boards and wheels shake the controller) */
    DROP(CONTROLS, "Controller"),
    SWAP(CONTROLS, "Left stick as D-pad", SYSTEM246_PADS),
    SWAP(CONTROLS, "Light bar", STATION_LIGHTBAR),
    DROP(CONTROLS, "Players"), /* two players at most on a cabinet */
    SWAP(CONTROLS, "Trigger effects", SYSTEM246_TRIGGERS), /* On / Off, as NaomiStation's */
    DROP(CONTROLS, "Swap {R2} / {L2} with {Cross} / {Square}"),
    DROP(CONTROLS, "NeGcon in compatible games"),
    DROP(CONTROLS, "Touchpad as a mouse"),
    SWAP(CONTROLS, "Light gun", SYSTEM246_AIM),
    DROP(CONTROLS, "Stick response"),
    DROP(CONTROLS, "Touchpad shortcuts"),
    DROP(LIBRARY, "Memory cards"), /* no Saves screen (STATION_NO_SAVES_SCREEN): the board's memory is PCSX2X6's to keep */
    /* the arcade shelf (Supermodel-PS5's): title screens as posters, no discs or cases */
    DROP(LIBRARY, "Disc animation"),
    DROP(LIBRARY, "Disc in tray"),
    DROP(LIBRARY, "Jewel cases"),
    DROP(LIBRARY, "Case size"),
    DROP(LIBRARY, "Box backs"),
    DROP(LIBRARY, "Game logos"), /* (the title screens have the logo) */
    DROP(LIBRARY, "Spines"),
    DROP(LIBRARY, "Cover lighting"),
    DROP(LIBRARY, "Download missing covers"), /* nothing online has these games' pictures by their dongles' names: the shares' own only */
    SWAP(LIBRARY, "Look for every missing cover", SYSTEM246_COVERS_ALL),
    DROP(SYSTEM, "Start BIOS"),
    DROP(SYSTEM, "Region"), /* a new system's emulation rows go in its place: SWAP(SYSTEM, "Region", ...) */
    DROP(SYSTEM, "Fast CD loading"),
    DROP(SYSTEM, "PS1 startup intro"),
    DROP(SYSTEM, "Known game fixes"),
    DROP(SYSTEM, "Rewind"),
    DROP(SYSTEM, "Auto-save"), /* a state takes a second or so to write, the game standing still: the menu's are by hand */
    DROP(SYSTEM, "Run-ahead"),
    DROP(SYSTEM, "Ask when a disc is put in"),
    DROP(SYSTEM, "Install to external memory"),
    SWAP(SYSTEM, "Who's playing", SYSTEM246_PEOPLE),
    SWAP(ABOUT, "Version", SYSTEM246_VERSION),
    SWAP(ABOUT, "BIOS", SYSTEM246_BIOS),
    DROP(ABOUT, "Created by"),
    DROP(ABOUT, "Check for updates"),
    DROP(ABOUT, "Check when " SwanStationPS5_TITLE " starts"),
};

static const StationAdd STATION_ADDS[] = {
    ADD(ABOUT, true, STATION_CREDITS_FIRST),
    ADD(DISPLAY, true, STATION_PICTURE),
    ADD(CONTROLS, false, STATION_GAME_MENU),
    ADD(CONTROLS, false, SYSTEM246_HELP),
};
