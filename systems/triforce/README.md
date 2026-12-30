<!-- TriforceStation's README: the README.md of a TriforceStation repository (release-station.sh copies it there; its paths
     are from the repository's root). -->
<p align="center">
  <img src="systems/triforce/assets/logo.png" width="60%" alt="TriforceStation for PlayStation 5" />
</p>

# TriforceStation-PS5

**Triforce arcade games on a jailbroken PS5**, by JJBurtenshaw.

TriforceStation runs [Dolphin](https://github.com/dolphin-emu/dolphin)'s emulation of the Triforce, the arcade board
Sega, Namco and Nintendo made from the GameCube, drawn with Vulkan and opening on a shelf of the games' title screens.
The shelf is the interface the Station apps share
([StubStation-PS5](https://github.com/JJBurtenshaw/StubStation-PS5), after
[SwanStationPS5](https://github.com/darkxex/SwanStationPS5) by AngelXex), built into the app.

Based on [Dolphin](https://github.com/dolphin-emu/dolphin) by the Dolphin Emulator Project (GPL-2.0-or-later), and
licensed under the [GPL-3.0](LICENSE).

> **No games are included.** You need your own dumps of games you own.

<p align="center">
  <img src="systems/triforce/docs/screenshots/gameplay.jpg" width="70%" alt="F-Zero AX's title screen on a PS5">
</p>

## The games

| Cabinet | Games |
|---|---|
| **Racing** | F-Zero AX, F-Zero AX Monster Ride, Mario Kart Arcade GP, Mario Kart Arcade GP 2 |
| **Football** | Virtua Striker 2002, Virtua Striker 4, Virtua Striker 4 Ver.2006 |
| **Baseball** | Gekitou Pro Yakyuu |

All but F-Zero AX Monster Ride, which hasn't been tried on one yet, play on a PS5. Each game's other copies (its revisions and regions) are in its version menu on the shelf, and
the USA's is the one shown when there is one. [`docs/TRIFORCE.md`](docs/TRIFORCE.md) says which versions have been tried.

The Key of Avalon doesn't play: it is a card game for a network of linked cabinets, and one alone waits for the others.
Settings > Library > Hide non-working games and non-games, on at first, leaves it off the shelf.

## Highlights

- **Dolphin on the PS5**: its x86-64 recompiler, its Vulkan renderer, the media board and the JVS I/O board, with each
  game's own settings and records kept.
- **Sharp on a 4K TV**: Settings > Graphics > Internal resolution draws the games' 3D at 2, 3 or 4 times their 640x480.
  Auto, the default, picks 4x on a 4K screen, 3x on 1440p and 2x on 1080p, and each game can keep its own.
- **Shorter waits**: F-Zero AX's motor check and Mario Kart Arcade GP's search for other cabinets run faster than on the
  cabinet, and the Mario Karts start without the cabinet's camera.
- **First starts done for you**: both Virtua Striker 4s have their sticks calibrated by the app, some 17 seconds in.
  Leave the controller alone until it is over.
- **Disc images and MAME's sets**: both are read as they are, a set's disc from any of your games folders or shares.
  When a file is missing, the app says which.
- **Coins as on a cabinet**: the touchpad puts a coin in and Options starts.
- **DualSense controls**: every game's buttons named on the game menu's Buttons page, where each can be moved to another
  button for that game. L2 and R2 are analog pedals in the racing games.
- **A Logitech G29 steering wheel** in the racing games (see [Racing wheel](#racing-wheel)).
- **Enable Test Menu** (game menu, off for every game at first): D-pad up presses the board's Test button and D-pad down
  its Service button, for the operator menus. It needs the board's firmware, `segaboot.gcm`.
- **Save states** from the game menu, loaded as the game runs.
- **Screenshots**: the game menu's Screenshot keeps the game's picture as its title screen on the shelf, as its picture
  in Details, or as a file.

## Also in the app

- **Games on NFS shares** (Settings > System > NFS shares), listed beside the console's own. A MAME ROMs folder and its
  CHDs folder can be added as two shares as they are: the shelf shows only the Triforce sets.
- **Themes** (Settings > Library > Theme): Triforce (the default, gold on near-black), GameCube, Mute City, Pitch,
  Midnight (true black for OLED screens) and Cabinet; over pictures of their own, Golden Orbit, Overdrive and Ballpark;
  and three for fun, Candy Circuit, Arcade Carpet and Insert Coin. Your own can go in `/data/TriforceStation/themes/`.
- **Trigger effects**: R2 and L2 firm up like pedals in the racing games, or give one feel in every game
  (Settings > Controls > Trigger effects).
- **Button help**: as each game starts, its buttons show at the bottom left for a few seconds (Settings > Controls >
  Help when a game starts).
- **Profiles**: each person keeps their own saves, save states, settings and favourites.
- **The game pauses** under the game menu and the other screens over it.
- **A clean start for each game**: leaving a game starts the app again, so the next one has all the memory it needs.
- **Reset and Quit to shelf ask first**: press Cross to go ahead, so a stray press loses nothing.

## What you need

- **A jailbroken PS5** with [etaHEN](https://github.com/etaHEN/etaHEN) or kstuff loaded.
- **[ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus)**, loaded at every boot: it puts TriforceStation on
  the home screen from `/data/homebrew/PPSA98664/`.
- **An FTP client**, such as etaHEN's FTP server on port 2121 with FileZilla.
- **Your own dumps**, of either kind:

| Games | Disc image (`.iso`, `.gcm`, `.rvz`, `.ciso`, `.gcz`, `.wia`), decrypted | MAME's set: the zip and its disc's `.chd` |
|---|---|---|
| F-Zero AX, the Virtua Strikers, Gekitou Pro Yakyuu | yes | yes |
| F-Zero AX Monster Ride | yes | yes: the zip alone, as it came on a cartridge |
| Mario Kart Arcade GP and GP 2 | yes | no: MAME's dumps of these cartridges are [missing data](https://github.com/mamedev/mame/blob/master/src/mame/sega/triforce.cpp) |

No BIOS is needed. `segaboot.gcm` in `/data/TriforceStation/bios/` adds the test menu.

> **No ROMs, discs or game pictures are included with TriforceStation-PS5, and none will be provided.**

## Getting started

1. **Download** `TriforceStation-PS5-v<version>.zip` from the [latest release](../../releases/latest) and extract it: it
   holds the `PPSA98664` folder.
2. **Install the app**: copy the `PPSA98664` folder to `/data/homebrew/` over FTP, then set its permissions to `777`
   (in FileZilla: right-click the folder → *File permissions* → `777`, recurse into subdirectories). Without this, the
   PS5 says *"Can't start the game or app"* (CE-107750-0).
3. **Restart ShadowMountPlus** (or the console). TriforceStation appears on the home screen.
4. **Start TriforceStation once.** It creates its folders in `/data/TriforceStation/`.
5. **Add your games** to `/data/TriforceStation/games/`: a disc image named after its game, or MAME's zip with its disc
   in a folder named after the zip:
   ```text
   /data/TriforceStation/games/F-Zero AX (Japan).iso
   /data/TriforceStation/games/vs4.zip
   /data/TriforceStation/games/vs4/gdt-0015a.chd
   ```
   Redump's `.cue` and `.bin` files work in the `.chd`'s place.
6. **Restart TriforceStation.** The shelf opens with your games. Start one, press the touchpad to insert a coin, and
   press Options to start.

**F-Zero AX's first start** waits for its wheel and pedals to be adjusted: push the left stick all the way up, down, left
and right, press L2 and R2 all the way, then press Options.

### Folders

```text
/data/homebrew/PPSA98664/     the app
/data/TriforceStation/
├── games/                    your games: disc images, and MAME zips with their disc folders
├── bios/                     segaboot.gcm, if you have it
├── saves/                    each game's settings and records (in dolphin/Triforce)
├── states/                   save states
├── covers/                   title screens of your own
├── themes/                   your own themes
├── buttons/                  each game's buttons
└── logs/                     the logs (send them with bug reports)
```

Each game stands as its title screen: Skraper's `media/screenshottitle/<set>.png` beside the games, a picture picked in
Details with Square, or one taken with the game menu's Screenshot. With none, it gets a poster with its name, maker and
year.

## Controls

| Pad | Cabinet |
|---|---|
| Touchpad, or Insert coin in the game menu | Coin |
| Options | Start |
| Left stick | Wheel, or joystick |
| R2 / L2 | Accelerator / brake |
| Cross, Circle, Square, L1, R1 | The game's buttons, as below |
| D-pad up / down, with **Enable Test Menu** on | The board's Test / Service button |
| L3 + R3, held | The game menu (Settings > Controls changes it) |

| Game | Buttons at first |
|---|---|
| F-Zero AX and its Monster Ride | Cross boosts, L1 and R1 are the paddles, the D-pad picks one of the four views |
| Mario Kart Arcade GP and GP 2 | Cross uses an item, Circle cancels |
| Virtua Striker 2002 | Cross short pass, Circle long pass, Square shoots |
| Virtua Striker 4 and Ver.2006 | the same, with R1 to dash and the D-pad's left, up and right for the tactics |
| Gekitou Pro Yakyuu | Cross is button A, Circle button B, Square Gekitou |

The game menu's Buttons page moves any of them, for each game. The football and baseball games take two players, each
with a controller.

### Racing wheel

A **Logitech G29** (its switch on **PS4** or **PS5**) is found by itself in F-Zero AX and the Mario Karts, and is player
1's controller there as well as the DualSense. Plug it in and let it finish its calibration spin before starting a game.
The steering turns 270 degrees lock to lock; Settings > Controls > Wheel rotation changes it, and Steering wheel there
turns the wheel off. Pressing the red dial inserts a coin, and L3 + R3 held on the wheel opens the game menu. There is no
force feedback. It hasn't been tried in TriforceStation on a console yet.

## Logs

The log is `/data/TriforceStation/logs/TriforceStation.log`, from the last start of the app, and
`TriforceStation.old.log` from the one before. Leaving a game starts the app again, so a game's log is often the old one.
To fetch them over etaHEN's FTP server (replace the address with your PS5's):

```bash
curl -sS --fail -o TriforceStation.log "ftp://192.168.1.10:2121/data/TriforceStation/logs/TriforceStation.log"
curl -sS --fail -o TriforceStation.old.log "ftp://192.168.1.10:2121/data/TriforceStation/logs/TriforceStation.old.log"
```

## Building

This repository is StubStation-PS5's source with one more system, `triforce`, as every Station app is
([`docs/STATION.md`](docs/STATION.md)). On Linux or WSL (Ubuntu 24.04):

```bash
git submodule update --init --recursive third_party/rcheevos
git submodule update --init third_party/swanstation
SYSTEM=triforce bash tools/station/build-one.sh   # dist/PPSA98664/ and dist/TriforceStation-PS5-v<version>.zip
```

- `tools/build-dolphin.sh` fetches Dolphin 2612 (into `DOLPHIN_SOURCE`, `~/dolphin` by default), applies
  `cores/dolphin/dolphin-ps5.patch` (every change made to Dolphin for the PS5), and builds it with the core
  (`cores/dolphin/dolphin_libretro.cpp`) with the PS5's clang.
- `RC=N` builds a release candidate, `X.Y.Z-rcN`.

## Not done yet

- The Key of Avalon, which needs its network of cabinets.
- The cabinets' force feedback, on the wheel and on the DualSense.
- Player cards in Virtua Striker 4 Ver.2006, which refuses the blank card Dolphin gives it.

## Credits and licences

- [Dolphin](https://github.com/dolphin-emu/dolphin) by the Dolphin Emulator Project, GPL-2.0-or-later.
- The Station interface: [SwanStationPS5](https://github.com/darkxex/SwanStationPS5) by AngelXex, reworked by
  JJBurtenshaw as [StubStation-PS5](https://github.com/JJBurtenshaw/StubStation-PS5).
- The steering wheel: how the PS5 reads a G29 from [WheelSupport](https://github.com/Shadow1363/WheelSupport) by
  Shadow1363 (GPL-3.0-or-later) and [VIVR](https://github.com/thenayr/vivr) by thenayr (GPL-3.0).
- The game list and the way MAME's discs are decrypted come from [MAME](https://github.com/mamedev/mame) (BSD-3-Clause),
  the latter by way of [Flycast](https://github.com/flyinghead/flycast).
- Everything else, with its licence: [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) and
  [`systems/triforce/THIRD-PARTY.txt`](systems/triforce/THIRD-PARTY.txt).

**Made with AI.** The Station apps' changes to SwanStationPS5 and Dolphin were written with Anthropic's Claude, directed
by JJBurtenshaw.

TriforceStation is GPL-3.0-or-later. The release zip's `licenses/` folder holds the licences, Dolphin's PS5 patch and
`SOURCE.txt`, which says where the source of each build is. It plays no games by itself: use your own dumps of arcade
games you own. It is not affiliated with Sony, Nintendo, Sega, Namco or the Dolphin Emulator Project.
