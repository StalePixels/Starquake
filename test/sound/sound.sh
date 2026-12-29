#!/bin/sh
# Compares src/wave.c with the original's sound loops. STARQUAKE_ROMS is the folder with MAME's ROM set `spectrum`.
set -e
cd "$(dirname "$0")/../.."
[ -n "$STARQUAKE_ROMS" ] || { echo "STARQUAKE_ROMS: the folder that has the spectrum ROM set of MAME"; exit 1; }
mkdir -p build/test
unzip -o -q "$STARQUAKE_ROMS/spectrum.zip" spectrum.rom -d build/test
cc -DHOST -O2 -Wall -o build/test/sound test/sound/compare.c test/rules/z80.c src/wave.c
build/test/sound build/test/spectrum.rom original/STARQUAK.TAP
