# Tests

They compare numbers, and make no sound. The tape must be in `original/`. Results go to `build/test/`.

| Variable | |
|---|---|
| `STARQUAKE_ROMS` | the folder of MAME's ROM sets, with `spectrum` |
| `STARQUAKE_BUILD` | another folder that has a NEX, with its map in `tmp/` |
| `STARQUAKE_HARNESS` | the folder of pinesy-harness, which starts NextZXOS from a copy of an SD card image |

| Test | Needs | What it compares |
|---|---|---|
| `rules/rules.py` | ROMS | `src/rules`, compiled for this computer, with the original's own code, side by side: the whole state at each pass, each noise and each new room. The keys are random. `-s` adds checks of memory |
| `sound/sound.sh` | ROMS | `src/wave.c` with the original's three sound loops: each change of the speaker |
| `next/play.py` | HARNESS | the program on the Next, with random keys, and the same rules on this computer with the same keys and clock. It counts passes that are longer than a frame. `-r` takes the release build, `-60` a video of 60 Hz, `-w` the busiest scene |
| `next/sound.py` | HARNESS, numpy | a recording of the tune of the menu with the times of the original's speaker. The recording goes to a file, and nothing plays |
| `next/scenes.py` | HARNESS | the menu, a room, each panel, the core and the end, as snapshots to look at. It checks that the program goes through all of them |

`rules/z80.c` is a small Z80 with the time of each instruction. `rules/compare.c` starts the original in it, in the room that it is given.

After a change of the rules run `rules.py`, of the sound `sound.sh` and `sound.py`, of anything in `src/view` or `src/main.c` `play.py`. Build first: the tests in `next/` take what is in `build/`, or in `STARQUAKE_BUILD`.
