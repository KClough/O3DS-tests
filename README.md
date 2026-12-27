# Old 3DS test builds

Test versions of 23 New 3DS ports. They write a log that shows whether each game can run on an original 3DS, 3DS XL or 2DS, and with which settings.

**None of them has run on a real console yet.** Many will be too slow, and some may stop or crash. That's useful too: the log says why.

**No game data is included.** You need your own copy of each game.

## You need

- an original 3DS, 3DS XL or 2DS with custom firmware (Luma3DS) and FBI
- `/3ds/dspfirm.cdc` on the SD card for sound (made once with the DSP1 app)
- your own files for the games you want to test. One game's log is already a help.

## Start with these

| Game | Download | Your own files | Folder on the SD card | Pictures a second in the emulator |
|---|---|---|---|---|
| Descent | [descent1-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/descent1-o3ds.cia) | `descent.hog`, `descent.pig` | `/3ds/D1/` | 23-30 |
| Descent II | [descent2-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/descent2-o3ds.cia) | `descent2.hog`, `descent2.ham`, `descent2.s11`, `descent2.s22`, all `.pig` files | `/3ds/D2/` | 30 |
| WipEout | [wipeout-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/wipeout-o3ds.cia) | the US PS1 disc's `WIPEOUT` folder (see below) | `/3ds/wipeout/` | 48-60 |
| Quake | [ctrquake-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/ctrquake-o3ds.cia) | `pak0.pak` (and `pak1.pak`) | `/3ds/ctrQuake/id1/` | 70 |
| Quake II | [quake2-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/quake2-o3ds.cia) | `pak0.pak` (and `pak1`, `pak2`) | `/3ds/quake2/baseq2/` | 38-50 |
| Lucky & Wild | [luckywld-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/luckywld-o3ds.cia) | `luckywld.zip`, `namcoc68.zip` | `/3ds/luckywld/` | 40-54 |

## Then these, if you own them

