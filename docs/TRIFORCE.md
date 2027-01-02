# TriforceStation: Dolphin's Triforce on the Station framework

`make SYSTEM=triforce` builds TriforceStation (PPSA98664): Dolphin's emulation of the Triforce, the arcade board Sega,
Namco and Nintendo made from the GameCube, on the arcade shelf ChihiroStation and NaomiStation share. `APP_CORE=stub`
builds it with the test core.

**State: 0.1.16. On a console, F-Zero AX (Rev E) plays since 0.1.4, Mario Kart Arcade GP (USA) since 0.1.5 and Mario Kart
Arcade GP 2 (USA) since 0.1.7**, **Virtua Striker 4 Ver.2006 (Japan, Rev D, MAME's set on NFS shares) since 0.1.10**; Virtua Striker 4, Virtua Striker 2002 and Gekitou Pro Yakyuu (MAME's sets) with 0.1.11; both Mario Karts at full speed at 4x resolution (5 ms and 2.5 ms of a frame's 16.7), with short dips as new scenes load. 0.1.1 to 0.1.3 crawled there after its second
picture, about one field a second: a black screen, no sound. As it loads, the game writes 3 MB of the media board's
memory 32 bytes at a time, and Dolphin put each of the 103,551 writes on the disk by itself, which the PS5 is slow at
(10 ms more per write gives the same log on a PC). They are now kept in RAM and saved in the background
(`Common/BufferedFile.h`). What has been checked, on a PC (Linux, Mesa's software Vulkan driver), with
a small test program of our own on a made-up Triforce disc:

- the libretro core loads it, makes its Vulkan device through the host's interface, boots, and hands over right frames;
- the PowerPC recompiler, the GPU's pipelines, the audio DMA and the pacing work;
- a save state brings the game back to where it was, and the game stops cleanly;
- a MAME-style set (a zip with a PIC and a GD-ROM CHD), encrypted with the media board's cipher, opens and boots.

With a real game, on the same PC (0.1.1): **F-Zero AX (Rev E)**, a disc image, from its start-up checks through the
title screen, a coin, the menus and into a race, the machine driven with the trigger; its wheel adjustment kept for the
next start; a state saved in the race and loaded after starting again.

**Mario Kart Arcade GP (USA)**, a disc image, on the same PC (0.1.5): its title and demo races, a coin, the menus,
driving in a race, sound, and a state saved in the menus and loaded after starting again. The game stops at "CAMERA
ERROR" without the cabinet's camera, so it is started with the board's first switch on
(`HW/Triforce/MarioKartGP.cpp`), which skips its device check: no camera, and no card reader either. It then looks for
other cabinets for 60 of its seconds at each start.

**Mario Kart Arcade GP 2 (USA)**, a disc image, on the same PC (0.1.7): its logos and demo, a coin, a new card, the name,
class, character, photo (no picture) and course screens, driving in a race, sound, and a state saved in the race and
loaded after starting again. It stopped at "CAMERA ERROR" as the first game did. Dolphin's codes "Skip Boot Check" and
"Skip Link Check" are applied by themselves (`SkipMarioKartGP2BootCheck` in `HW/Triforce/MarioKartGP.cpp`), so it doesn't
count 60 seconds looking for other cabinets either. They are for the revisions of 2007/02/07 (USA) and 2007/02/06
(Japan, not tried): another gets the board's switch instead, which hasn't been tried with this game, and the log says so.

**Virtua Striker 4 Ver.2006 (Japan, Rev D)**, on the same PC (0.1.10), from Redump's `.cue` and `.bin` files and from a
CHD, with the key in MAME's `vs42006.zip`: a coin, the team selection, a match with the stick, passes and tackles, sound,
and a state saved in the match and loaded. Three things stood in its way at a first start: a warning about the board's
version, until its backup memory has one (written before it starts); its levers to be adjusted, both players' (the app
does it, `levers_moved` in the core); and all the way up on a stick taken as all the way down, which Dolphin's own lever
values allowed. It refuses Dolphin's blank IC card ("Invalid card"), so it runs without cards.

**Virtua Striker 4** has its levers adjusted the same way at its first start since 0.1.12. That is not tried yet, for want
of the game here: a console's log has it at a still screen like the later game's (193 draw calls, 195 there) from 10
seconds in until Start. Virtua Striker 2002 and Gekitou Pro Yakyuu have digital levers, so nothing is done for them.

**F-Zero AX Monster Ride**, on a console (0.1.16) and on the same PC, from MAME's zip: a clean first start, which
adjusts the wheel and pedals, then a coin, the course, the machine and a whole race, until its time ran out, and back to
the title. With the graphics on a thread of their own, its races logged "Unknown Opcode", so it runs on one thread, as
Dolphin has it for the console's F-Zero (`CPUThread`). Its cabin is on a CyCraft, a ride it reaches over the cabinet's
network: it waits for it as it starts ("Searching cycraft") and for the seat belt before each race. A patch of the game
(`Data/Sys/GameSettings/GHAE6E.ini`) answers in its place, always ready, with the belt fastened.

**The Key of Avalon 2.5** (`avalnc25` with `avalns25`), on the same PC (0.1.21), its two boards in one program: the
player's cabinet finds its server, takes a coin and a blank IC card, deals a deck in place of the cards nobody put in, and
plays, with the pointer: the character, the name, the lessons, a card, a move on the board; and, as two programs, the start
of a match against three of the game's own players. No match was played to its end. The other versions with both sets in
MAME (1.0, 1.2, 1.3) start the same way, and play on a console; 2.0 has no server in MAME, and stays off the shelf.

From an NFS server (nfs-ganesha, NFS v3), through the app's own NFS client (0.1.2): F-Zero AX's disc image and the
made-up MAME-style set, in a folder with a space in its name.

The other games, the sound by ear, and everything that is the PS5's own (below) are to be tried on a console.

## The pieces

| Where | What |
|---|---|
| `tools/build-dolphin.sh` | gets Dolphin's release 2612, patches a copy, builds it with its own CMake, isolates its symbols, copies its data: `build/dolphin-ps5/libdolphin.a` |
| `tools/dolphin-ps5-toolchain.cmake` | CMake's toolchain for the PS5 |
| `cores/dolphin/dolphin_libretro.cpp` | the libretro core `src/core/host.c` drives (`dolphin_retro_*`) |
| `cores/dolphin/dolphin-ps5.patch` | every change to Dolphin |
| `cores/dolphin/export-patch.sh` | writes the patch from a checkout holding the changes |
| `src/profiles/triforce.h`, `src/ui/settings_triforce.inc` | the profile and the settings |
| `tools/make-triforce-themes.py` | the pictures behind six of the themes (`src/ui/theme.c`), `systems/triforce/assets/themes` |
| `src/core/triforce_games.c`, `.inc` | the game list (`tools/make-triforce-games.py`, from MAME's driver) |

## The patch to Dolphin

- **Memory** (`Common/MemArenaPS5.cpp`, `MemoryUtil.cpp`): the emulated memory's views are the platform layer's shared
  direct memory (`ps5platform/shm.h`), the recompilers' code its executable memory (`ps5platform/exec.h`).
- **Faults** (`Core/MemTools.cpp`): fastmem's faults from the PS5's signal context, SIGBUS as well as SIGSEGV.
- **Vulkan** (`VideoBackends/Vulkan/VulkanHost.*`): a device made for a host on its instance and GPU; finished frames go
  to a ring of images the host shows, and every submit takes the host's queue lock.
- **Sound** (`AudioCommon`): a "Host" backend, whose mixer the core reads.
- **Controls** (`Core/HW/GCPad`): the pads' state from a function of the host's.
- **The board's saves** (`Common/BufferedFile.h`: the media board's files, the baseboard's backup memory): in RAM, the
  64 KiB blocks that changed written by a thread half a second after the last write, or every 5 seconds.
- **States** (`Core/State`): saved to and loaded from memory. They hold no GPU copies, so after loading one the last
  picture stays until the game draws its next (`VideoCommon/Present.cpp`), where Dolphin would show a fuchsia one.
- **MAME's sets** (`DiscIO/TriforceGDBlob.*`, `Externals/libchdr`): a GD-ROM's CHD decrypted with the key in its PIC.
- **Left out on the PS5**: OpenGL, USB and HID, libcurl, IPC.

## How a game runs

The app asks for a frame each time (`retro_run`). Dolphin's own speed limit is off: its CPU thread stops at the end of
each video field until the next `retro_run`, so the app's clock paces the game, its menu pauses it, and fast forward
asks for more fields. The GPU thread draws meanwhile, and its last finished frame is shown.

The Vulkan device is the screen's until the app closes, so a game starts once in a process: quitting to the shelf and
Reset start the app again (`STATION_RESTART_TO_RESET`), as in ChihiroStation. Save states load without that.

As a game ends, Dolphin's core stops and the board's saves are written; Dolphin's own end (`UICommon::Shutdown`) is left
out, as the process ends with the game. 0.1.10 crashed in it once on a console, leaving Virtua Striker 4 Ver.2006: a block
of memory freed twice as the Wii's settings were written; it hasn't been seen since. The cause isn't known: AddressSanitizer finds nothing in the
same steps on a PC.

## Games

- **Disc images** Dolphin reads, decrypted: `.iso`, `.gcm`, `.rvz`, `.ciso`, `.gcz`, `.wia`. The shelf knows a game by
  the title in its file's name.
- **MAME's GD-ROM sets**: `vs4.zip` (its PIC, the disc's key) with `vs4/gdt-0015a.chd` beside it, or in a `chds` folder
  beside the ROMs folder, or in any other games folder or share (`vs4/` in it). Redump's `.cue` and `.bin` files do in
  the CHD's place; the `.cue` is a game of its own too, with the MAME zip beside it, a folder above or in a games folder.
  When the disc, the zip or the right key is missing, the message says which. A set that can't be loaded doesn't keep the
  next game from starting.
- MAME's **Mario Kart Arcade GP** and **GP 2** sets can't work: they are dumps of the flash memory cartridges those games
  came on, and MAME marks them as bad dumps. The end of the chips (0x3de0000 on) is blank where there should be data, and
  one of the first game's chips is blank altogether. Those games need a disc image.
- MAME's **F-Zero AX Monster Ride** set, `fzeroaxm.zip`, alone: a cartridge's dump, and a whole one. The core puts it
  together in memory as the game starts (`TriforceCartridgeReader` in `DiscIO/TriforceGDBlob.cpp`): the chips
  interleaved in pairs, 16 bytes of checksums after every 512 taken out, the blocks put in the order of `ic9`'s index,
  then the DES with the PIC's key as for a GD-ROM. The loading screen's bar shows how far it is,
  the first time; after that it goes by the last start's time, as for every game (`draw_core_loading` in `src/main.c`,
  kept in the cache folder as `loading-<game>.txt`).

