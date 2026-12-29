# MatchOfTheDay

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
- `make` builds `build/debug/MatchOfTheDay.nex`. `make release` builds `build/release/MatchOfTheDay.nex`,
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

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How the game works

| Path | What it is | Where |
|---|---|---|
| `src/main.c` | the start, the clock, one career after the other | main memory |
| `src/gfx.c` | Layer 2, text, pictures, colours, sprites | main memory |
| `src/files.c` | the only code that reads the card: the original, our scenes, the saved game | main memory |
| `src/input.c`, `src/shared.c` | controls and pointer; what more than one bank shows | main memory |
| `src/rules/core.c`, `team.c` | numbers, records, what the player does with his men | main memory |
| `src/rules/` | the rules: season, match, market, week | bank 22 |
| `src/ui/` | the start, the desk, the office, transfers | bank 23 |
| `src/screens/` | lists and tables, team selection, schedules, highlights | bank 19 |

`src/game.h` has the page plan and the interfaces. `src/rules/rules.h` has the state by name. `docs/map.md` describes the original and all of its rules.

### Memory

The state of the game has the original's own layout. In play its first page is at address 0: `AT(address)` turns an address of the original into a pointer, for 0x5000 to 0x8FFF, and `TABLE(address)` does it for the tables and texts from 0xCE00 to 0xEDFF, which are in MMU2. No ROM is mapped then. Only `files.c` maps it, for its calls.

MMU3 is a window. Whoever needs it maps it, and nobody puts it back. `row_at()` maps it, so nothing else can be read through it while text or a picture is drawn. `highlights.c` copies a text of the 128K part before it prints it.

Banks call each other through main memory with `RULE`, `SCREEN` and `FAR`. `sp.py audit` lists those calls, because it does not see through macros: each line that it names must have one of the three. What two banks share is a variable in main memory.

All pictures are in RAM from the start. Nothing loads during play, except a saved game. The program needs 1 MB.

### Rules

- `src/rules/` changes the state and never draws. It has no hardware in it and compiles for the computer too, with `HOST`.
- The order of the calls of `chance()` and its derivatives is part of the rules.
- A comment that starts with `Fault` marks a mistake of the original that is here on purpose.
- A product is 16 bits, as in the original: use `MUL`.
- After a change, run `test/rules/rules.py` with some seeds, and `test/rules/z80.py` on the build.

### Time

The interrupt counts fiftieths of a second, at 60 Hz too: 5 of 6 frames. `frame()` waits for the next picture and sets `steps`. What moves takes `steps` steps. A pass of the highlights is 2 of them, and a man is drawn half way between two passes too.

### Picture

A screen is drawn in the hidden buffer of Layer 2. `screen_show()` fades the old one out and the new one in. After that, drawing goes to the buffer that shows.

Indexes 0 to 95 are the same on every screen. The others belong to a look: the desk with its icons and themes, the office, the studio, the pitch. `src/gfx.c` has the themes, `tools/art/palette.py` all other colours. The window of the office changes with the time of the day and the week, through its colours only.

Text is the original's font with a colour for each row of a letter. `ink` is the first of 8 colours, `shade` the colour of the shadow.

The office, the studio and the pitch cannot be in `gfx/pictures.json`: the original has them packed, or makes them from tiles. `files.c` makes their pixels from the player's file and turns over the bytes of our mask with them. `tools/scenes.py` makes those masks, and the `Makefile` puts them in the NEX.

The pointer, the icon in the hand, and the men with their shadows are sprites. The kits are one set of patterns with three palette offsets.

`tools/art/` paints everything. After a change there:

```
python3 tools/art/small.py && python3 tools/art/scenes.py && python3 tools/art/loading.py
tools/masks.py palette common art/pointer/p0.png      and the set that changed
tools/masks.py make && tools/scenes.py make
```

`gfx/pictures.json` comes from `tools/map/tables.py`.

### Sound

The original has none, so the program has none.

### Tests

`test/README.md` says what each needs and checks.
