#!/bin/sh
# Everything from the map to the masks. The original must be in original/.
set -e
cd "$(dirname "$0")/../.."
python3 tools/map/items.py
python3 tools/map/check.py
python3 tools/art/rooms.py
python3 tools/art/cast.py
python3 tools/art/loading.py
python3 tools/art/back.py
tools/masks.py palette world art/rooms/t00.png
tools/masks.py palette cast art/cast/pad.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
tools/masks.py check