| Game | Download | Your own files | Folder on the SD card | Pictures a second in the emulator |
|---|---|---|---|---|
| Ridge Racer Type 4 | [r4-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/r4-o3ds.cia) | `R4 - Ridge Racer Type 4 (USA).cue` and `.bin` (SLUS-00797, one track) | `/roms/psx/` | 18-21 |
| WipEout XL | [wipeoutxl-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/wipeoutxl-o3ds.cia) | `Wipeout XL (USA).cue` (this exact name) and its `.bin` (SCUS-94351) | `/3ds/wipeoutxl/` | 18-22 |
| WipEout 3 Special Edition | [ship3out-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/ship3out-o3ds.cia) | `wipeout3se.cue` + `.bin` (SCES-02845) and `disc.txt` (see below) | `/3ds/ship3out/` | run 1: 1, run 2: 17 |
| Road Rash: Jailbreak | [roadrash-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/roadrash-o3ds.cia) | the US disc as one file, `rrj.bin` (SLUS-01053) | `/3ds/rrj/` | 13-16 |
| Duke Nukem 3D | [duke3d-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/duke3d-o3ds.cia) | `DUKE3D.GRP` | `/3ds/eduke32/` | run 1: 9, run 2: 24-39 |
| Doom | [crispydoom-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/crispydoom-o3ds.cia) | `doom.wad` or `doom2.wad` | `/3ds/crispy-doom/` | run 1: none yet after 45 s, run 3: 22-35 |
| Steel Gunner | [sgunner-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/sgunner-o3ds.cia) | `sgunner.zip`, `namcoc65.zip` | `/3ds/sgunner/` | 16-43 |
| Steel Gunner 2 | [sgunner2-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/sgunner2-o3ds.cia) | `sgunner2.zip`, `namcoc68.zip` | `/3ds/sgunner2/` | 13-15 |
| Burning Force | [burnforc-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/burnforc-o3ds.cia) | `burnforc.zip`, `namcoc65.zip`, `ordyne.zip` | `/3ds/burnforc/` | 15-16 |
| Space Gun | [spacegun-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/spacegun-o3ds.cia) | `spacegun.zip` | `/3ds/spacegun/` | 14-16 |
| Chase H.Q. | [chasehq-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/chasehq-o3ds.cia) | `chasehq.zip` | `/3ds/taitoz/` | 14-16 |
| S.C.I. | [sci-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/sci-o3ds.cia) | `sci.zip` | `/3ds/taitoz/` | 14-16 |
| Operation Thunderbolt | [othunder-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/othunder-o3ds.cia) | `othunder.zip` | `/3ds/othunder/` | 15-16 |
| Battle Shark | [bshark-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/bshark-o3ds.cia) | `bsharkj.zip` | `/3ds/bshark/` | 13-15 |
| Night Striker | [nightstr-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/nightstr-o3ds.cia) | `nightstr.zip` | `/3ds/taitoz/` | 14-17 |
| Aqua Jack | [aquajack-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/aquajack-o3ds.cia) | `aquajack.zip` | `/3ds/aquajack/` | 12-14 |
| Super Chase | [superchase-o3ds.cia](https://github.com/KClough/O3DS-tests/releases/download/v1/superchase-o3ds.cia) | `superchs.zip` | `/3ds/superchase/` | run 2 only: 9-14 |

The last column is run 1 in the Azahar emulator set to an original 3DS, over a short stretch, unless it says otherwise. Expect a real console to be slower.

Run 2 moves some of the work to the second processor core. In the emulator that helps many of these games a lot: Ridge Racer Type 4 went from about 20 pictures a second to 30. The emulator is not reliable for that core, so **run 2 on a real console is the most useful result**.

All the CIAs in one place: [release v1](https://github.com/KClough/O3DS-tests/releases/tag/v1).

## How to test

1. Copy the `.cia` files of your games to the SD card and install them with FBI. They show up as separate titles and replace nothing.
2. Copy your game files to the folders above. Arcade games use MAME sets; leave them zipped.
3. Start a game. The bottom screen shows a menu.
4. The first time, in one game only: press X for the system check (10 seconds).
5. Press A to start the marked run. Some games take a minute to load. Ridge Racer Type 4 takes longer, because it first translates the code from your disc.
6. Play a real level or race for about 3 minutes, half of it with the 3D slider down and half with it up. (A 2DS has no slider: just play.)
7. Press HOME, close the game and start it again for the next run. There are 1 to 3 runs per game, and finished ones show `[done]`.

If the picture hardly moves for a minute, close the game and go on with the next run. If it freezes completely, hold POWER until the console is off.

## What to send back

- the whole folder `/o3ds-test/` from the SD card (small text files)
- if you got a crash screen with white text: a photo of it, and the folder `/luma/dumps/arm11/` if there is one
- which console you have (3DS, 3DS XL or 2DS)
- one line per game: did it look and sound right, and was it playable?

You can send it to the person who gave you this link, or attach it as a zip to a [new issue](https://github.com/KClough/O3DS-tests/issues/new).

## Notes on some files

- **WipEout:** the folder's `common`, `sound`, `textures`, `track01` and so on, with all names in lower case. In `common` it also needs `leeg.prm`, `leeg.cmp`, `msdos.prm` and `msdos.cmp` from the PC version.
- **WipEout 3 Special Edition:** `disc.txt` holds one line: `sdmc:/3ds/ship3out/wipeout3se.cue`
- **Ridge Racer Type 4:** if the disc is somewhere else, write the CUE's full path in `/3ds/r4native/disc.txt`.
- **If you already play one of these ports:** the test runs change a few settings files. Your own file is kept beside it with `.before-o3ds` at the end. Rename it back afterwards.

## Not here

- **Sega Rally:** needs more memory than an original 3DS has.
- **Omega Boost:** its program contains translated game code, so it can't be shared.

## Source

Each game is linked with the logger in [logger/](logger/), which leaves the game's own source as it is. `build.sh` and `cia.sh` are the scripts used here; they expect my folder layout.

| Game | Source | Changes for the test |
|---|---|---|
| Descent, Descent II | [DXX-3DS at 416072d](https://github.com/KClough/DXX-3DS/tree/416072d) | none |
| WipEout | [wipeout-rewrite at 5609cfb](https://github.com/KClough/wipeout-rewrite/tree/5609cfb) | none |
| WipEout XL | [wipeout-xl-rewrite at ea90f59](https://github.com/KClough/wipeout-xl-rewrite/tree/ea90f59) | [patch](patches/wipeoutxl.patch) |
| WipEout 3 Special Edition | [ship3out at e40c007](https://github.com/KClough/ship3out/tree/e40c007) | [patch](patches/ship3out.patch) |
| Quake | [ctrQuake at a661503](https://github.com/KClough/ctrQuake/tree/a661503) | none |
| Quake II | [Quake2CTR at 08deff0](https://github.com/KClough/Quake2CTR/tree/08deff0) | [patch](patches/quake2.patch) |
| Doom | [crispy-doom at e989585c](https://github.com/KClough/crispy-doom/tree/e989585c) | [patch](patches/crispydoom.patch) |
| Duke Nukem 3D | [NBlood at 3a21fb177](https://github.com/KClough/NBlood/tree/3a21fb177) | [patch](patches/duke3d.patch) |
| Road Rash: Jailbreak | [roadrash-jailbreak-decomp at 08a212c](https://github.com/KClough/roadrash-jailbreak-decomp/tree/08a212c) | [patch](patches/roadrash.patch) |
| Ridge Racer Type 4 | [ridge-racer-type-4-3ds at 823ac8a](https://github.com/KClough/ridge-racer-type-4-3ds/tree/823ac8a) | none |
| Steel Gunner 1 and 2, Burning Force, Lucky & Wild | [Lucky-and-Wild-Reloaded-HD at c44783b](https://github.com/KClough/Lucky-and-Wild-Reloaded-HD/tree/c44783b) | none |
| Chase H.Q., S.C.I. | [taito-z-3ds](https://github.com/KClough/taito-z-3ds) | test copies, interpreter only |
| Space Gun | [space-gun-3ds](https://github.com/KClough/space-gun-3ds) | test copy, interpreter only |
| Operation Thunderbolt | [operation-thunderbolt-3ds](https://github.com/KClough/operation-thunderbolt-3ds) | test copy, interpreter only |
| Battle Shark | [battle-shark-3ds](https://github.com/KClough/battle-shark-3ds) | test copy, interpreter only |
| Super Chase | [super-chase-3ds](https://github.com/KClough/super-chase-3ds) | [script](tools/patch_superchase.py): interpreter only |
| Night Striker, Aqua Jack | not public yet; the same family as taito-z-3ds and its [credits and licences](https://github.com/KClough/taito-z-3ds/blob/main/NOTICE.md) | interpreter only |

The logger and the scripts here are under the [MIT licence](LICENSE). Each game keeps the licence and credits of its own repository. This is an unofficial fan project, not connected to the games' owners.