On an NFS share (Settings > System > NFS shares) they are read as in a folder of the console. Dolphin reads the whole
disc into memory as the game starts, so the app doesn't as well: its two settings for that are left out.

`segaboot.gcm` (the board's firmware) in the BIOS folder adds the test menu (Enable Test Menu in the game menu, then
D-pad up); the games start without it.

**F-Zero AX** and its **Monster Ride** say "Motor Initializing." at each start, which is run at full speed. The first
time, they then wait for their wheel and pedals to be adjusted: the app does it since 0.1.16 (`levers_moved` in the
core), since 0.1.20 not before that check is over, however long it takes. It keeps this in its backup memory (`saves/dolphin/Triforce`).

`GameSettings` in the app's `dolphin-sys` holds what Dolphin sets for each Triforce game (F-Zero AX needs FPRF).

## The machines' own checks

F-Zero AX turns its wheel's motor for 45 seconds at each start ("Motor Initializing."), and Mario Kart Arcade GP counts
60 down while it looks for other cabinets. `dolphin_libretro.cpp` (`in_checks`) runs these at full speed, as many fields
in a frame of the app as fit: until F-Zero AX gives its wheel back to the player (command 7,
`HW/Triforce/FZeroAX.cpp`), and until Mario Kart draws more than its checks do. The log says how long they took.

