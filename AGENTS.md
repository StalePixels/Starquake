# Starquake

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
- `make` builds `build/debug/Starquake.nex`. `make release` builds `build/release/Starquake.nex`,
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

## How this game works

Read `docs/map.md` first: it has the rules of the original, and the names in the code are those of the map.

| Path | What it is |
|---|---|
| `src/main.c` | the start-up, the order of the scenes, and what the rules ask for |
| `src/rules/` | the rules, bank `rules` (16): `rules.c` a game and a pass, `room.c` a room, `beings.c` the creatures, `blob.c` BLOB and the things, `scenes.c` doors, pyramids, teleports and the core. `state.c` has their state, in main memory |
| `src/view/view.c` | bank `view` (17): the sprites, the room, the panel, and the pictures of the doors, pyramids and teleports |
| `src/front/front.c` | bank `front` (18): the menu, the keys, the report, the end and the best scores |
| `src/draw.c`, `src/draw_cell.asm`, `src/text.c` | main memory: tiles, letters and texts on Layer 2 |
| `src/sys.c`, `src/keys.c` | main memory: the interrupt, the time, bytes of the original, the keys |
| `src/wave.c`, `src/sound.c` | main memory: when the speaker of the original changes, and the samples of it |
| `src/game.h` | the state, and the calls from the rules to the rest |
| `src/parts.h` | the pages, and the calls between the parts |
| `tools/map/` | the map: `items.py` writes `map.json` and `gfx/pictures.json`, `check.py` decodes it, `dis.py` lists the original's code to `build/map/` |
| `tools/art/` | the programs that paint. `look.py` has all colours, `all.sh` runs everything from the map to the masks, `sheet.py` shows pictures beside the original's |

### The rules

`src/rules/` is portable C. It never draws. It runs a whole game in one call, and calls out: `show_frame` for each pass, `show_room`, `show_panel`, `show_noise`, `show_scene`, `keys_read`, `clock_now`, `key_typed`, and `o8` for a byte of the original. So `test/rules/` can compile it on another computer and run it beside the original's own code. `HOST` is defined there.

The faults of the original are kept, with a comment at each.

An address of the original is the name of a picture (`PIC_` in `game.h`). `cast_of` in the view turns it into a sprite.

### Time

A pass is 1/50 second. `tick_wait` waits for the next one. At 60 Hz it lets one of six frames go by. `show_noise` waits as long as the original stops for the noise, from `noise_time`.

### The picture

- **Layer 2** is 256 x 192 with two screens, bank 9 and bank 22. A new room is drawn on the one that does not show. During play, only what changes goes on the one that shows.
- **A room** is a picture from `data/back.bin`, and the 48 tiles of the rules over it. Index 0xE3 lets the picture behind through.
- **The colours of a tile** are shades: 16 indexes for each colour of the Spectrum, at 16 times its number. Where the original takes a colour by chance, the art has the shades of 2, and `cell_send` moves them with a table (`lut`). 0x80 to 0x9F are the colours behind the room, others for each of the five parts of the planet (`zone_of`).
- **Sprites** have all that moves or can be taken, also in the panel. They have 4 bits a pixel. All patterns are in the hardware from the start. Creatures and things are painted in the colours of group 2, and the group of the sprite gives the colour. Index 3 of a group is what is not there.
- The interrupt sends the attributes, 5 bytes for each sprite.

### The sound

`wave_next` gives the time to the next change of the speaker, for a noise or a tune. `sound_fill` turns that into a level for each video line, in a ring. The interrupt writes a frame of levels into the copper's list, and the copper writes one to the DAC at each line.

### Memory

| Pages | What |
|---|---|
| 32 to 37 | the banks `rules`, `view`, `front` |
| 43 | arrays, at 0x2000 after the start-up: the ring of the sound, `lut`, the sprite list, the places of the tiles |
| 44 to 49 | the second screen of Layer 2 |
| 50 to 55 | the original's memory from 0x4000 |
| 56 to 69 | the finished pictures |
| 70 to 92 | `data/back.bin` |

MMU2 and MMU3 are windows. A function maps what it uses and does not put it back. `o8` changes MMU3. The interrupt uses neither. After the start-up nothing is read from the card, and page 43 is where the ROM was: a call that needs the ROM or a file cannot work then.

`data/back.bin` and `data/zones.bin` are this game's own pictures and their colours. `tools/art/back.py` makes them, and the `Makefile` puts them in the NEX behind the program.

Put an array of a bank behind a pointer, with `BANK_ARRAY` or `BANK_TABLE` of `src/bank.h`, at file level.
