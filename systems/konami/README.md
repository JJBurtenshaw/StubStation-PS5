<p align="center"><img src="systems/konami/art/station-logo.png" width="240" alt="KonamiStation logo"></p>

# KonamiStation-PS5

Konami's 3D arcade boards of the late 1990s on a jailbroken PS5: a small part of [MAME](https://github.com/mamedev/mame)
on the Station interface ([SwanStationPS5](https://github.com/darkxex/SwanStationPS5)'s, by AngelXex).

**A test build**: the games of the three oldest boards, with their speed on screen. MAME's PowerPC recompiler runs on the
console.

| Game | Board | Sets (MAME 0.289), in the version menu's order |
|---|---|---|
| Midnight Run: Road Fighter 2 | ZR107 | `midnrun`, `midnruna2`, `midnruna`, `midnrunj` |
| Winding Heat | ZR107 | `windheatu`, `windheat`, `windheata`, `windheatj` |
| Jet Wave / Wave Shark | ZR107 | `waveshrk`, `jetwave`, `jetwavej` |
| GTI Club | GTI Club | `gticlubu`, `gticlub`, `gticluba`, `gticlubj` |
| Solar Assault | GTI Club | `slrasslt`, `slrassltj`, `slrassltj1` |
| Hang Pilot | GTI Club | `hangpltu`, `hangplt` |
| Gradius IV | Hornet | `gradius4u`, `gradius4ua`, `gradius4`, `gradius4a`, `gradius4ja`, `gradius4aa` |
| NBA Play By Play | Hornet | `nbapbp`, `nbapbpua`, `nbaatw`, `nbaatwa`, `nbapbpa`, `nbapbpaa`, `nbapbpj`, `nbapbpja` |

MAME marks all of them as running with imperfect graphics or sound.

## Getting started

1. Copy the `PPSA98665` folder to `/data/homebrew/` over FTP, its permissions `777`, folders and files.
2. Restart ShadowMountPlus (or the console) and start KonamiStation once: it creates `/data/KonamiStation/`.
3. The games, as MAME's zips, not unpacked. A clone needs its parent's zip beside it (`gradius4u.zip` and `gradius4.zip`)
   unless your set is non-merged.
   - **From a NAS**: Settings > System > NFS shares. The game and its parent are copied to the console as the game starts.
   - **On the console**: `/data/KonamiStation/games/`.

No BIOS is needed.

## The speed on screen

Settings > Display > Show FPS is on at first: `57.5 FPS | speed 100% | could reach 310% | 5.6 ms a frame` says how fast the
game runs against the cabinet, how fast it could if nothing held it back, and the emulator's time for each frame. The
session logs in `/data/KonamiStation/logs/` hold the same every few seconds.

## Controls

The touchpad is the coin and Options is Start in every game.

| Game | DualSense |
|---|---|
| Gradius IV, NBA Play By Play | D-pad or left stick; Cross, Circle, Square: the three buttons |
| Solar Assault | left stick; Cross trigger, Circle missile, Square power up |
| GTI Club | left stick steers, R2 gas, L2 brake, Square handbrake, R1 and L1 shift, Triangle automatic or manual |
| Midnight Run, Winding Heat | left stick steers, R2 gas, L2 brake, R1 and L1 shift, Triangle automatic or manual |
| Jet Wave | left stick steers, R2 throttle, L1 and R1 lean, Circle angle |
| Hang Pilot | left stick, L1 and R1 select |

## The test menu and the first start

- **Enable Test Menu**, in the game menu and kept for each game: player 1's D-pad up is then the cabinet's Test button and
  its down Service, each held for as long as it is pressed. The game doesn't see them; the left stick still moves.
- **Gradius IV: "RTC CHECKSUM ERROR"**: press Test.
- **Solar Assault: "EEPROM PARAMETER IS ILLIGAL"**: MAME stops there on a PC too
  ([mametesters.org 9299](https://mametesters.org/view.php?id=9299)) until Test is held through a reset. The app does it
  on the game's first start: Test held for 30 seconds, or until Cross is pressed.
- **Another game with a memory error**: Enable Test Menu on, Reset in the game menu, and hold D-pad up until the game says
  to let go.
- MAME writes a game's memory to its file as the game is closed: leave it with Quit to shelf.

## Building from source

On Linux or WSL (Ubuntu 24.04), with the packages `tools/station/build-one.sh` asks for:

```bash
SYSTEM=konami tools/station/build-one.sh    # -> dist/PPSA98665/ and KonamiStation-PS5-v<version>.zip
```

It clones MAME (libretro's) into `~/MAME` and builds just these boards' drivers (`MAME_SUBSET=konami tools/build-mame.sh`):
about 1000 files, so allow an hour or so.

## Credits

- **KonamiStation-PS5**: JJBurtenshaw. **[MAME](https://github.com/mamedev/mame)**: the MAME team, with
  [libretro's core](https://github.com/libretro/mame). **The interface**: AngelXex.
- Everything else, with its licence: [`systems/konami/THIRD-PARTY.txt`](systems/konami/THIRD-PARTY.txt).

**Made with AI.** KonamiStation was written with Anthropic's Claude, directed by JJBurtenshaw.

## Legal

GNU General Public License v3 or later ([`LICENSE`](LICENSE)). Not affiliated with Konami, Sony or the MAME team. No game is
included.
