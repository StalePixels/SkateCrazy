# SkateCrazy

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
- `make` builds `build/debug/SkateCrazy.nex`. `make release` builds `build/release/SkateCrazy.nex`,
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
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `src/spooge.h` has the pages of the start-up,
`src/game/pages.h` those of the game, and `tools/map/tables.py` gives out the
pages of the original's data and pictures. The game fits in 1 MB.

## How the game works

`docs/map.md` says how the original behaves. It is the reference for the rules.
The engine is not a translation of the original's code, and nothing runs that code.

| Where | What |
|---|---|
| `src/game/`, main memory | the flow of the game (`game.c`), time and keys (`machine.c`), sound (`sound.c`), letters and colours (`text.c`), the calls into the banks (`start.c`), and all that the banks share (`game.h`) |
| `src/rules/`, bank 16 | the rules of the course. They draw nothing |
| `src/view/`, bank 17 | the course on Layer 2, the sprites, the panel and the backdrop |
| `src/front/`, bank 18 | the screens of text |
| `src/scenes/`, bank 19 | `data/scenes.bin`, the backdrops |

**Time.** A pass of the rules is 6 fiftieths of a second. `game.c` counts it in 36
parts, 6 for a frame at 50 Hz and 5 at 60 Hz. The rules of a pass run in two
halves, `R_BEGIN` and `R_END`, in the last two frames of the pass before, so that
each frame has time for its picture. `rules_begin` takes the stick. In the frame
before them, in a jump from a spring, `stick_turns` looks for a turn of the stick, for as long as the
original does.

**State.** After `R_END` the rules write a `shot_t`, and the panel's numbers. The
view has the last two shots, and draws each picture between them. A tile that
changes shows at the end of the way to its shot.

**The screen.** `src/view/inside.h` has the plan. Layer 2 is a ring of 16 columns
that NextReg 0x16 scrolls, so a pass draws one new column at most. Air is
transparent and shows the backdrop on the tilemap, which the copper scrolls at a
quarter of the speed. A tile in front of the skater has its colours in the upper
half of the palette, where each colour has the priority bit. All that moves is in
4-bit sprites. A thing that the ground hides in part gets a pattern of its own,
with the lower rows empty.

**MMU.** Slots 0 and 1 are windows (`WIN_TO`, `WIN_FROM`). Each function maps what
it needs and leaves it. `rom_back` puts the ROM there again before a load. While
the rules run, slot 0 has `PAGE_COURSE`, with the map and the pixels of the
ground. The interrupt uses main memory only.

**The original's faults that the rules keep** have a comment at their place. Two
things are different on purpose: the smoke of a can is no ground, and a skater
who has no ground in his last 30 places loses the life, where the original waits
for keys without end.

## Pictures

`tools/art/all.sh` paints every picture from the player's file, and makes the
palettes and the masks. `tools/art/paint.py` has the materials of each tile,
`skater.py` the skater, `screens.py` the loading screen and the ending,
`scenes.py` the backdrops, which are drawn from nothing, and `palette.py` the
colours. Change a picture there, not in `art/`.

A sprite picture has all its colours in one set of 16, and none at colour 3 of the
set. In the world's colours, index 99 stays free.

## Rules for a change

- A change of `src/rules/` must pass `test/rules/many.sh`, and `test/next/same.py`
  on the release build: zsdcc can make other code than the computer's compiler.
- Keep the time: `test/next/time.plan.lua` finds a frame with no picture.
- Test the release build. It takes several minutes to compile.
- `test/README.md` says how to run the tests.