## Short stalls

Seen on a console with 0.5.0 beta 1: full speed, with a field of 90 to 300 ms now and then, long enough for the sound to
break up (The Key of Avalon 2.5 as it loads, Mario Kart Arcade GP 2 in split screen at the start of a race). Two causes
were found by reading the code, and both are gone in beta 2:

- The media board's reads are made on the emulated CPU's thread, and until the whole disc is in memory they wait for its
  file, on a network share for a small piece at a time. A read that would wait is now made on a thread of its own, the
  game going on until its data is there (`AMMediaboard::IsReading`), and the CHD is read 512 KB at a time.
- A state of the graphics chip not seen before is drawn with an ubershader while its own shader is compiled, but when that
  ubershader wasn't compiled for the state either, the picture waited for it, the slowest kind there is. It now waits for
  the small shader instead, the ubershader compiled behind it for the next ones (`GetPipelineForUidMeanwhile`), and the log says so from 8 ms up.

## Linked cabinets in step

With beta 2, Mario Kart Arcade GP 2's split screen still looked and sounded choppy in races, at full speed by the log:
player 2 drew 60 new pictures a second and player 1 about 35. In a race each cabinet sends the other one message a field.
The second keeps the first's in a queue and sends back how many wait there, and when that is two or more, the first skips
fields until it is less (GNLE82, 8009dcd8). The two machines run a field at the same time and get to their sockets at
the same place in it, so whether one saw the other's message of the same field was chance: none in one field, two in the
next, and the first cabinet skipped again. Since beta 3:

