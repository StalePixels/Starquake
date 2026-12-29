#!/usr/bin/env python3
"""Sheets to look at, in build/art/: each picture beside the original's.

usage: sheet.py rooms | cast | world [ROOM ...]
"""
import os
import sys

from PIL import Image

from look import CHANCE, CLEAR, MEM, ROOT, Tile, cast, rgb, world

OUT = os.path.join(ROOT, 'build', 'art')
INKS = [(0, 0, 0), (0, 0, 255), (255, 0, 0), (255, 0, 255), (0, 255, 0), (0, 255, 255), (255, 255, 0), (255, 255, 255)]


def art(name):
    return Image.open(os.path.join(ROOT, 'art', name + '.png'))


def tile_image(t, colour, chance, back=None):
    """A tile in its colours, as the program draws it."""
    im = back or Image.new('RGB', (64, 48), (24, 24, 40))
    if not t.cells:
        return im
    p = art('%s/t%02x' % ('rooms' if t.t < 0x5B else 'frame', t.t)).load()
    pal = [rgb(c) for c in world()]
    for k, (c, r) in enumerate(t.cells):
        low = t.attribute[c, r] & 63
        move = 16 * ((colour if low == 54 else chance) - CHANCE) if low in (0, 54) else 0
        for y in range(8):
            for x in range(8):
                v = p[x, 8 * k + y]
                if v != CLEAR:
                    im.putpixel((8 * c + x, 8 * r + y), pal[v + move])
    return im


def rooms():
    ids = [n for n in range(0x5B) if Tile(n).cells] + list(range(0x88, 0x98))
    S = Image.new('RGB', (12 * 134, (len(ids) + 11) // 12 * 52), (90, 90, 90))
    for i, n in enumerate(ids):
        t = Tile(n)
        x, y = i % 12 * 134, i // 12 * 52
        o = Image.new('RGB', (64, 48), (24, 24, 40))
        for (px, py), on in t.ink.items():
            a = t.attribute[px >> 3, py >> 3]
            o.putpixel((px, py), (INKS[a & 7] if a & 63 not in (0, 54) else (255, 200, 100)) if on else INKS[a >> 3 & 7] if a & 63 != 54 else INKS[0])
        S.paste(o, (x, y))
        S.paste(tile_image(t, 2 + i % 6, 2 + i % 6), (x + 66, y))
    S.save(os.path.join(OUT, 'rooms.png'))


def pictures():
    names = [g + '/' + f[:-4] for g in ('cast', 'things', 'bits') for f in sorted(os.listdir(os.path.join(ROOT, 'art', g)))]
    pal = [rgb(c) for c in cast()]
    S = Image.new('RGB', (10 * 54, (len(names) + 9) // 10 * 20), (90, 90, 90))
    for i, n in enumerate(names):
        im = art(n)
        w, h = im.size
        x0, y0 = i % 10 * 54, i // 10 * 20
        for y in range(h):
            for x in range(w):
                v = im.getpixel((x, y))
                px, py = (x + 8 * (y >> 3 & 1), y % 8 + 8 * (y >> 4)) if w == 8 else (x, y)
                S.putpixel((x0 + 26 + px, y0 + py), (24, 24, 40) if v == CLEAR else pal[v])
        a = next(p for p in PICS if p['id'] == n)
        a = int(a['address'], 16)
        for y in range(h):
            for x in range(w):
                px, py = (x + 8 * (y >> 3 & 1), y % 8 + 8 * (y >> 4)) if w == 8 else (x, y)
                S.putpixel((x0 + px, y0 + py), (255, 255, 255) if MEM[a + y * w // 8 + x // 8] << (x & 7) & 128 else (0, 0, 0))
    S.resize((S.width * 3, S.height * 3), 0).save(os.path.join(OUT, 'cast.png'))


if __name__ == '__main__':
    import json
    PICS = json.load(open(os.path.join(ROOT, 'gfx', 'pictures.json')))['pictures']
    os.makedirs(OUT, exist_ok=True)
    {'rooms': rooms, 'cast': pictures}[sys.argv[1]]()
