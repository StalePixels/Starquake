# The original: Starquake, 48K

`STARQUAK.TAP`, 56203 bytes, CRC32 0x16E3E1B2. `tools/map/map.json` has every byte of it as an item. `tools/map/items.py` writes that file and `gfx/pictures.json`. `tools/map/check.py` decodes each item into `build/map/`, and stops when a table leads to nothing or two items overlap. `tools/map/dis.py` lists the code. Numbers with 0x are addresses in the memory of the running original.

## The tape

| Block | Data in the file | What |
|---|---|---|
| 1, 2 | 3:17, 24:64 | the header and the BASIC loader: a clear below 24103, the screen, then the code |
| 3, 4 | 92:17, 113:6912 | the loading screen |
| 5, 6 | 7029:17, 7050:49152 | the whole memory from 0x4000 |

The offset of an address is 7050 + address - 0x4000. Nothing is packed or scrambled. The block loads over the stack, so the ROM's loader returns to 0x5E24, which is the start. The screen in the big block is not used.

## Time

One pass of the main loop (0xA523) is one frame of 50 Hz: the program waits for the interrupt in each pass. Only the noises (0xD7C0) stop it for longer.

## Rooms

The planet has 512 rooms, 16 in a row. Room `r` has 12 bytes at 0x7530 + 12r: 3 rows of 4 blocks. A block has 4 tiles at 0x9840 + 4 times its number: upper left, upper right, lower left, lower right is the order in memory of right-to-left drawing, that is lower right, lower left, upper right, upper left. A tile is placed on a grid of 4 x 3 characters, from character row 6, but its picture can be up to 8 x 6 characters and covers its neighbours. They are drawn in the order of the table.

Tile `t` has a pointer at 0xEB23 + 2t, to 6 bytes with a bit for each character of the 8 x 6 that it has. After them come 8 bytes of pixels for each character. In front of the pointer are the attributes, the first character's last. In an attribute, 0x36 in the low six bits is the colour of the tile, and 0 is an ink by chance.

The byte at 0x9740 + t is the kind of the tile. The low four bits are a place in it: column, then row.

| High bits | What |
|---|---|
| 1 to 4 | from here on tiles have colour 1 to 4 of the room |
| 5 | an arrow of a lift |
| 6 | spikes: object 6 |
| 7 | a zapper |
| 8 | a pipe, with a creature that goes from side to side |
| 9 | a place where a thing can be |
| 11 | a door that needs the key: object 11 |
| 0, 12 to 15 | object with that number |

An attribute below 0x40 is solid. 0x64 is the inside of a lift.

The random numbers start again for each room, from the address and the first byte of its data, so a room looks the same each time. Its four colours are different ones of 2, 3, 5, 6 and 7.

## Random numbers

0xDAC6. Three words, a at 0xDAC0, b at 0xDAC2, c at 0xDAC4:

- a = a + (a with its bytes changed over) + 0x29 + b, each time
- b = 17b + 0xC5 + c, each 5th time
- c = 2(2c + a) + 0x4BBB, each 11th time of b

The game takes its first word from the clock of the machine, and each room, when it is ready, takes the clock since the start of the game.

## BLOB

x is from the left, y from the bottom: the top line of a picture is 191 - y. State from 0xDD1D.

- **Walk:** 2 pixels in a pass. The picture changes every third pass. A turn has three pictures between left and right. Each step has a noise, 20 and 21 in turn.
- **Fall:** the table at 0xC751 has the pixels for each pass, 1 to 4. The first and the last pass of a fall have a sound.
- **Platforms:** the down key alone lays one, once for each press, and takes 2 from its power. It is under BLOB when there is room, or BLOB goes up a row. There are at most 12. One of the 12 has its turn in each pass, and when its count of 5 to 8 is below 4 it loses one of its four parts.
- **Lifts:** at a multiple of 32 plus 8 across, with 0x64 at its middle, BLOB goes up 2 pixels in a pass until the walls end.
- **The pad:** BLOB gets on where a pad is, with the up key, and off in the same way. On it, it goes 2 pixels in each direction, also up and down.
- **The shot:** left or right, three times 2 pixels in a pass. From the pad it goes 8 pixels in a pass in up to two directions and comes back from one wall. A shot takes 1 of the laser, and there is one at a time.
- **Edges:** at x 0xF0 or 0 with the key held, below y 14 (22 on the pad), and from y 0x90 on, BLOB is in the next room.
- **Energy:** 4 less each 120 counts. A pass counts 1, and a harmless creature that touches BLOB counts 10 for each quarter pass.

A life ends with no energy, on spikes, in a zapper, on the thing of a pipe, or on creature 2. BLOB comes back where it is, or where it came into the room when it was spikes or a pipe. The energy is then full, and the platforms have at least 8. There are 4 lives.

