# Namco System 246 and 256 in SystemStation: PCSX2X6 on the PS5

SystemStation is to run Namco System 246, System 256 and Super System 256 games with
[PCSX2X6](https://github.com/PS2Homebrew-arcade/pcsx2x6), a fork of PCSX2 that adds the arcade boards' own parts
(`pcsx2/DEV9/AC*`: the JVS I/O board, the disc and hard disk, the 128 MB of extra memory, the security dongle). It goes in
as a libretro core of ChihiroStation's kind (`cores/xbased`): its own threads, the host's Vulkan device, the app started
again after each game. The PS5's side of PCSX2 (its memory map, fault handler, code memory, shader compiler) comes from
[PS5SX2](https://github.com/Swordpdf/PS5SX2), which runs PCSX2 on the console. All three are GPL-3.0.

## The steps

1. **The probe** (in; to be run on a PS5): everything PCSX2X6 asks of the console's memory, held at once and at its sizes
   (`cores/pcsx2x6/probe/pcsx2x6_probe.c`).
2. **The app** (in): `make SYSTEM=system246`, with the test core.
3. **The core**: a PC build (in, `tools/build-pcsx2x6.sh`), then one archive for the PS5, as `tools/build-xbased.sh` makes.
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

SystemStation runs it once, the first time its shelf shows, as an app's memory isn't a payload's. The report is
`/data/SystemStation/pcsx2x6-probe-app.log`; it is there from the test's start, so a test that crashes the app isn't run
again, and deleting it runs the test at the next start. As a payload:

```bash
bash tools/build-pcsx2x6-probe.sh && nc -q 1 <PS5 IP> 9021 < dist/pcsx2x6-probe.elf
```

On a PC (Linux, `clang -std=gnu11 -O2 cores/pcsx2x6/probe/pcsx2x6_probe.c -lpthread`) it passes its 9 checks.

## Step 2: the app

- `src/profiles/system246.h`: ChihiroStation's arcade shelf, a coin on the touchpad, Test and Service on the D-pad.
- `src/core/system246_games.c` and `.inc`: the 54 games PCSX2X6 knows (`tools/make-system246-games.py`, from its
  `GameIndex.yaml` and MAME's `namcops2.cpp`). A game is its dongle's dump, `.ps2` or `.bin`, gzipped or not, its name starting with
  its NM number; its disc, starting with the same number, is found beside it by the core (step 3) and isn't on the shelf. A game's
  dongles are its versions.
- The BIOS: any file in the BIOS folder whose ROMVER is an arcade board's (`T`, `Z`), as PCSX2X6 looks for. Dumps of 2 MB
  (a System 246C's) are found too: PCSX2X6 refuses a BIOS under 4 MB, and the core's patch lets it through.
- No title screens are downloaded: MAME doesn't run these games, so ArcadeDB has none. Pictures come from the NFS shares
  and the console.

## Step 3: the core

`cores/pcsx2x6/`, built inside PCSX2X6's own CMake project by `tools/build-pcsx2x6.sh` (Linux; the PS5's archive is to
come):

- `pcsx2x6_libretro.cpp`: the core. PCSX2X6 runs on its own threads and is held at each vertical blank until `retro_run`
  asks for the next frame. It writes the `.acgame` file PCSX2X6 starts from, copies the dongle to the save folder (the
  board writes to it) and finds the disc beside it: `.chd`, then `.iso`, then `.iso.gz`.
- `GSDeviceMemory.cpp`: the software renderer's output, merged and deinterlaced on the CPU, so the first boots need no
  GPU. Step 5 replaces it with Vulkan.
- `patches/0001`: the build's hooks, the memory device, the sound, a 2 MB BIOS. `patches/0002`: arcade discs read from a
  `.gz`, through PCSX2's own index of it, kept in `<saves>/pcsx2x6/gzindex/`.
- The boot loader is [Proverb](https://github.com/PS2Homebrew-arcade/proverb) (AFL-3.0), the open one PCSX2X6's own setup
  uses, one build for each game: `boot/<number>/boot.elf` in the core's assets.

On a PC, Smash Court Pro Tournament (NM00006) starts from its dongle, finds the board and draws its loading screen, with the
dongle zipped or not and the disc as `.iso.gz` or `.chd`, on a System 246C (2 MB) and a
System 256 (4 MB) BIOS. With a COH-H31000 BIOS the board's program crashes at once, so the core takes another when there is
one. It has not been seen past that: the
only disc tried was a damaged dump (each 2048-byte sector holds an 8-byte CD header and has lost its last 8 bytes). PCSX2X6
refuses such a disc, and the test ran on a copy with the lost bytes as zeros. A game with a good disc comes next.
