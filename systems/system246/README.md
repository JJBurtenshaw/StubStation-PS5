<!-- SystemStation's README: the README.md of the SystemStation repository (release-station.sh copies it there; its paths
     are from the repository's root). -->
<p align="center">
  <img src="systems/system246/art/systemstation-wordmark-source.png" width="60%" alt="SystemStation for PlayStation 5" />
</p>

# SystemStation-PS5

**Namco System 246 and System 256 arcade games on a jailbroken PS5**, by JJBurtenshaw: the interface of the Station apps
([ChihiroStation](https://github.com/JJBurtenshaw/ChihiroStation-PS5),
[NaomiStation](https://github.com/JJBurtenshaw/NaomiStation-PS5) and the others), for
[PCSX2X6](https://github.com/PS2Homebrew-arcade/pcsx2x6), the PCSX2 fork that emulates these boards.

**In development.** Tekken 4 and Tekken 5 play at full speed on a PS5; most other games haven't been tried. The plan and how far it is: [`docs/SYSTEM246.md`](docs/SYSTEM246.md).

## What you need

- **A jailbroken PS5** with [etaHEN](https://github.com/etaHEN/etaHEN) and kstuff loaded.
- **[ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus)**, loaded at every boot: it puts SystemStation on the
  home screen from `/data/homebrew/PPSA97246/`.
- **An FTP client**, such as etaHEN's FTP server on port 2121 with FileZilla.
- **An arcade board's BIOS** (COH-H), dumped from a System 246 or 256. A home PS2's won't do. Battle Gear 3 and Battle Gear 3
  Tuned need a System 246's: with both in the folder, the app picks the right one for each game.
- **Your games**: each one's security dongle, dumped whole, and its CD, DVD or hard disk as a `.chd`, `.iso` or `.img`,
  or either of the last two gzipped.

## Getting started

1. **Install the app**: copy the `PPSA97246` folder to `/data/homebrew/` over FTP, then set its permissions to `777`
   (in FileZilla: right-click the folder → *File permissions* → `777`, recurse into subdirectories).
2. **Restart ShadowMountPlus** (or the console), and start SystemStation once: it creates `/data/SystemStation/`.
3. **Copy the BIOS** to `/data/SystemStation/bios/`, under any name.
4. **Copy the games** to `/data/SystemStation/games/`, and restart SystemStation.

If a game doesn't start or the app closes, two files say why: `/data/SystemStation/saves/pcsx2x6/logs/emulog.txt` (the
emulator's) and the app's own log.

### A game's files

A game is its dongle's dump, `.ps2` or `.bin`, as it is or gzipped (`.bin.gz`), its name starting with the game's NM number. The rest of the
name is its version: a game with several dongles is one game on the shelf, and asks which as it starts. Its disc or hard
disk is a `.chd`, `.iso`, `.iso.gz`, `.img` or `.img.gz` beside it, its name starting with the same number, and isn't on
the shelf itself. Of several discs the app takes the one whose name fits the dongle's best.
A disc can also be named by the game's title, as in `Ridge Racer V - Arcade Battle (Japan) (Rev A).cue` with its `.bin`: unzip it,
and leave the `.bin` its name.
Zipped and unzipped files mix freely:

```text
/data/SystemStation/games/
├── NM00004 TEF1, Ver.D a025671225212a.bin     Tekken 4, version "TEF1, Ver.D"
├── NM00004 TEF1, Ver.C a025671226896a.bin.gz  Tekken 4, version "TEF1, Ver.C"
└── NM00004 TEF1 DVD0 (DVD-ROM).iso.gz         its DVD
```

What a game writes to its hard disk is kept in the app's save folder: your image isn't changed.

**CD games:** some `.iso` dumps of these CDs have lost the last 8 bytes of every sector, and can't be repaired. The app says
so ("a corrupted dump") rather than starting them: use another dump, as a `.chd` or a `.cue` and `.bin`. For a CD game, one
named by the title is taken before one named by the number.

When a game's own image is missing or damaged, MAME's CHD of it is played, under MAME's own names
(`wanganmr/wmr1-a.chd`), from any of your games folders or a `chds` folder in one: add `mame/chds` as an NFS share.

A `.chd` starts fastest: a `.gz` disc is read through once, the first time its game starts, to index it
(under a minute for a DVD, with a bar that shows how far it is).
`chdman createdvd -i game.iso -o game.chd` (MAME's chdman) makes a DVD's CHD; `createcd` a CD's.

### Buttons

**Buttons** in the game menu lists the game's own controls (Left Punch, Shift Up, Trigger, a drum's sides). Left and Right move
one to another button of the controller, and the control that was there takes its old button. It applies to both players and
is kept for that game; **Reset to defaults** undoes it.

## Building from source

On Linux or WSL (Ubuntu 24.04):

```bash
sudo apt install clang-18 lld-18 llvm-18 make ninja-build ccache pkg-config python3 python3-venv tar unzip wget curl cmake
git submodule update --init --recursive third_party/rcheevos
git submodule update --init third_party/swanstation      # its libretro headers
make SYSTEM=system246              # -> dist/PPSA97246/, its zip, and SystemStation-PS5-v<version>.zip
```

## Credits

- **SystemStation-PS5**: JJBurtenshaw.
- **[SwanStationPS5](https://github.com/darkxex/SwanStationPS5)**, the interface: AngelXex.
- **[PCSX2X6](https://github.com/PS2Homebrew-arcade/pcsx2x6)**, the emulator, whose game index the game list comes from, with
  [MAME](https://github.com/mamedev/mame)'s makers and years.
- Everything else, with its licence: [`systems/system246/THIRD-PARTY.txt`](systems/system246/THIRD-PARTY.txt).

**Made with AI.** The Station apps' changes to SwanStationPS5 were written with Anthropic's Claude, directed and tested
on a PS5 by JJBurtenshaw.

## Legal

SystemStation is free software under the GNU General Public License v3 or later ([`LICENSE`](LICENSE)), as are
SwanStationPS5 and PCSX2X6. It includes no BIOS, dongle or game. It is not affiliated with Sony or Bandai Namco.
PlayStation and PS5 are trademarks of Sony Interactive Entertainment.
