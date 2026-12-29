<!-- TriforceStation's README: the README.md of a TriforceStation repository (release-station.sh copies it there; its paths
     are from the repository's root). -->
<p align="center">
  <img src="systems/triforce/assets/logo.png" width="60%" alt="TriforceStation for PlayStation 5" />
</p>

# TriforceStation-PS5

**Triforce arcade games on a jailbroken PS5**, by JJBurtenshaw.

TriforceStation runs [Dolphin](https://github.com/dolphin-emu/dolphin)'s emulation of the Triforce, the arcade board
Sega, Namco and Nintendo made from the GameCube, drawn with Vulkan and opening on a shelf of the games. The shelf is the
interface the Station apps share ([StubStation-PS5](https://github.com/JJBurtenshaw/StubStation-PS5), after
[SwanStationPS5](https://github.com/darkxex/SwanStationPS5) by AngelXex).

> **An early version**: F-Zero AX, Mario Kart Arcade GP and GP 2, Virtua Striker 2002, 4 and 4 Ver.2006, and Gekitou
> Pro Yakyuu play on a PS5.
> [`docs/TRIFORCE.md`](docs/TRIFORCE.md) says what has been checked and what hasn't.

> **No games are included.** You need your own dumps of games you own.

## The games

| Cabinet | Games |
|---|---|
| **Racing** | F-Zero AX, Mario Kart Arcade GP, Mario Kart Arcade GP 2 |
| **Football** | Virtua Striker 2002, Virtua Striker 4, Virtua Striker 4 Ver.2006 |
| **Baseball** | Gekitou Pro Yakyuu |
| **Cards** | The Key of Avalon (a server and its clients on a network: one alone waits for the others; hidden from the shelf unless Settings > Library shows non-working games) |

These are the games Dolphin knows; how well each plays is Dolphin's.

## What you need

- **A jailbroken PS5** with [etaHEN](https://github.com/etaHEN/etaHEN) or kstuff loaded, and
  **[ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus)**, loaded at every boot.
- **An FTP client**, such as FileZilla with etaHEN's FTP server on port 2121.
- **Your own dumps**: a decrypted disc image (`.iso`, `.gcm`, `.rvz`, `.ciso`, `.gcz`, `.wia`), or MAME's set of a GD-ROM
  game, its zip with its disc's `.chd` (Redump's `.cue` and `.bin` files do too). MAME's Mario Kart Arcade GP and F-Zero AX Monster Ride sets are flash dumps
  Dolphin doesn't start: those games need a disc image.
- No BIOS. `segaboot.gcm`, the board's firmware, adds the test menu.

## Getting started

1. Copy the `PPSA98664` folder to `/data/homebrew/` over FTP and set its permissions to `777`, subfolders too.
2. Restart ShadowMountPlus (or the console), and start TriforceStation once: it makes `/data/TriforceStation/`.
3. Put the games in `/data/TriforceStation/games/`:
   ```text
   /data/TriforceStation/games/F-Zero AX.iso
   /data/TriforceStation/games/vs4.zip
   /data/TriforceStation/games/vs4/gdt-0015a.chd
   ```
   The `vs4` folder can be in another games folder or NFS share than `vs4.zip`, such as MAME's `chds`.
4. Start TriforceStation again.

Several copies of a game (its regions, by the names of their files: `(USA)`, `(Japan)`) are one game on the shelf, which
shows the USA's when there is one. Starting it offers the others.

## Controls

| Pad | Cabinet |
|---|---|
| Touchpad, or Insert coin in the game menu | Coin |
| Options | Start |
| Left stick, or the D-pad | Wheel, or lever |
| R2 / L2 | Accelerator / brake |
| Cross, Circle, Square, L1, R1 | The game's buttons, named on the game menu's Buttons page, where each can be moved |
| D-pad up / down, with Enable Test Menu on in the game menu | Test / Service |
| L3 + R3, held | The game menu |

F-Zero AX: Cross is the boost, L1 and R1 the paddles, the D-pad the four views. Mario Kart Arcade GP: Cross uses an item,
Circle cancels. A Logitech G29 steers both, without force feedback.

## Building from source

On Linux or WSL (Ubuntu 24.04), with what [`docs/STATION.md`](docs/STATION.md) lists:

```bash
SYSTEM=triforce tools/station/build-one.sh    # gets Dolphin's source, builds dist/PPSA98664/ and its zip
```

## Credits

- **TriforceStation-PS5**: JJBurtenshaw.
- **[Dolphin](https://github.com/dolphin-emu/dolphin)**: the Dolphin Emulator Project.
- **[SwanStationPS5](https://github.com/darkxex/SwanStationPS5)**, the interface: AngelXex.
- Everything else, with its licence: [`systems/triforce/THIRD-PARTY.txt`](systems/triforce/THIRD-PARTY.txt).

**Made with AI.** The Station apps' changes to SwanStationPS5 and Dolphin were written with Anthropic's Claude, directed
by JJBurtenshaw.

## Legal

TriforceStation is free software under the GNU General Public License v3 or later ([`LICENSE`](LICENSE)); Dolphin is
GPL-2.0-or-later. It is not affiliated with Sony, Nintendo, Sega, Namco or the Dolphin Emulator Project.
