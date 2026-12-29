# Starquake

BLOB has crashed on a planet with a core that is about to burst. Find the missing parts, carry them to the core, and put it together again.

This is an enhancer for the ZX Spectrum Next, made with [SPO/OGE](https://github.com/StalePixels/SPOOGE): a new engine that plays your own copy of the Spectrum game of 1985, with 256-colour rooms, hardware sprites and landscapes behind the caves. The rules, the rooms, the texts and the sounds are those of the original, and they come from your file when the game starts. Nothing of the original is in this program.

<img src="docs/screenshots/pad.png" width="256" height="192" alt="BLOB flies past a lift on a hover pad and shoots"> <img src="docs/screenshots/altar.png" width="256" height="192" alt="BLOB on an altar with a green idol"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The menu with the choice of controls">

## Get the game

The game is on SPUN, the Next's package manager: [Starquake Enhancer](https://spun.nextbestnetwork.com/catalogue/ypyxzc). On a Next with SPUN:

```
.spun get ypyxzc
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/ypyxzc/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/starquake](https://www.stalepixels.com/dev/spooge/starquake/).

## What you need

- A ZX Spectrum Next, or an emulator that starts NextZXOS from an SD card.
- `Starquake.nex`.
- The original, `STARQUAK.TAP`, 56203 bytes, in the same folder. When it is not there, the program gets it from the NBN server by WiFi, and keeps it.

Open `Starquake.nex` in the Browser, or type `.nexload Starquake.nex` in its folder.

## Controls

The menu has a Kempston joystick, the cursor keys, a Sinclair joystick, the keys O, P, A, Q and M, and keys of your own.

| | Keys | What it does |
|---|---|---|
| Left, right | O, P | walk, or fly on a pad |
| Down | A | lay a platform under BLOB; down on a pad |
| Up | Q | take or put down a thing, get on a pad or off it, use a pyramid; up on a pad |
| Fire | M | shoot |
| Pause | SPACE | any other key goes on |
| Give up | A, S, D, F and G together | |

A key is taken once for each press. BLOB carries four things. A fifth one puts the oldest down.

## Build

You need git, GNU make, Python 3.9 or later and Docker.

```
git submodule update --init
make release
```

The program is `build/release/Starquake.nex`. The build does not need the original.

[AGENTS.md](AGENTS.md) explains how the program works, [docs/map.md](docs/map.md) what is in the original, and [test/README.md](test/README.md) the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).

Starquake is a game by Stephen Crow, published by Bubble Bus. It belongs to its owners.
