# NigelMansellsGrandPrix

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/NigelMansellsGrandPrix.nex`. `make release` builds `build/release/NigelMansellsGrandPrix.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

## How this game works

[docs/map.md](docs/map.md) describes the original: its data, rules, view and sound. The functions of the rules name the routine of the original that they stand for.

| Where | What |
|---|---|
| `src/main.c`, `src/keys.c`, `src/card.c` | main memory: the loop, the interrupt, the keys, the saved championships in `nmgp.sav` |
| `src/rules` (bank 16) | the rules. `state.c` is in main memory, for every bank. `rules.c` has the course and the laps, `player.c` the car, `others.c` the rivals, `fuel.c` the panel's values, `radio.c` the messages and the engine's sound |
| `src/view` (bank 12) | the picture of a race: `road.c` and `dash.c` on Layer 2, `things.c` the sprites, `tiles.c` cuts them once |
| `src/front` (bank 13) | the menus and tables, and `panel.c`, the numbers and lamps of the dashboard |

`src/game.h` has the pages of the game, `src/spooge.h` those of the start-up, and `gfx/pictures.json` those of the original's data and pictures. Nothing is above page 95, so 1 MB is enough. Region `main` is the original's memory from 0x4000 on, so an address has its place in the page. The rows of the road go over the pictures of group `main` when their tiles are cut.

### Time

`time_runs` in `main.c` counts 1/600 seconds. `race_frame` runs 50 times a second, A pass of the rules starts each 55 units, the mean of the original. It has three parts (`race_part`), one in each picture, because a whole one is too long when many cars are near. The view takes the state after the last part. The drawing is between the last two of these states: `was`, `now` and `part`. A rival goes to its place by a sixteenth of the way in each picture. The stripes of the road go with the speed.

### The picture

- Two Layer 2 pictures, banks 9 and 17. `shown` says which one is on the screen.
- A row of the road, the horizon or a mirror is one copy from a wider row, by the zxnDMA. MMU0 has what is written, MMU1 what is read.
- A sprite is 4 bits. Group 0 to 7 are the rivals: the same tiles in eight paints. Each thing has its own place in pattern RAM, so no tile is missing in the busiest scene.
- Between the original's nine sizes there is one for each height, made from the next larger picture.
- The panel's text is a tilemap of 80 columns: a cell is 4 pixels wide, as in the original. A lamp is an entry of the palette.
- The needle and the bars are drawn in each picture when it is the hidden one. `needle_was` and `bars` have what each picture shows.

### Colours

`tools/art/colours.py` has the palettes. The programs beside it paint over the original's shapes and write to `art/`, which git ignores. `tools/art/all.sh` runs them, then makes the palettes and the masks that git keeps.

### Rules for a change

- A change to the rules must stay equal to the original: run `test/rules/rules.py`, then `test/rules/next.py` for what the compiler made of it. `test/README.md` has the other tests.
- `src/rules` also compiles for this computer, with `-DHOST`. It includes no header of the Next.
- An assembly routine has its C version beside it. Change both.
- No text of the original in a source file: print it by its address.
- `pic_get` writes to a `pic_t` in main memory, or in the lower half of a bank.
- An array of a bank is a `BANK_ARRAY`. `grep -rn 'WORKAROUND('` finds the code that is shaped around faults of z88dk.
