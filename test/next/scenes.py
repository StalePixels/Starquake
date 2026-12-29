#!/usr/bin/env python3
"""Goes through the scenes of the game on the Next, and makes a sheet of pictures
to look at: build/test/scenes-TOUR.png.

usage: scenes.py [-r] [front | rooms | doors | core | dead | shots ...]
STARQUAKE_HARNESS is the folder of pinesy-harness. -r takes the release build.
"""
import glob
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from PIL import Image, ImageDraw

from play import BUILD, HARNESS, HERE, OUT, ROOT, RUNS, scenario

sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import MEM  # noqa: E402

LENGTH = {'front': 75, 'rooms': 60, 'doors': 110, 'core': 130, 'dead': 90, 'shots': 60}


def kinds(room):
    """The objects that a room has, by the kinds of its tiles."""
    return {MEM[0x9740 + MEM[0x9840 + 4 * MEM[0x7530 + 12 * room + b] + k]] for b in range(12) for k in range(4)}


def room_with(test, first=20):
    return next(r for r in range(first, 512) if r & 15 and any(k and test(k) for k in kinds(r)))


def run(tour):
    log, scn = os.path.join(OUT, 'scenes-%s.log' % tour), os.path.join(OUT, 'scenes-%s.scn' % tour)
    scenario(scn, 'seconds %d\ntimeout 110\n' % LENGTH[tour])
    if os.path.exists(log):
        os.remove(log)
    port = MEM[0xD03B] | MEM[0xD03C] << 8
    env = dict(os.environ, SQ_MAP=os.path.join(BUILD, 'tmp', 'Starquake.map'), SQ_OUT=log, SQ_TOUR=tour,
               SQ_DOOR=str(room_with(lambda k: k < 16)), SQ_PORT=str(port), SQ_NAME=MEM[0xD03D:0xD042].decode(), SQ_GIFT='40', PINESY_HARNESS_RUNS=RUNS,
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'scenes.lua'))
    r = subprocess.run([os.path.join(HARNESS, 'run.py'), scn], env=env, capture_output=True, text=True)
    text = open(log).read() if os.path.exists(log) else r.stdout[-400:]
    names = [l.split()[1] for l in text.splitlines() if l.startswith('snap')]
    folder = os.path.join(RUNS, 'scenes-' + tour, 'latest', 'snap')
    shots = sorted(glob.glob(os.path.join(folder, '**', '*.png'), recursive=True), key=os.path.getmtime)[:len(names)]
    if shots:
        sheet = Image.new('RGB', (3 * 520, (len(shots) + 2) // 3 * 404))
        for n, s in enumerate(shots):
            im = Image.open(s).convert('RGB')           # 720 x 288: pixels are half as high as they should be
            im = im.crop((96, 48, 608, 240)).resize((512, 384), 0)
            ImageDraw.Draw(im).text((4, 372), names[n], fill=(255, 255, 0))
            sheet.paste(im, (n % 3 * 520, n // 3 * 404))
        sheet.save(os.path.join(OUT, 'scenes-%s.png' % tour))
    return tour, 'END' in text, text


if __name__ == '__main__':
    tours = [a for a in sys.argv[1:] if a[0] != '-'] or [t for t in LENGTH if t != 'shots']
    with ThreadPoolExecutor(2) as pool:
        results = list(pool.map(run, tours))
    for tour, ok, text in results:
        print('ok    ' if ok else 'FAIL  ', tour, '' if ok else text)
    sys.exit(not all(ok for _, ok, _ in results))