- No machine begins a field before all have ended the last (`run_field`), and each gets only what had arrived by then
  (`AMMediaboard::MeasureArrivals`): a message is always there one field after its own, one each field. The Key of
  Avalon's hidden server isn't held to this.
- The link's sockets send at once (TCP_NODELAY).
- The sound of a field is taken once for each, also after one that took long. Before, the mixer repeated or left out
  short pieces after such a field. The log counts them ("the game's sound: too little of it ...").
- The FPS counter's number in brackets is the slower player's own.

On a PC a race now draws a new picture each field for both. Before, the first cabinet drew 52 to 60 in 60 to 67.

## Shaders in a race

Beta 3's log of the same split screen: both players at 60 new pictures a second, and 68 waits of 12 to 35 ms for a
shader, in groups of up to eleven, each holding both players and the sound. Since beta 4:

- In a race of Mario Kart Arcade GP 2 something whose shader isn't ready is left out of the picture until it is, a few
  frames, and the game goes on (`VertexManagerBase::MayLeaveOut`). Elsewhere the picture still waits: a menu may draw
  something once and keep it. The log counts what was left out.
- Dolphin keeps the drawing states a game has used (`Cache/<ID>.uidcache`) and makes their shaders at the next start. Its
  file lost its end, and with that was thrown away as a whole at the next start, when the app was closed without leaving
  the game. Each state is now written at once, and a file with a cut end is used.
- A linked cabinet also reads the other's file and a single player's.
- The app brings a list for the game (`cores/dolphin/pipeline-uids/GNL.uidcache`, 187 states), from runs on a PC that
  saw a few of its courses. A list is these files joined: a longer one from a console is welcome there.

## The wheel's motor and the rumble

The driving games send what they want of the wheel's motor over the board's serial port. The patch keeps the last request
(`HW/Triforce/WheelForce.h`), and `force_frame` in `dolphin_libretro.cpp` gives it to the G29 (`plat_wheel_force`) and the
controller each frame. What they send, recorded in races on a PC:

- **F-Zero AX** (`FZeroAX.cpp`): command 4, a force around 0x80, one for each picture it draws; below 0x80 is to the
  right, as its motor check at the start shows. It is always against the turn, 0x33 either way at most in the races
  tried (64 is taken as the motor's full force), and drops at once as the machine hits a wall. Command 0 turns the motor
  on and off. There is no message for a hit, so the controller rumbles on such a drop (12 or more), unless the stick or
  the wheel moved just before. The motor's check at the start isn't passed on.
- **Mario Kart Arcade GP and GP 2** (`MarioKartGP.cpp`): a spring (0 to 127), a friction (0 to 127) and a push (-127 to
  127), each field. In races they ask for 40 and 30. The push is +-88 for two fields at a hit, and goes between -127 and
  127 every two fields on GP 2's rough ground. The controller rumbles with the push, faded out over some 12 frames.

Not known: which way the Mario Karts' push goes (taken as positive to the right; Reverse wheel force turns it round), and
how all of it feels on a wheel. F-Zero AX Monster Ride has the same wheel board and hasn't been recorded.

On a split screen only the first cabinet has them.

## Split screen: two linked cabinets

Mario Kart Arcade GP 2 (USA) for two players on one console (Settings > Controls > Split screen, the shared setting of `docs/STATION.md`; on Auto at first: two when two controllers
are on as the game starts): each
half of the screen is a whole cabinet, and the game's own link carries the race between them.

Dolphin can only run one machine in a process, its state being global. `tools/build-dolphin.sh` therefore puts its object
into the archive twice, as `dolphin_retro_*` and `dolphin2_retro_*`, each with every variable of its own. The app talks to
the first copy, which runs the second (`cores/dolphin/linked_machine.h`): both run their field at the same time, the
second draws on the first's Vulkan device, the first joins the two pictures side by side and mixes the sound, and hands
the second the faults of its memory (a process has one signal handler).

The cabinets find each other as on a PC: the media board's sockets, with Dolphin's default addresses for four seats
(`TriforceIPRedirections`). `LinkMarioKartGP2` in `HW/Triforce/MarioKartGP.cpp` gives each its number (PCB ID) where the
game reads it, and ends the search for other cabinets when both are there rather than all four. It knows the revision of
2007/02/07 only.

The sockets take their port even while a run just left still holds it (`SO_REUSEADDR` in `NetDIMMBind`): before 0.1.19 a
game started again within a minute didn't link.

Each cabinet has its own backup memory and cards: `saves/dolphin-player1`, `saves/dolphin-player2`, apart from the one
player's `saves/dolphin`. Save states are off while linked. Auto resolution is a step lower. The log's account every 5
seconds has a line for each player with how long a field took its emulated CPU's thread.

On a PC (4 processor cores, the Vulkan driver a software one): both cabinets find each other, take a coin each, choose
class, characters and a course together, race on one track until the time is up, and go through the results to
"Continue?". Not tried on a console yet.

## The Key of Avalon: a cabinet and its server

A player's cabinet (a set `avalnc...`, `avalonc...`) does nothing without the server of its version (`avalns...`,
`avalons...`), which in an arcade ran the big screen for up to four of them. The player starts the client's set;
`triforce_server` (`src/core/triforce_games.c`) finds the server's zip beside it or in a games folder, and the second copy
of Dolphin runs it hidden: at 1x, unseen, unheard, its pads at rest, its board's saves in `saves/dolphin-server`. The
server shows only its demo while one player plays the game's own opponents. Each reads its whole disc into memory, 772 MB.

