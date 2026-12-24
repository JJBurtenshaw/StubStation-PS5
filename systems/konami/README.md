<p align="center"><img src="systems/konami/art/station-logo.png" width="240" alt="KonamiStation logo"></p>

# KonamiStation-PS5

Konami's 3D arcade boards of the late 1990s on a jailbroken PS5: a small part of [MAME](https://github.com/mamedev/mame)
on the Station interface ([SwanStationPS5](https://github.com/darkxex/SwanStationPS5)'s, by AngelXex).

**0.1.0 is a test build**, to find out whether MAME's PowerPC recompiler works on the console and how fast it is. It plays
two games:

| Game | Board | Sets (MAME 0.289) |
|---|---|---|
| Gradius IV | Hornet | `gradius4`, `gradius4u`, `gradius4a`, `gradius4ja`, `gradius4ua`, `gradius4aa` |
| Solar Assault | GTI Club | `slrasslt`, `slrassltj`, `slrassltj1` |

MAME marks Gradius IV's sound as imperfect, and Solar Assault's graphics and sound.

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

| DualSense | Gradius IV | Solar Assault |
|---|---|---|
| D-pad or left stick | move | fly (left stick) |
| Cross, Circle, Square | the three buttons | trigger, missile, power up |
| Touchpad | coin | coin |
| Options | start | start |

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
