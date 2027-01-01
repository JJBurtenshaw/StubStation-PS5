# Namco System 246 and 256 in SystemStation: PCSX2X6 on the PS5

SystemStation is to run Namco System 246, System 256 and Super System 256 games with
[PCSX2X6](https://github.com/PS2Homebrew-arcade/pcsx2x6), a fork of PCSX2 that adds the arcade boards' own parts
(`pcsx2/DEV9/AC*`: the JVS I/O board, the disc and hard disk, the 128 MB of extra memory, the security dongle). It goes in
as a libretro core of ChihiroStation's kind (`cores/xbased`): its own threads, the host's Vulkan device, the app started
again after each game. The PS5's side of PCSX2 (its memory map, fault handler, code memory, shader compiler) comes from
[PS5SX2](https://github.com/Swordpdf/PS5SX2), which runs PCSX2 on the console. All three are GPL-3.0.

## The steps

1. **The probe** (in; run only when asked for): everything PCSX2X6 asks of the console's memory, held at once and at its sizes
   (`cores/pcsx2x6/probe/pcsx2x6_probe.c`).
2. **The app** (in): `make SYSTEM=system246` (`APP_CORE=stub` for the test core).
3. **The core** (in): `tools/build-pcsx2x6.sh`, a PC build and one archive for the PS5, as `tools/build-xbased.sh` makes.
4. **A first boot** with the software renderer, Tekken 4 (NM00004): memory, dongle, disc and recompilers before the GPU.
5. **Vulkan**, through the host's device.
6. **System 256** (Tekken 5) and **Super System 256** (Time Crisis 4): faster EE clocks.
7. **The cabinets' controls**: light guns, wheel, drums, twin sticks, touchscreen.
8. **The rest of the library**, card readers, save states, a release.

## Step 1: the probe

PS5SX2 cuts the EE's memory to a PS2's 32 MB. A System 246 has 128 MB, and that is what the probe tests with:

| What | How much |
|---|---|
| The data block: the EE's, IOP's and VUs' memory and the vtlb's tables, direct memory | 176 MB |
| The recompilers' code, direct memory made executable | 112 MB |
| The fastmem area, addresses reserved above the GPU's window | 4 GB |
| The EE's memory mapped into it, a 16 KiB page at a time, at five addresses | 40960 mappings |

Then the faults: a write from generated code to an address with nothing mapped, which the handler patches to its slow path
(on two threads); a write to a page made read-only because its code is compiled; and what one costs.

SystemStation runs it when asked to, as an app's memory isn't a payload's: with an empty file named `run-pcsx2x6-probe` in
`/data/SystemStation/`, at its next start. The report is `/data/SystemStation/pcsx2x6-probe-app.log`. As a payload:

```bash
bash tools/build-pcsx2x6-probe.sh && nc -q 1 <PS5 IP> 9021 < dist/pcsx2x6-probe.elf
```

On a PC (Linux, `clang -std=gnu11 -O2 cores/pcsx2x6/probe/pcsx2x6_probe.c -lpthread`) it passes its 9 checks.

It hasn't been run on a PS5: most of what it asks is known from ChihiroStation (`docs/CHIHIRO.md`), which runs there: a
4 GB reservation above the GPU's window, 128 MB of direct memory seen at several addresses in 16 KiB pages, direct memory
made executable by `sceKernelMprotect`, and where the fault's registers are. The rest, whether the console takes 40960
mappings (PS5SX2 makes a quarter of them) and how long they take, the first boot answered (step 3). With a part of them
refused Tekken 4 stays black (tried on a PC), so the core makes them all once before each game (`vtlb_TryFastmem`) and runs
without fastmem when one is refused; the app's log has the answer and the time.

## Step 2: the app

- `src/profiles/system246.h`: ChihiroStation's arcade shelf, a coin on the touchpad, Test and Service on the D-pad.
- `src/core/system246_games.c` and `.inc`: the 54 games PCSX2X6 knows (`tools/make-system246-games.py`, from its
  `GameIndex.yaml` and MAME's `namcops2.cpp`). A game is its dongle's dump, `.ps2` or `.bin`, gzipped or not, its name starting with
  its NM number; its disc, starting with the same number, is found beside it by the core (step 3) and isn't on the shelf. A game's
  dongles are its versions.
- Left off the shelf from 0.3.12 (Settings > Library > Hide games that need a link; `needs_link`): Dragon Chronicle and its
  Online, Druaga Online (MAME's list: satellites of a server) and THE IDOLM@STER (stations and a tower). PCSX2X6's
  [tracker](https://github.com/PS2Homebrew-arcade/pcsx2x6/issues/9) has them at the attract film at best. The other games that
  link are playable there, and stay.
- The BIOS: any file in the BIOS folder whose ROMVER is an arcade board's (`T`, `Z`), as PCSX2X6 looks for. Dumps of 2 MB
  (a System 246C's) are found too: PCSX2X6 refuses a BIOS under 4 MB, and the core's patch lets it through.
- No title screens are downloaded: MAME doesn't run these games, so ArcadeDB has none. Pictures come from the NFS shares
  and the console.

## Step 3: the core

`cores/pcsx2x6/`, built by `tools/build-pcsx2x6.sh`: `ps5` makes `build/pcsx2x6-ps5/libpcsx2x6.a` (what `make` runs), `pc` a
`pcsx2x6_libretro.so` for Linux, inside PCSX2X6's own CMake project.

- `pcsx2x6_libretro.cpp`: the core. PCSX2X6 runs on its own threads and is held at each vertical blank until `retro_run`
  asks for the next frame. It writes the `.acgame` file PCSX2X6 starts from, copies the dongle to the save folder (the
  board writes to it) and finds the disc or hard disk image beside it (`MediaFinder.h`).
- `GSDeviceMemory.cpp`: the software renderer's output, merged and deinterlaced on the CPU, for Settings
  > Graphics > Renderer: CPU. The GPU's is Vulkan (step 5, below).
- `patches/0001`: the build's hooks, the memory device, the sound, a 2 MB BIOS. `patches/0002`: arcade discs read from a
  `.gz`, through PCSX2's own index of it, kept in `<saves>/pcsx2x6/gzindex/`.
- The boot loader is [Proverb](https://github.com/PS2Homebrew-arcade/proverb) (AFL-3.0), the open one PCSX2X6's own setup
  uses, one build for each game: `boot/<number>/boot.elf` in the core's assets.

For the PS5 (`compat/`, `patches/0003`):

- Memory (`pcsx2x6_ps5_hostsys.cpp`): PCSX2's Linux layout kept, one reserved range with the machine's memory and then the
  recompilers' code, both direct memory, at 12 GB. Generated code reaches its data with 32-bit displacements, and the app's
  own variables by their absolute addresses, which are under 2 GB. An address out of reach of both stops the emulator with a
  message (`common/emitter`, in release builds too) rather than being cut short.
- The code areas are 112 MB in all, for PCSX2's 305 MB, and pages are 16 KiB.
- A `std::thread` gets a 4 MB stack (`--wrap=pthread_create` as the archive is made).
- What needs a desktop (cubeb, SDL, curl, libpcap, a disc drive) answers that it has nothing (`pcsx2x6_ps5_absent.cpp`).
- One game for each run of the app: it starts again after a game, as ChihiroStation does.

The first boot on a PS5 (0.2.0, Tekken 4) found the BIOS, the dongle and the zipped disc, made all 40960 of fastmem's
mappings in 205 ms, and crashed as the board's memory was set up: PCSX2X6 maps ROM1 past the end of a table, over other
variables on a PC and over no memory at all on the PS5. 0.2.1 leaves that mapping out
(`patches/0003`), with a read past another table found by building with `-fsanitize=bounds`; Tekken 4 then ran into a fight
with that and, before, with `-fsanitize=address`, and neither reported more.

The second (0.2.1) got as far as the board's first vertical blank, on recompiled code, and crashed: PCSX2 polls its SDL
controller source there without checking that there is one, and the PS5's core has none. 0.2.2 checks. A PC build of the
PS5's own file list, flags and `compat` parts (its `sceKernel` calls over `memfd_create` and `mmap`) crashed at the same
place without the check, and with it played Tekken 4 for 9000 frames with `-fsanitize=null,bounds` reporting nothing: try
a change there before a console, the usual PC build has parts the PS5's hasn't. From 0.2.2 a crash report has the calls
that led to it (they were never found before: an app is loaded at 4 MiB, and the search began below zero), the part of
the emulator's memory involved and where the board's processors were, and the log says where they are every 5 seconds
until the first picture.

While a zipped disc is read to index it (22 s for Tekken 4's on the PS5, once) the app shows how much is read, and a moving
bar until the game's first picture (`retro_system246_loading`).

0.2.2 boots Tekken 4 on the PS5 and plays its intro video. Start and the attack buttons don't skip that video, on a PC either: a coin
does (the touchpad), then Start.

Reset (the game menu) ends PCSX2's machine and starts it again in the same run (0.2.3): `VMManager::Reset` left parts of
the board as they were, and Tekken 4 stopped the emulator on a VIF1 FIFO assertion soon after it.

The hotel stage's ceiling (its layered lamp's jagged edges) looks the same on a PC with the VUs' full clamping, the VUs
or the EE's FPU rounding to nearest, the EE's full FPU mode, and the VU interpreters. The software renderer draws at the
board's 640x448, with its dithering, and single dark pixels show where polygons meet.

## Step 5: Vulkan

PCSX2's own Vulkan renderer, on the app's instance, card and queue (0.3.0). `VulkanHost.cpp` and `patches/0004`:

- The core makes the device through libretro's negotiation (`GSDeviceVK::CreateHostDevice`), with what PCSX2 wants and the
  screen's swapchain; the screen moves onto it and keeps it. PCSX2's renderer opens and closes on that device (a Reset
  does both). Every submit and wait holds the app's queue lock: PCSX2's come from its GS thread.
- A finished frame is drawn, at the resolution it was drawn in, to one of five images the core keeps, and `retro_run`
  hands over the newest. The app scales it and has its own filters.
- PCSX2 compiles its GLSL as the game runs: glslang is linked in, behind PS5SX2's shaderc interface
  (`compat/pcsx2x6_shaderc.cpp`). Shaders are kept in `<saves>/pcsx2x6/cache/`.
- No second queue for PCSX2's spinning, nor its clock calibrations, each a submission on the PS5's driver (as PS5SX2).
- Settings > Graphics > Internal resolution: 640x448 times 1 to 8, changed as the game runs. Auto is 5 on 4K, 4 on 1440p, 3
  on 1080p.

Against the software renderer, from the same saved states in nine of Tekken 4's fights (a PC, Mesa's lavapipe), two floors
were wrong. The airport's was black: with framebuffer fetch PCSX2 made render passes without the input its shaders read (fixed
in `patches/0004`). The beach's was too light: blending accuracy is High in this core, and Basic, PCSX2's own, isn't enough.
The validation layers report nothing through a boot, a Reset and a change of resolution.

The log says what each frame over 25 ms spent its time on (`FrameCosts.h`), up to a hundred a game. On a PC those are the
VUs' programs recompiled as a fight starts (about 900 blocks, 20 ms, several times over), GPU pipelines made when an effect is first
seen, and a few waits of 25 to 30 ms for the zipped disc during the intro video, none in a fight.

On the PS5 (0.3.0) Tekken 4 ran at full speed but for stutters as a fight starts, of two kinds, both dealt with in 0.3.1:

- Recompiling took 70 to 110 ms a frame, whatever the number of blocks: PCSX2 lists a block's whole code in its log when COP2
  code may read an old flag, and each line, flushed to the file, takes the console 0.7 ms. The core leaves the listing out.
- A GPU pipeline takes about 10 ms, and up to 12 were made in a frame. The core keeps a list of those each game used
  (`PipelineList.h`, `<saves>/pcsx2x6/cache/pipelines-NM00004.bin`) and makes them on six threads as the game loads; the app comes
  with Tekken 4's (`cores/pcsx2x6/lists/`: 437, from nine fights, the attract film and a game on a PC, with PCSX2's
  DisableFramebufferFetch on, as the PS5's driver has none). The list and the driver's cache are saved three seconds after the
  last new pipeline, not only as the game closes.
  A console's own file has the same format, so it can become a game's list as it is, or add to one: since 0.3.11 the lists hold
  what the PS5 saved in Tekken 5, Wangan Midnight R (266), Smash Court Pro Tournament (20, a short game only), Time Crisis 3,
  Fate and Ridge Racer V.

A game's folder may hold several of its dongles and discs: a dongle takes the disc of its version and set by their names
(`FindMedia`: a TE51 Ver.B4 dongle the TE51 DVD0B).

## Step 6: System 256

Tekken 5 (NM00019) boots and plays on the PS5 (0.3.0), at full speed. 0.3.2 deals with what its log showed:

- The sound: PCSX2X6 clocks these boards' SPU2 to 64000 samples a second (72000 on a Super System 256), and the app
  plays 48000, so it threw a quarter of the sound away in pieces. The core converts it (`Resampler.h`).
- One frame took about 9 seconds as the game started, and the log didn't say why. The likely cause is the board's flash
  memory file, filled 2 KB at a time to 138 MB in one go at a game's first start: it is now written 4 MB at a time, and the
  log of a long frame says how long the flash file took. On the PS5 with 0.3.4 the sound is right and those writes take
  about half a second in all.

Super System 256 (Time Crisis 4) hasn't been tried.

## Step 7: the cabinets' controls

From PCSX2X6's own tables for each game (`ACJV.cpp`), applied once a frame (`ApplyControls`, `pcsx2x6_libretro.cpp`):

| Cabinet | On the controller |
|---|---|
| Light guns | Tilt to aim (`controls_gun_for`), R2 fires, L2 or Cross is the pedal, Square shoots below the screen, L3 re-centres. Vampire Night has two guns and no pedal: L2 reloads |
| Touchscreen | A finger on the touchpad, or tilt and R2 (Settings > Controls) |
| Taiko | Down, Right, Square, Cross: the drum's face. Up, Left, Triangle, Circle and the shoulders: its rim |
| Wheel | The left stick; R2 and L2 are pedals, by how far they are pressed; R1 and L1 change gear, Triangle the view |
| Twin sticks | The sticks, L2 and R2, L1 and R1 |

The D-pad is the lever in the other games. The left stick is too only with Settings > Controls > Left stick as D-pad, off by
default from 0.3.28 (`left_stick_dpad`: every older settings file says `stick_dpad=0`, on, whether or not it was chosen, so
that line isn't read). Before, the core added the stick by itself and Off did nothing.

In the test menu the D-pad moves; Circle (light guns) or Square (the rest) is the Enter switch.

No game of the first three kinds was at hand. On a PC the I/O board was asked, as a game asks it, for its switches, analog
channels and gun positions while a test frontend aimed and pressed: Time Crisis 3 and 4, Vampire Night, Cobra, a Taiko, THE
IDOLM@STER and Battle Gear 3 each got the values PCSX2X6's code says the game expects. The games themselves are untested.

## A folder of the whole set

A user's list of 90-odd dongles and their images (0.3.3) showed what 0.3.2 couldn't start:

- Hard disk games (16 of the 50-odd): only `.chd`, `.iso` and `.iso.gz` were looked for. `.img` and `.img.gz` are too now. What a
  game writes goes to `<saves>/pcsx2x6/<number>/<image's name>.writes` (`HddWrites` in `patches/0004`), so the image is never
  changed; before, writes to a `.gz` or a CHD were dropped and an unzipped image was written to. Checked with a made-up 6 GB
  disk, plain and zipped, and on a PC with Fate/unlimited codes (NM00048), an 80 GB disk in a 311 MB `.img.gz`: it boots (about
  35 seconds of "BOOT 03"), and plays into a fight. It writes 2 sectors at its first boot, and reads them back at the next.
  Its index took 48 s and is 40 MB.
- The index of a mostly empty disk: a point of 32 KB for every 4 MB would be 640 MB for 80 GB. A point is now also at least
  64 KB of the zipped file after the last.
- The disc for a dongle where there are several (`MediaFinder.h`): Tekken 5.1's TE53 takes TE52's DVD, a Station's dongle never
  a Tower's disc, and a "[Firmware Updater]" CD is never the game's. For a Ver.A dongle the newest disc is taken (MAME pairs
  Soul Calibur II, Soul Calibur III and Tekken 5 DR so), for another the disc of its letter.
- Technic Beat's dongle says NM00003, Vampire Night's number: PCSX2X6 calls it NM10003, and so does the app.
- NM00051 (Taiko 12) was missing from the game list.

**CDs.** Smash Court (NM00006), Wangan Midnight R (NM00005) and Vampire Night (NM00003), from the same set, are damaged alike:
each 2048-byte sector is a Mode 2 one's 8-byte subheader and the first 2040 bytes of its data. The last 8 are nowhere in the
file. With zeros for them Vampire Night gets to its notice and then crashes. Its `.chd` or a raw dump is needed.
From 0.3.10 the core knows these dumps as a game is started (`IsDamaged`): it takes another image beside the dongle if there is
one, and says so if not. A game that can't start for another reason, or crashes, goes back to the shelf, where the reason is shown
(`load-error`): before, it was only in the log, and the screen stayed black.
From 0.3.12 a game whose image is missing or damaged is played from MAME's CHD (`MameDiscs.h`, from `namcops2.cpp`):
`<set>/<name>.chd`, or the CHD by itself, beside the dongle, in any folder the shelf's games come from (`mame/chds` as an NFS
share) or in its `chds` folder. A good image beside the dongle still goes first. Tried on a PC with Ridge Racer V's dongle and a
damaged image. MAME's only Bloody Roar 3 (NM00002) is a bootleg's disc (`bldyr3b`); the game runs on the PS5 with 0.3.12, most likely from it (no log).
From 0.3.13 a clone's CHD is found in its parent's folder too, as merged collections keep them (`netchu02c/npy1cd0b.chd`): 0.3.12
missed it, gave Netchuu! Pro Baseball 2002's (NM00009) Ver.B dongle the Ver.C disc, and the game froze at its setup, reading sector
152300 of a disc of 94857. That game now takes its own version's disc only (`OwnDiscOnly`).

Ridge Racer V's (NM00001) as `.cue` and `.bin`, named by its title, is whole: all 126,311 sectors' checksums are right. From
0.3.4 a disc named by the title in PCSX2X6's list is found too (a CD's before one named by number), and a `.cue` leads to its
`.bin`.

**Ridge Racer V** on a PC with both dongles, Ver.A and Ver.B: self test, title, attract film, and with Ver.A a race. It wants two
coins. Steering, gas, brake (by how far they are pressed), gears and view work; the wheel or R1 picks manual on the
transmission screen, and Start or Square confirms. A state loaded into a game just started stopped at "MOTOR ERROR 20", as
PCSX2X6's states leave out the arcade boards' registers; from 0.3.4 they are in the state, and older states still load.

On the PS5 (0.3.4) it plays at full speed, and showed two faults, dealt with in 0.3.5:

- Signs changed brightness from frame to frame, and cars had specks. One pass lays a reflection of the sky over them, with
  texture coordinates thousands of texels out of range where a surface has none to show; a flat sign got one texel picked at
  random. PCSX2's `rewriteLargeSTCoords` (its GameDB has it for the PS2's game), newer than PCSX2X6's PCSX2, is brought over.
  Seen to cure the cars on a PC; the signs of the user's video weren't reached there.
- One frame of about 170 ms, in Tekken 5 too: glslang sets itself up for the first shader that isn't in the cache. The core now
  has it compile a small one as the game loads. The app also comes with this game's list of pipelines (790).

## Fate/unlimited codes and Time Crisis 3

Both boot and play on the PS5. Fate/unlimited codes' (NM00048) sound was choppy on its first run. On a PC the sound has no gap
in the attract film or in fights, so the likely cause is GPU pipelines made during play: 0.3.6 comes with its list
(`cores/pcsx2x6/lists/`: 153, from the attract film and fights with six picks at the character select).

Time Crisis 3 (NM00012), with its files on a PC:

- The shots landed far off. The game works out where they land from five raw gun positions in its settings, and until it is
  calibrated it has a real cabinet's, for a camera beside the screen. 0.3.7 puts ours in their place (`GunCalibration.h`): in the
  game's table, its settings and the board's saved memory. A shot at each of five places then lands on it. Values someone has
  calibrated in the test menu stay.
- The black screen after the intro wasn't seen on a PC, in eight games of random shooting and with the film skipped at seven
  moments. The game itself is black for up to six seconds between its tutorial, its film and its stage. The PS5's log shows no more
  than some ten seconds of play after its last new pipeline before the game menu came up.
- Its saved states loaded to a black screen for good when made while it read the disc, as it does through its films and stages: the
  drive's registers and transfer weren't in them. From 0.3.7 they are (`arcade_drive.bin`). A state loaded in a game's first second
  could also crash it, as the memory past 32 MB wasn't mapped yet.
- **Fate's choppy sound (0.3.8)**: a fight streams two files from the hard disk in turn, 16 KB at a time. PCSX2's reader of
  zipped images kept two 4 MB pieces, so each stream dropped the other's and nearly every read unzipped 4 MB or more again (on the
  PC, 271 of 272 reads, 63 ms each). It keeps eight, the longest unused replaced first, and a piece begins at one of the index's
  access points, so nothing is unzipped only to be skipped. The slow frames' log line now counts what is unzipped on the game's
  own thread as well.
- **Time Crisis 3's films (0.3.8)**: whole 448-line pictures that hold two moments, the even lines first. PCSX2 joined them only
  when a stale value of the display circuit that is off happened to say so, and by the texture's lines, which does nothing above
  1x. `GameIndex.yaml` sets `deinterlace: 8` for the game, and the motion adaptive shader works by the picture's own lines.
  From 0.3.9 a film is joined at its own 640x448, its missing lines filled along the edges that pass through them
  (`between_lines` in `interlace.glsl`), and enlarged along its edges (`ps_main5`): 0.3.8's edges came out in steps. The game
  itself, which shows half frames (FFMD), is drawn as before.
- **Leaving a game (0.3.8)**: the title was started again with the screen, sound and pads still open; once, after Time Crisis 3,
  the screen stayed black. They are closed first (`restart_after_release` in `main.c`), with a watch that asks for the restart
  anyway after 6 s, and each step is in the log. The cause of that black screen isn't proven.
- Time Crisis 3's list of pipelines has 328, from the attract film and the first stage's first areas.

## Vampire Night and Netchuu! Pro Baseball 2002

- **Vampire Night (NM00003): no crosshair, no shots (0.3.14)**. On a PC the guns fire. With a gun aimed off the screen the game
  neither draws nor fires, and the app hides its crosshair, which is what the user saw: the controller's position as the game
  started had become the middle. The middle is now taken after the sensor has settled for a second, Start centres a gun that
  points off the screen, a red dot at the picture's edge shows where such a gun points, and the log has the first 20 shots.
- Its shots landed off (up to 60 lines, with a real cabinet's calibration in its table, `config_default`). `GunCalibration.h` puts
  the CameraVN board's positions there, exactly halfway for the middle: one unit off, and the game's single precision
  arithmetic (`GetDivisionRate`) misses by 29 pixels. Checked at eight places on a PC, with new and with saved settings.
- **Netchuu Ver.B's Setup loop (0.3.14)**: MAME's `npy1cd0b.chd` is a CD packed as a hard disk: 155052 raw frames of 2352 bytes
  (Mode 2) across 512-byte units, the first without its first 64 bytes, and no track. `ChdRawFrames::Detect` finds it from the
  first sync pattern and its address, for the drive (`ACATA_IO_CHD.cpp`) and the PS2's disc reader (`ChdFileReader.cpp`). With
  the user's files the game boots and gets to choosing a stadium on a PC.

## Step 8: save states

The game menu's Save and Load, and Quick resume (Settings > System, off at first), from 0.3.2. A state is PCSX2's own
compressed file, about 60 MB for Tekken 4, written straight from the board's memory (`SaveState_WriteToDisk`,
`patches/0004`) as the game stands still; on a PC a save takes 0.45 s and a load 0.3 s. A damaged file is refused, and starts
the board again if it was half loaded. There is no Auto-save, which would stop the game each time. PCSX2X6 keeps no state for
the flash memory, the hard disk or the card readers, so a state taken while a game writes to one may not load well.

On a PC, Tekken 4 was saved in a fight and loaded in the same run, in a new one before its first picture, and with either
renderer; the validation layers reported nothing. Not tried on a console.

What was seen on a PC, with the software renderer:

- **Tekken 4** (NM00004, TEF1 Ver.D, its DVD as `.iso`, a System 256 BIOS): the attract film with sound, coins, character
  selection and fights.
- **Smash Court Pro Tournament** (NM00006) and **Wangan Midnight R** (NM00005) stop at a black screen after their loading and
  notice screens. Both discs are damaged dumps (each 2048-byte sector holds an 8-byte CD header and has lost its last 8
  bytes), tried on copies with the lost bytes as zeros; PCSX2X6 refuses them as they are.
- NM00006 started with its dongle zipped or not and its disc as `.iso.gz` or `.chd`, on a System 246C (2 MB) and a System
  256 (4 MB) BIOS. With a COH-H31000 BIOS the board's program crashes at once, so the core takes another when there is one.
- The PS5's layout was tried on a PC too: a build with its 16 KiB pages and small code areas (`PCSX2X6_PS5_LAYOUT`), linked
  under 2 GB with its memory at 12 GB, plays Tekken 4 the same, with fastmem and without. With the software renderer its
  fights ran at 50 to 70 frames a second on a 4-core PC, about the game's own 60.

## PRIDE GP 2003

NM00011 boots and plays. Its films had a line every 16 pixels, and the Capcom logo a seam: both are drawn in sprites that each
show a part of a texture, and above 1x the bilinear filter reads past the part's last texel. From 0.3.15 `GameIndex.yaml` sets
`roundSprite: 2` for it, and with that setting `KeepSpriteInTexels` (`GSRendererHW.cpp`) keeps the filter inside the part where
every sprite of a draw shows the same one. `roundSprite` alone left a faint line. Seen at 3x on a PC: films, logos, fighter
select and a fight are clean. The black zigzags under the life bars are the game's own marks; they are there at 1x too.

Its first film dropped to 47 frames a second for half a second (a PS5). Each of its pictures was uploaded as a whole 1024x1024
texture many times over and kept by contents, until PCSX2X6's hash cache passed 1 GB and was given up. From 0.3.23
`texturePreloading: 1` has only the used parts uploaded from the start. On a PC the overflow is gone and the film's pictures match
the software renderer's.

Netchuu! Pro Baseball 2002's menus had white gaps between the parts of their pictures, for the same reason as the lines, and the
same `roundSprite: 2` from 0.3.23. The grey stripes on its match ticket are the game's own.

Its loading dropped frames (40 to 190 ms each on a PS5, with nothing in the log to blame). The board's drive is instant in
PCSX2X6, so the game takes 2 MB of its CD in a frame, and the CHD's LZMA was unpacked on the CPU thread as it asked. From 0.3.24
`ChdReadAhead` (`ACATA_IO_CHD.cpp`) unpacks a CHD on four threads of its own: whole if it fits in 512 MB, else 32 MB ahead of the
game. A long frame's "the disc waited for" now counts what is left. On a PC the worst frame's reading went from 154 ms to 7.

## Taiko Drum Master 7

NM00023 ran at 37 frames a second on the PS5, then 17. The game brightens each finished picture through a colour table, a 64x32
page at a time: about 1000 draws and 300 render passes a frame, and only the first page came out brightened. From 0.3.18
`GSC_TaikoGames` (`GSHwHack.cpp`, set in `GameIndex.yaml`) does it in three draws over the whole picture. On a PC the notice
screen went from 10 frames a second to about 70, and the colours match the software renderer's. The intro and menus were seen at 3x
and a song at 1x. The later Taiko games have the setting too, untried: it does nothing unless a game draws the same way.

## The Buttons page, and the time a zipped disc takes

From 0.3.19 the game menu has NaomiStation's **Buttons** page (`STATION_GAME_BUTTONS`): the running game's own controls, by
PCSX2X6's names for them (`retro_system246_control`), each moved to another button and kept for the game in `buttons.ini`.
The wheel, the levers, Start and the coin stay where they are. A control on several buttons (a pedal, a drum's face) has a
row for each.

The bar of a zipped disc being indexed counted the file's bytes. The empty end of a hard disk is few of those and most of the
work: on a PC Fate's 80 GB read 78% of its file in 10 s and the rest in 55 s. `IndexProgress.h` looks at 256 places of the
file first to know which are empty, times both kinds as it reads, and gives the share of the time and the seconds left.

## Battle Gear 3 and Battle Gear 3 Tuned

Tuned stopped at "RACK ERROR!!" on a PS5 with a System 256 BIOS. PCSX2X6's compatibility list says both games reject one. From
0.3.20 the core starts NM00010 and NM00015 with a System 246 BIOS from the same folder, and says so when there is none; the
other games go on as before.

Tuned then ran, with its gas and brake swapped: PCSX2X6 gives every driving game the accelerator first. From 0.3.21 Tuned
gets the brake first. A swap of L2 and R2 kept from the Buttons page is undone once.

Battle Gear 3 itself has the accelerator first, and 0.3.21 to 0.3.26 had it the wrong way round too. Worse, on its first start
it asks for each pedal to be pressed and let go, with Start each time, and keeps what it reads: with nothing read both pedals
did nothing from then on (2.08J, a PS5 and a PC). From 0.3.27 `ACSRAM::SetUpBattleGear3` gives a new game settings with the
pedals' whole range, so it doesn't ask, and puts the range right in settings already kept. They are 16-bit words in
`sram.bin`: 0x94 and 0x96 the gas let go and pressed, 0x98 and 0x9A the brake, and at 0xAA a CRC (0x1021, from 0) of 0x54 to
0xA9.

## Ace Driver 3

It stopped at "STRPCB error, STEERING ERROR E20" (a PS5, and a PC): PCSX2X6 has no steering board for it. Its own code says
what it wants. It switches the board on and off with bit 7 of the first general output of the JVS board, which it only uses if
that board lists outputs; waits for `C01` or `C06`; then reads `H` and a two-byte position, sends 10 bytes for the motor, and
reads again. `E00` there means the board gave up, and 20 is its number for no answer in time. `StrPcbDevice` answers that.
Uncalibrated, it takes 0x3000 to 0xB000 for the wheel with 0x7040 the middle, 0x7000 to 0xD000 for the gas and 0x6000 to
0xA000 for the brake, so the app sends those. On a PC it then races: R2 the gas, L2 the brake, straight with the stick at rest.
"网络错误" (network error), blinking over the demo, is the missing linked cabinet; it doesn't stop a game for one.

## Artwork

Jonathan's three pictures are in `systems/system246/art/` (`systemstation-logo-source.png`, `-background-source.png`,
`-wordmark-source.png`), used as the other arcade apps use theirs. `tools/make-station-art.py system246` makes the icon, the home
and launch screens, the opening splash and the no-cover picture from them, and `tools/make-ymirstation-case-textures.py --system
system246` the case. `wordmark_line` in `station.txt` gives the wordmark's
small line a lighter blue on the splash and the launch screen (0.3.17); the source picture is as Jonathan made it. The
emblem is Jonathan's second, from 0.3.25: the S in the wordmark's colours.

## Where the shelf opens

The shelf kept its place as a number in the list, and opened before a share's games had come, so it went back to the first game
every time. From 0.3.26 it opens on the game played last by the play records (which a new version keeps), and looks again as more
games come in, until a button is pressed; after that it stays on the chosen game, by its file. With the last game gone it is the
one played before it, and with none played the first. The code is every Station app's (`shelf_select_last_played`).

## Themes and players

From 0.3.17 the shelf's main theme has a picture of its own, and there are four more themes after the artwork's scenes: Arena,
Coast Road, Ruins and Harbour (`src/ui/theme.c`). `tools/make-system246-themes.py` draws all five pictures. The new themes take
the numbers 6 to 9 in the settings file, where custom themes began before.

The shelf shows how many play on one cabinet before the cabinet's controls. The numbers are in `tools/make-system246-games.py`,
from LaunchBox's games database; games whose cabinets link for more (driving, Gundam, Zoids Infinity, Time Crisis) say 1, and
Quiz & Variety Suku Suku Inufuku 2 has no pill, as no source was found.