## Creatures

Four in a room, from 0xDD38, 32 bytes each. On a pad there are three. A pass has four parts, and a creature moves every 4 to 8 parts, 1 or 2 pixels each way.

A new one takes four random bytes. For the room, masks say which bits are the same for all four, so a room has one kind, or a mixture. The bytes give the picture (15 kinds), the colour, how often it moves, how often it turns, and how it turns:

| Kind | How it turns |
|---|---|
| 0 | only at walls, on a slope |
| 1, 2 | a direction of the table at 0xA2B9, by chance |
| 3 | the same, sometimes flatter or steeper |
| 4 | to BLOB |
| 5 | rests, goes to BLOB, or as kind 3. Creature 2 is always this kind |
| 6 | the thing on a pipe |

It is born at a place of air: 16 turns of its count with one picture, then it is there. A hit makes it a burst for 8 turns, for 20 points for each 256 bytes that its picture is above 0xAE00. Then another one is born, or none, by a chance that the room has.

The creatures of the room before this one wait for 180 passes. Who comes back in that time finds them as they were.

## Things

45 records of 4 bytes at 0x94E8: column with the colour in bits 5 to 7, row with bit 8 of the room in bit 7, room, and number. Row 0 is a thing in a room where BLOB has not been: it gets a place when BLOB comes in. Rows 1 to 5 are the places that BLOB carries, 1 just taken. Row 0x32 is dropped.

A picture of a thing has 32 bytes at 0x9088 + 32 times its number: 2 x 2 characters.

| Number | What |
|---|---|
| 0 to 8 | the nine parts of the core |
| 9 to 13 | cards with 0, 1, 2, 4, 8 |
| 14 | a card for any number |
| 15 | the pass: opens all, and stays |
| 16 | the key: opens the thin doors, and stays |
| 17 to 23 | energy 32, energy 96, energy 64, platforms 50, laser 32, laser 60, and what is needed most |
| 24 | a life |
| 25 | a pyramid |
| 26 to 34 | other things that the core can need |

The up key takes a thing, or puts down the oldest one. BLOB carries four. Taking a fifth puts the oldest down, if the room has fewer than four things.

In two of three rooms, a gift (17 to 25) is there until BLOB takes it.

## The core

Room 199. At the start, five of its nine places need one of numbers 9 to 13 or 26 to 34, and four need the part that belongs there. Eighteen of the things in the world are chosen from what it needs. Each thing goes to one of two rooms (0x5E2C), the pass and the key to one of four (0x5E50).

In the core, each carried thing that fits goes in, for 10000 points. After each second one a guardian appears in the core. The fifth ends the game: the planet is whole.

## Doors, pyramids, teleports

A lock shows 3 numbers at a door and 2 at a pyramid, worked out from the room and the start of the game. The cards that BLOB carries open them. A pyramid then gives one of four missing parts for a thing that BLOB carries. The 15 teleports have names of five letters at 0xD036, each with its room.

## Score

Six digits at 0xD413. A new room is 250. At the end come 1000 more, the last three digits are random ones, and the adventure score is the rooms seen times 50 / 256.

## Sounds

**The voice** (0xA57B) goes on during play, a tone for each pass in what is left of the frame. 16 sounds of 4 bytes at 0xA607: passes and speed, start, step, and a number that mixes with the tone. A new sound at 0xA41B starts at once, one at 0xA41C when it is quiet.

**The noises** (0xD7C0) stop the game. 23 of 5 bytes at 0xD839: `first`, `last`, `step`, `turn`, `flags`. h goes from first to last, b down from h by step, and each delay is (h AND b) XOR turn.

**The tunes** (0xD9DE) are five, from the table at 0x65F6: a tempo, then a byte for each note, pitch in bits 0 to 4 and length in bits 5 to 7, to a 0. Each note is two delays in turn, one that gets shorter and one that gets longer, so its sound changes while it lasts.

`src/wave.c` has the exact times.

## Screens

The menu, the choice of keys, the report before a game, the end, the best eight scores and the names are texts in the code, each after a call of 0xD3C1, with the control codes of the Spectrum. The font is at 0xACD4 less 256. A, S, D, F and G together give a game up.

## Faults that stay

- When the thing on a pipe chooses its direction, no creature after it moves in that pass.
- Creatures look for a lift one row too high.
- After a thing goes into the core, its place in the pocket counts as part 0, which then can go in for nothing.
- A thing with number 0 is not offered at a pyramid when something else is there.
- In the burst when BLOB dies, the four parts have no direction of their own.
- When BLOB dies in the core on the last life, the original runs into its own data. Here the game ends.
