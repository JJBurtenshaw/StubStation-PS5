<p align="center"><img src="systems/konami/art/station-logo.png" width="240" alt="KonamiStation logo"></p>

# KonamiStation-PS5

Konami's arcade boards of 1989 to 2002 on a jailbroken PS5: a small part of [MAME](https://github.com/mamedev/mame)
on the Station interface ([SwanStationPS5](https://github.com/darkxex/SwanStationPS5)'s, by AngelXex).

## Every Konami M2 arcade game, on one console

**KonamiStation runs the entire known Konami M2 arcade library: all five games.** The M2 was to be the 3DO's successor.
Matsushita cancelled the console in 1997, before it reached the shops, and its games lived on only in Konami's arcade
cabinets.

| Konami M2 game | Year | What it is |
|---|---|---|
| **Tobe! Polystars** | 1997 | Shoot-'em-up |
| **Total Vice** | 1997 | Light gun shooter |
| **Battle Tryst** | 1998 | 3D fighting game |
| **Evil Night** (Hell Night in Europe) | 1998 | Light gun horror shooter |
| **Heat of Eleven '98** | 1998 | Football |

All five have been played on a PS5. Total Vice is its European version only.

### Battle Tryst's movies, which MAME doesn't play

Battle Tryst's disk holds 13 anime movies: the opening, the characters' endings and the staff roll. The M2 played them
with a video decoder chip that MAME doesn't emulate: as of December 2026 (version 0.289 and its latest source), MAME has
only an empty placeholder for it, and lists the game as not working.

KonamiStation has [its own decoder](cores/mame/patches-konami/0026-konami-m2-video-decoder.patch), written from how the
M2's system software uses the chip. **The movies play on a PS5, with picture and sound.**

It is the only one of the five with movies: the other four games' disks hold no video, so nothing is missing from them.

The five games' disk images are listed [below](#getting-started).

## The rest of the collection

**A test build**: the games of eight boards, and of the 2D boards of 1989 to 1993, with their speed on screen. MAME's PowerPC recompiler runs on the
console.

<p align="center">
  <img src="systems/konami/docs/screenshots/shelf.jpg" width="49%" alt="The shelf: Evil Night in front, Crypt Killer and Gradius IV beside it, in the Attract theme">
  <img src="systems/konami/docs/screenshots/details.jpg" width="49%" alt="Thrill Drive 2's details: its board, maker, year, versions, time played and a gameplay picture">
</p>

| Game | Board | Sets (MAME 0.289), in the version menu's order |
|---|---|---|
| Midnight Run: Road Fighter 2 | ZR107 | `midnrun`, `midnruna2`, `midnruna`, `midnrunj` |
| Winding Heat | ZR107 | `windheatu`, `windheat`, `windheata`, `windheatj` |
| Jet Wave / Wave Shark | ZR107 | `waveshrk`, `jetwave`, `jetwavej` |
| GTI Club | GTI Club | `gticlubu`, `gticlub`, `gticluba`, `gticlubj` |
| Solar Assault | GTI Club | `slrasslt`, `slrassltj`, `slrassltj1` |
| Hang Pilot | GTI Club | `hangpltu`, `hangplt` |
| Operation Thunder Hurricane | GTI Club | `thunderhu`, `thunderh` |
| Racing Jam | NWK-TR | `racingj`, `racingje`, `racingja`, `racingjj`, and each with `m` or `n` after `racingj` |
| Racing Jam: Chapter II | NWK-TR | `racingj2`, `racingj2e`, `racingj2a`, `racingj2j`, and each with `m` or `n` after `racingj2` |
| Thrill Drive | NWK-TR | `thrilld`, `thrilldb`, `thrillde`, `thrilldbe`, `thrillda`, `thrilldab`, `thrilldba`, `thrilldbab`, `thrilldj`, `thrilldja`, `thrilldbj`, `thrilldbja` |
| Gradius IV | Hornet | `gradius4u`, `gradius4ua`, `gradius4`, `gradius4a`, `gradius4ja`, `gradius4aa` |
| NBA Play By Play | Hornet | `nbapbp`, `nbapbpua`, `nbaatw`, `nbaatwa`, `nbapbpa`, `nbapbpaa`, `nbapbpj`, `nbapbpja` |
| Silent Scope | Hornet | `sscope`, `sscopeuc`, `sscopeub`, `sscopeua`, `sscopee`, `sscopeec`, `sscopeeb`, `sscopeea`, `sscopea`, `sscopeac`, `sscopeab`, `sscopeaa`, `sscopejb`, `sscopeja` |
| Silent Scope 2 | Hornet | `sscope2`, `sscope2uc`, `sscope2ub`, `sscope2e`, `sscope2ec`, `sscope2eb`, `sscope2a`, `sscope2ac`, `sscope2ab`, `sscope2j`, `sscope2jc`, `sscope2jb` |
| Teraburst | Hornet | `terabrst`, `terabrstua`, `terabrstj`, `terabrstja`, `terabrsta`, `terabrstaa` |
| Thrill Drive 2 | Viper | `thrild2`, `thrild2a`, `thrild2j` |
| GTI Club 2: Corso Italiano | Viper | `gticlub2ea`, `gticlub2` |
| Xtrial Racing | Viper | `xtrial` |
| Code One Dispatch | Viper | `code1d`, `code1db` |
| Jurassic Park III | Viper | `jpark3u`, `jpark3` |
| Warzaid (World Combat) | Viper | `wcombatu` |
| Police 911 / Police 24/7 | Viper | `p911ud`, `p911ed`, `p911` |
| Silent Scope EX | Viper | `sscopexu`, `sscopex` |
| Tsurugi | Viper | `tsurugi` |
| Police 911 2 | Viper | `p9112` |
| Silent Scope Fortune Hunter | Viper | `sscopefh` |
| Mocap Boxing | Viper | `mocapb`, `mocapbj` |
| Boxing Mania: Ashita no Joe | Viper | `boxingm` |
| Mocap Golf | Viper | `mocapglf` |
| Total Vice | M2 | `totlvice` |
| Evil Night / Hell Night | M2 | `evilngt`, `hellngt` |
| Tobe! Polystars | M2 | `polystar` |
| Heat of Eleven '98 | M2 | `heatof11` |
| Battle Tryst | M2 | `btltryst` |
| Lethal Enforcers II | System GX | `le2u`, `le2`, `le2j` |
| Fantastic Journey | System GX | `fantjour`, `fantjoura`, `gokuparo` |
| Crazy Cross | System GX | `crzcross`, `puzldama` |
| Soccer Superstars | System GX | `soccerssu`, `soccerss`, `soccerssj`, `soccerssja`, `soccerssa` |
| Twin Bee Yahhoo! | System GX | `mtwinbee`, `tbyahhoo` |
| Dragoon Might | System GX | `dragoona`, `dragoonj` |
| Tokimeki Memorial Taisen Puzzle-dama | System GX | `tkmmpzdm` |
| Salamander 2 | System GX | `salmndr2`, `salmndr2a` |
| Sexy Parodius | System GX | `sexyparo`, `sexyparoa` |
| Run and Gun 2 | System GX | `rungun2`, `slamdnk2` |
| Rushing Heroes | System GX | `rushhero` |
| Versus Net Soccer | System GX | `vsnetscru`, `vsnetscr`, `vsnetscreb`, `vsnetscra`, `vsnetscrj` |
| Daisu-Kiss | System GX | `daiskiss` |
| Taisen Tokkae-dama | System GX | `tokkae` |
| Winning Spike | System GX | `winspike`, `winspikea`, `winspikej` |
| Cue Brick | 2D, 1989 | `cuebrick` |
| M.I.A.: Missing in Action | 2D, 1989 | `mia`, `mia2` |
| Teenage Mutant Ninja Turtles | 2D, 1989 | `tmntu`, `tmntua`, `tmntub`, `tmntuc`, `tmnt`, `tmht`, `tmhta`, `tmhtb`, `tmht2p`, `tmht2pa`, `tmnt2po`, `tmntj`, `tmnt2pj`, `tmnta` |
| Lightning Fighters | 2D, 1990 | `lgtnfghtu`, `lgtnfght`, `trigon`, `lgtnfghta` |
| Punk Shot | 2D, 1990 | `punkshot`, `punkshot2`, `punkshot2e`, `punkshotj`, `punkshot2a` |
| Bells & Whistles | 2D, 1991 | `blswhstl`, `detatwin`, `blswhstla` |
| Escape Kids | 2D, 1991 | `esckidsj`, `esckids` |
| Sunset Riders | 2D, 1991 | `ssridersuda`, `ssridersuac`, `ssridersuab`, `ssridersubc`, `ssriders`, `ssriderseaa`, `ssridersebd`, `ssridersebc`, `ssridersjad`, `ssridersjac`, `ssridersjbd`, `ssridersadd`, `ssridersabd` |
| Teenage Mutant Ninja Turtles: Turtles in Time | 2D, 1991 | `tmnt2`, `tmnt24pu`, `tmnt22pu`, `tmht24pe`, `tmht22pe`, `tmnt2o`, `tmnt2a` |
| The Simpsons | 2D, 1991 | `simpsons`, `simpsons4pe`, `simpsons4pe2`, `simpsons2p`, `simpsons2p2`, `simpsons2p3`, `simpsons2pj`, `simpsons4pa`, `simpsons2pa` |
| Thunder Cross II | 2D, 1991 | `thndrx2`, `thndrx2j`, `thndrx2a` |
| Vendetta | 2D, 1991 | `vendettar`, `vendetta`, `vendettaun`, `vendetta2pw`, `vendetta2peba`, `vendetta2pun`, `vendettan`, `vendetta2pp`, `vendettaz`, `vendetta2pu`, `vendetta2pd` |
| Xexex | 2D, 1991 | `orius`, `xexex`, `xexexj`, `xexexa` |
| Asterix | 2D, 1992 | `asterix`, `asterixeac`, `asterixeaa`, `asterixj`, `asterixaad` |
| Bucky O'Hare | 2D, 1992 | `buckyuab`, `bucky`, `buckyea`, `buckyjaa`, `buckyaab`, `buckyaa` |
| G.I. Joe | 2D, 1992 | `gijoeu`, `gijoeua`, `gijoe`, `gijoeea`, `gijoej`, `gijoea`, `gijoeaa` |
| Lethal Enforcers | 2D, 1992 | `lethalen`, `lethalenub`, `lethalenua`, `lethalenux`, `lethaleneae`, `lethalenead`, `lethaleneab`, `lethaleneaa`, `lethalenj` |
| Wild West C.O.W.-Boys of Moo Mesa | 2D, 1992 | `moomesauac`, `moomesauab`, `moomesa`, `moomesaaab` |
| X-Men | 2D, 1992 | `xmenu`, `xmenua`, `xmen2pu`, `xmen`, `xmen2pe`, `xmenj`, `xmenja`, `xmen2pj`, `xmena`, `xmenaa`, `xmen2pa` |
| Gaiapolis | 2D, 1993 | `gaiapolsu`, `gaiapols`, `gaiapolsj` |
| Martial Champion | 2D, 1993 | `mtlchampu`, `mtlchampu1`, `mtlchamp`, `mtlchamp1`, `mtlchampj`, `mtlchampa` |
| Metamorphic Force | 2D, 1993 | `metamrphu`, `metamrph`, `metamrphe`, `metamrphj`, `metamrpha` |
| Monster Maulers | 2D, 1993 | `mmaulersu`, `mmaulers`, `dadandrn` |
| Mystic Warriors | 2D, 1993 | `mystwarru`, `mystwarr`, `mystwarrj`, `mystwarra`, `mystwarraa` |
| Premier Soccer | 2D, 1993 | `prmrsocr`, `prmrsocrj` |
| Run and Gun | 2D, 1993 | `rungunuba`, `rungun`, `runguna`, `rungunb`, `slmdunkj` |
| Violent Storm | 2D, 1993 | `viostormu`, `viostormub`, `viostorm`, `viostormeb`, `viostormj`, `viostorma`, `viostormab` |
| Crypt Killer | GQ | `cryptklr` |

MAME marks the first three boards' and the System GX games as running with imperfect graphics or sound, the first three M2 games as
running with imperfect timing, and Operation Thunder Hurricane, Silent Scope 1 and 2, Teraburst, Heat of Eleven '98,
Battle Tryst and every NWK-TR and Viper game as not working:
how far one gets varies.

## Getting started

1. Copy the `PPSA98665` folder to `/data/homebrew/` over FTP, its permissions `777`, folders and files.
2. Restart ShadowMountPlus (or the console) and start KonamiStation once: it creates `/data/KonamiStation/`.
3. The games, as MAME's zips, not unpacked. A clone needs its parent's zip beside it (`gradius4u.zip` and `gradius4.zip`)
   unless your set is non-merged.
   - **From a NAS**: Settings > System > NFS shares. The game and its parent are copied to the console as the game starts.
   - **On the console**: `/data/KonamiStation/games/`.

The Viper games also need `kviper.zip`, the board's BIOS, beside the zips, and their memory card as a disk image in a folder
named after the set (or its parent), beside the zips too:

| Set | Disk image |
|---|---|
| `thrild2` | `thrild2/a41b02.chd` |
| `thrild2a`, `thrild2j` | `thrild2a/a41a02.chd`, `thrild2j/a41a02.chd` |
| `gticlub2ea`, `gticlub2` | `gticlub2ea/941a02.chd`, `gticlub2/941b02.chd` |
| `xtrial` | `xtrial/b4xb02.chd` |
| `code1d`, `code1db` | `code1d/922d02.chd`, `code1db/922b02.chd` |
| `jpark3u`, `jpark3` | `jpark3/b41c02.chd` |
| `wcombatu` | `wcombatu/c22d02.chd` |
| `p911ud`, `p911ed` | `p911ud/a00eaa02.chd`, `p911ed/a00eaa02.chd` |
| `p911` | `p911/a00uad02.chd` |
| `sscopexu`, `sscopex` | `sscopex/a13c02.chd` |
| `tsurugi` | `tsurugi/a30b02.chd` |
| `p9112` | `p9112/b11a02.chd` |
| `sscopefh` | `sscopefh/ccca02.chd` |
| `mocapb`, `mocapbj` | `mocapb/a29b02.chd`, `mocapbj/a29a02.chd` |
| `boxingm` | `boxingm/a45a02.chd` |
| `mocapglf` | `mocapglf/b33a02.chd` |

The M2 games need their CD the same way, and no BIOS:

| Set | Disk image |
|---|---|
| `totlvice` | `totlvice/639eba01.chd` |
| `evilngt`, `hellngt` | `evilngt/810uba02.chd`, `hellngt/810eaa02.chd` |
| `polystar` | `polystar/623jaa02.chd` |
| `heatof11` | `heatof11/703eaa02.chd` |
| `btltryst` | `btltryst/636jac02.chd` |

Crypt Killer needs its hard disk the same way, `cryptklr/420uaa04.chd`, and no BIOS.

The System GX games need `konamigx.zip`, the board's BIOS, beside the zips. The other boards need no BIOS.

The System GX games for two linked cabinets (Run and Gun 2, Rushing Heroes, Soccer Superstars, Versus Net Soccer) run as
one cabinet, for two players. Of the board's games, Lethal Enforcers II,
Fantastic Journey, Dragoon Might, Run and Gun 2, Versus Net Soccer and Winning Spike run well on the console, and Salamander 2 and Sexy Parodius
have been played on a PC; the others are as MAME has them.

On the other boards, Winding Heat, NBA Play By Play, Teraburst, Operation Thunder Hurricane, Wave Shark, Battle Tryst and Heat of Eleven '98
are among the games that run well on the console.

Of the 2D games of 1989 to 1993, The Simpsons, Turtles in Time, X-Men, Escape Kids and Bells & Whistles run on the console,
and so does Crypt Killer. The others are as MAME has them: each one's board has been started on a PC with blank ROMs.

## The pictures

The shelf shows each game's title screen and Details an in-game picture, downloaded the first time they're needed while
Settings > Library > Download missing covers is on: from [libretro-thumbnails](https://github.com/libretro-thumbnails)
(listed for each set in `src/core/konami_art.inc`, made by `tools/make-konami-art.py`), or from
[ArcadeDB](https://adb.arcadeitalia.net) for those games it lacks whose pictures there are good: many of its Viper, M2 and
Hornet ones are black frames or error screens, and aren't used. Your own pictures, beside
the sets on a share, come first. A game neither site has can take a picture from play: the game menu's screenshot, then Use in
Details.

## The themes

Settings > Library > Theme. **Attract**, the default: pale silver, orange arcs and fine technical lines. **Versus**:
midnight blue cut by red and amber, slanted panels. **Operation**: gunmetal green and amber, map lines and range marks.
Also Crimson (the default until 0.2.31), Graphite, Neon Arcade, Sunset, Midnight and Silver, and your own
(`/data/KonamiStation/themes/example.ini.txt` says how). The first three's backgrounds are drawn by
`tools/make-konami-themes.py`, their fonts cut by `tools/make-station-fonts.py --system konami`.

## The shelf's tabs

After All games, Recently played and Favorites come 2D (the boards of 1989 to 1993 and System GX, sprites and tiles) and 3D
(the other boards), then the regions. A tab with no games isn't shown.

## The startup

A game's startup screens (GTI Club counts its checks down for most of a minute) run as fast as the console can, silent,
until the game draws its picture, a button is pressed, or two minutes of the game's own time have gone (20 seconds for the 2D games).

A System GX game's demo can stay mostly black: its fast part also ends once the picture keeps moving, or after 40 seconds
of its time.

## Save states

The game menu saves and loads states in every game. MAME doesn't promise them on most of these boards, but 33 games of
them were saved, loaded and compared on a PC, and carry on where they were. A 3D game's state is 25 to 50 MB, a 2D game's
1 to 3 MB. Rewind is for the 2D games only: it keeps 40 states in memory. A state may not load in a later version.

## The speed on screen

Settings > Display > Show FPS is on at first: `57.5 FPS | speed 100% | could reach 310% | 5.6 ms a frame` says how fast the
game runs against the cabinet, how fast it could if nothing held it back, and the emulator's time for each frame. The
session logs in `/data/KonamiStation/logs/` hold the same every few seconds.

## Controls

The touchpad is the coin and Options is Start in every game.

| Game | DualSense |
|---|---|
| Gradius IV, NBA Play By Play, Tobe! Polystars, Heat of Eleven '98, Battle Tryst, the System GX games but Lethal Enforcers II, the 2D games | D-pad or left stick; Cross, Circle, Square: the two or three buttons. Up to four controllers in the four-player games, each with its own coin and Start. On the cabinets without Start buttons (Turtles, Turtles in Time, Sunset Riders, Vendetta), Options presses the first button, which starts |
| Solar Assault | left stick; Cross trigger, Circle missile, Square power up |
| GTI Club | left stick steers, R2 gas, L2 brake, Square handbrake, R1 and L1 shift, Triangle automatic or manual |
| Midnight Run, Winding Heat | left stick steers, R2 gas, L2 brake, R1 and L1 shift, Triangle automatic or manual |
| Jet Wave | left stick steers, R2 throttle, L1 and R1 lean, Circle angle |
| Thrill Drive, Racing Jam 1 and 2 | left stick steers, R2 gas, L2 brake, R1 and L1 shift, Square handbrake |
| Hang Pilot | left stick, L1 and R1 select |
| Thrill Drive 2 | left stick steers, R2 gas, L2 brake, R1 and L1 shift, Options changes the view |
| GTI Club 2, Xtrial Racing | the same, Square handbrake |
| Code One Dispatch | left stick steers, R2 gas, L2 brake, Square action |
| Total Vice, Evil Night | the same as Jurassic Park III, without the escapes |
| Jurassic Park III | point the controller to aim, R2 or Cross fires, L2, Square or a shot off the screen reloads, L3 centres the sight, L1 and R1 escape left and right (Settings > Controls > Gyro aiming off: the left stick aims, in every gun game; Trigger effects: R2's click on or off) |
| Operation Thunder Hurricane, Teraburst | the same as Jurassic Park III, without the escapes; L2 or Square throws a bomb |
| Lethal Enforcers 1 and 2, Crypt Killer | the same, without the escapes |
| Warzaid | the same as Jurassic Park III; reloading holds up the shield |
| Police 911 1 and 2 | point the controller to aim, R2 or Cross fires; the left or right stick leans, L1 and R1 lean all the way, and L2 or Square, held, ducks; being behind cover reloads (Gyro aiming off: the right stick leans) |
| Silent Scope 1, 2, EX and Fortune Hunter | point the controller to aim, R2 or Cross fires; L2 or Square, held, looks through the scope (Fortune Hunter's Prize Mode shows its scope all the time) |
| Mocap Boxing | Square, L1, Triangle: left straight, hook, uppercut; Cross, R1, Circle: right straight, hook, uppercut; the left stick leans and steps in or back; D-pad left and right choose |
| Boxing Mania | the pad to punch lights up on the screen with its button: L1 and L2 the left ones, R1 and R2 the right ones, Square and Circle the body; Triangle punches the head, L3 and R3 hook it; the left stick dodges left and right and crouches (down); D-pad left and right choose |
| Mocap Golf | hold R2 or L2 to grip the club, with the controller where the ball is, then swing it back and through the ball: how fast it goes through is how hard the shot is, and letting go of the trigger, or coming back slowly, calls it off (Gyro aiming off: the stick only). Or pull the left stick back to swing back, as far as the shot should be hard, then push it forward to hit (to the left or right for a hook or slice); letting go takes the club back to the ball; D-pad up changes the club, left and right turn the view, down puts it back; Options starts, and skips the ball's flight |
| Tsurugi | the left stick is the sword: flick it across to cut (Gyro aiming on: the controller is the sword); L1, held, keeps it upright to guard; L2 or Square is the foot pedal (step in); R2 or Cross the special technique |

**Settings > Controls > Steering**: how the left stick turns a cabinet's wheel. Gradual takes a quarter of a second to full
lock, Direct follows the stick at once. Automatic is Gradual in GTI Club 2 and Direct in the other games.

### A racing wheel

A **Logitech G29** (its switch on PS4 or PS5) plays the driving games, and Jet Wave as its handlebar. The controller works
beside it: its stick, pushed past a quarter, steers instead. On the shelf, in the settings and in the menus, the wheel's D-pad
moves, Cross confirms and Circle goes back.

| G29 | In the game |
|---|---|
| wheel, gas, brake | the cabinet's |
| paddles | R1 and L1: shift |
| clutch | the handbrake, in the games that have one (Square does it too) |
| Cross, Circle, Square, Triangle, D-pad, Options | the same as the controller's |
| R2, L2 | gas and brake floored |
| the red dial, pressed (Enter) | a coin |
| the red dial, turned | the force feedback, 5 % a click: shown on screen and on the RPM lights, and kept |
| L3 and R3 held together | the game menu |

- **Force feedback** is the game's own: what it tells its cabinet's steering motor, sent to the wheel over USB. Until a game
  drives its motor, and in the game menu, a light spring centres the wheel. Jet Wave has the spring only.
- **Settings > Controls**: *Racing wheel turn* (180 to 900 degrees from lock to lock, 270 at first), *Racing wheel force*
  (0 to 100 %, 70 at first) and *Racing wheel force direction*, for a wheel that pulls the wrong way.
- The dial has not been tried on a console yet. The app's log says what the wheel answered (lines with `[ps5-wheel]`).
- Code One Dispatch's startup test turns only the emulated wheel, never yours.

GTI Club 2's cars roll over in sharp turns at full lock: that's the game (its demo shows it off). Part of the stick's travel
steers without rolling.

Code One Dispatch turns the cabinet's wheel itself as it starts, to measure it ("Do not touch the control devices"): it needs
nothing from you, and takes about half a minute of the game's time, run fast.

## The test menu and the first start

- **Enable Test Menu**, in the game menu and kept for each game: player 1's D-pad up is then the cabinet's Test button and
  its down Service, each held for as long as it is pressed. The game doesn't see them; the left stick still moves.
- **Gradius IV: "RTC CHECKSUM ERROR"**: press Test.
- **Solar Assault: "EEPROM PARAMETER IS ILLIGAL"**: MAME stops there on a PC too
  ([mametesters.org 9299](https://mametesters.org/view.php?id=9299)) until Test is held through a reset. The app does it
  on the game's first start: Test held for 30 seconds, or until Cross is pressed.
- **Another game with a memory error**: Enable Test Menu on, Reset in the game menu, and hold D-pad up until the game says
  to let go.
- **Police 911, the Silent Scope games, Mocap Boxing, Thrill Drive, Racing Jam and Teraburst** ask for the operator's settings on a
  cabinet's first start: the app gives them the usual ones.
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
- **The racing wheel** rests on what [WheelSupport](https://github.com/Shadow1363/WheelSupport) (Shadow1363) and
  [VIVR](https://github.com/thenayr/vivr) (thenayr) found out, both GPL-3.0, with
  [OmniPad-PS5](https://github.com/diegobarbosaa/OmniPad-PS5) (diegobarbosaa) for USB; the wheel's commands are those of
  Linux's hid-lg4ff.
- Everything else, with its licence: [`systems/konami/THIRD-PARTY.txt`](systems/konami/THIRD-PARTY.txt).

**Made with AI.** KonamiStation was written with Anthropic's Claude, directed by JJBurtenshaw.

## Legal

GNU General Public License v3 or later ([`LICENSE`](LICENSE)). Not affiliated with Konami, Sony or the MAME team. No game is
included.