The server's set, picked in the game's version menu, runs the server alone with its demo on the screen, for a look or a
title picture (the title comes after about four minutes of the demo in 2.5). The menu's first choice stays the client's.

Its text comes from sheets of letters (288x288) that the game rewrites in place, one letter at a time. Dolphin's usual 128
samples of a texture miss such a change and keep the old letter: 1.3 showed "I0SERT NORE COI0(S)" on a console, and "CREDIT(S) N" for 5 on a PC. All of a
texture is looked at in this game since 0.5.0 beta 2. On a PC, 2.5 had eight such sheets in its first minute.

On a console (0.1.21, The Wizard Master) the player's cabinet took 1.4 ms a field and the server 3.5 to 26, and the app
waited for both, down to 35 fps. The console had refused the server's fastmem mappings, `0x980000000`: a range can be
reserved from about `0x880000000` up, but nothing maps in it. Alone, with fastmem, the same server took 1 to 2.4 ms. Since
0.1.22 a range is tried before it is taken, and the next is asked for past the app's heap (`MemArenaPS5.cpp`); and the
player's cabinet no longer waits for the server (`run_field`). On a PC with the server's fastmem off, the server took 26 ms
a field and the player's cabinet stayed at 60 fps. On a console, 0.5.0 beta 1 (2.5): both at 2 to 3 ms, 60 fps.

0.1.21 crashed once as a game was left, after the menu's Screenshot had kept a picture for the shelf: SDL's audio queue was
being freed, and the freed block before it had had -1 written at its byte 8. What wrote it isn't known: the core alone on a
PC, every freed block checked, writes to none. The app starts again after each game, so it no longer opens its own sound
first (`app_stop_game`), and a crash report has its stack again (`ps5_crash.c`).

The touchscreen (`HW/Triforce/Touchscreen.cpp`) gets the pointer the core moves with the left stick and the D-pad
(`touch`). Start isn't passed on: on this board it is a "Debug On" switch.

## A game that stands still

`dolphin_libretro.cpp` watches the fields. The log gets an account every 5 seconds (fields, frames, draw calls, the
sound's peak, the game's CPU, faults). After 4 seconds without a field, and twice more, it gets where Dolphin's CPU and
GPU threads are: their registers and the code addresses on their stacks, told from `dolphin_retro_run`
(`llvm-nm build/llvm-pie.elf`, of the same build, names them). After 12 seconds the file `saves/dolphin/stood-still` is
written: with it, this same build starts games with Dolphin's CPU and GPU on one thread, slower, but with no waits
between the two. Another build tries both threads again; so does taking the file away.

## To try on the console

1. It starts, and the shelf opens with a game on it.
2. A game boots to a picture (`logs/` says "the game's first picture"). A crash before that is likely the memory or the
   fault handling above.
3. Speed at each Internal resolution, and stutter as shaders are made (they are made in the background, drawn by
   Dolphin's ubershaders meanwhile).
4. Each game's controls, its Buttons page, coins, and the wheel in the driving games.
5. Save states, Reset, Quit to shelf, and a second game after the first.
