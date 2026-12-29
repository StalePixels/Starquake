"""The colours, and what all the painters use.

A picture has shades, and the game gives the colour: the original colours each
part of a room and each creature by chance. So 16 indexes in a row are the shades
of one of the Spectrum's colours, from dark to light, at 16 times its number. A
part with a colour by chance has the shades of 2 (red), and the program moves them.
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import MEM  # noqa: E402

CLEAR = 227
CHANCE = 2


def ramp(*keys, n=16):
    """n colours between the keys. A colour is red, green and blue, 0 to 7."""
    out = []
    for i in range(n):
        at = i * (len(keys) - 1) / (n - 1)
        k = min(int(at), len(keys) - 2)
        out.append(tuple(int(a + (b - a) * (at - k) + 0.5) for a, b in zip(keys[k], keys[k + 1])))
    return out


BLACK = (0, 0, 0)
RAMPS = {
    1: ramp((0, 0, 1), (0, 0, 3), (0, 2, 5), (1, 4, 7), (5, 7, 7)),
    2: ramp((1, 0, 0), (2, 0, 0), (4, 1, 0), (6, 2, 1), (7, 5, 3)),
    3: ramp((1, 0, 1), (2, 0, 2), (4, 1, 4), (6, 2, 6), (7, 6, 7)),
    4: ramp((0, 1, 0), (0, 2, 1), (0, 4, 1), (2, 6, 1), (6, 7, 4)),
    5: ramp((0, 1, 1), (0, 2, 3), (0, 4, 4), (1, 6, 6), (6, 7, 7)),
    6: ramp((1, 1, 0), (2, 1, 0), (4, 3, 0), (6, 5, 0), (7, 7, 4)),
    7: ramp((1, 1, 1), (2, 2, 3), (4, 4, 4), (5, 5, 6), (7, 7, 7)),
}
# The dark things behind a room: 64 indexes, others for each part of the planet.
BACK = 0x80
ZONES = {
    'sky': ramp((0, 0, 0), (0, 0, 1), (1, 0, 2), (2, 1, 3)) + ramp((0, 0, 1), (1, 1, 3), (3, 3, 4), (6, 6, 7)),
    'cave': ramp((0, 0, 0), (1, 0, 0), (1, 1, 1), (2, 1, 1)) + ramp((0, 0, 1), (1, 1, 2), (2, 2, 3), (3, 3, 4)),
    'works': ramp((0, 0, 0), (0, 0, 1), (0, 1, 1), (1, 1, 2)) + ramp((0, 1, 1), (1, 1, 2), (1, 2, 3), (2, 3, 4)),
    'roots': ramp((0, 0, 0), (0, 1, 0), (0, 1, 1), (1, 2, 1)) + ramp((0, 1, 0), (1, 1, 0), (1, 2, 1), (2, 3, 1)),
    'temple': ramp((0, 0, 0), (1, 0, 0), (1, 1, 0), (2, 1, 1)) + ramp((1, 0, 1), (1, 1, 1), (2, 1, 2), (3, 2, 2)),
}


def world(zone='cave'):
    p = [BLACK] * 256
    for i in range(16):
        p[i] = RAMPS[7][i] if i else BLACK
    for c, r in RAMPS.items():
        p[16 * c:16 * c + 16] = r
    p[BACK:BACK + 32] = ZONES[zone]
    p[CLEAR] = (7, 0, 7)
    return p


# --- the sprites: 16 colours each, with 3 for what is not there ---
INK, WHITE, EYE = 0, 15, 14


def group(shades, eye=(7, 1, 1)):
    """0 is the outline. 1 to 13 but 3 are the shades. 14 is an eye or a light, 15 white."""
    p = [BLACK] * 16
    r = ramp(*shades, n=12)
    k = 0
    for i in range(1, 14):
        if i != 3:
            p[i] = r[k]
            k += 1
    p[3] = (7, 0, 7)
    p[14], p[15] = eye, (7, 7, 7)
    return p


def cast():
    p = []
    keys = {
        0: ((1, 1, 1), (3, 3, 3), (6, 6, 6)),
        1: ((0, 0, 2), (0, 2, 6), (3, 6, 7)),
        2: ((2, 0, 0), (6, 1, 0), (7, 5, 3)),
        3: ((2, 0, 2), (5, 1, 5), (7, 5, 7)),
        4: ((0, 2, 0), (1, 5, 1), (6, 7, 3)),
        5: ((0, 1, 2), (0, 4, 5), (5, 7, 7)),
        6: ((2, 1, 0), (6, 4, 0), (7, 7, 4)),
        7: ((2, 2, 3), (4, 4, 5), (7, 7, 7)),
        8: ((2, 2, 4), (5, 5, 6), (7, 7, 7)),       # BLOB
        9: ((1, 1, 2), (3, 4, 5), (6, 7, 7)),       # the pad
        10: ((5, 1, 0), (7, 5, 0), (7, 7, 6)),      # shots
        11: ((1, 1, 6), (3, 6, 7), (7, 7, 7)),      # the zappers
        12: ((2, 2, 2), (4, 4, 3), (7, 7, 5)),      # platforms
    }
    eyes = {2: (7, 7, 0), 3: (0, 7, 7), 4: (7, 2, 0), 5: (7, 4, 0), 6: (6, 0, 0), 7: (0, 3, 7), 8: (0, 3, 7), 9: (7, 3, 0), 0: (7, 2, 0)}
    for g in range(16):
        p += group(keys.get(g, keys[0]), eyes.get(g, (7, 1, 1)))
    p[CLEAR] = (7, 0, 7)
    return p


def rgb(colour):
    return tuple((v << 5 | v << 2 | v >> 1) for v in colour)


def put_palette(im, colours):
    im.putpalette([v for c in colours for v in rgb(c)])
    return im


def save(name, w, h, at, colours):
    """at(x, y) is the index of a pixel."""
    im = Image.new('P', (w, h))
    im.putdata([at(x, y) for y in range(h) for x in range(w)])
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    put_palette(im, colours).save(path)


def word(a):
    return MEM[a] | MEM[a + 1] << 8


class Tile:
    """A tile of a room: its cells, their attributes, and its pixels."""

    def __init__(self, t):
        self.t = t
        p = word(0xEB23 + 2 * t)
        self.cells = [(c, r) for r in range(6) for c in range(8) if MEM[p + r] << c & 128]
        self.attribute = {cell: MEM[p - 1 - k] for k, cell in enumerate(self.cells)}
        self.ink = {}
        for k, (c, r) in enumerate(self.cells):
            for y in range(8):
                for x in range(8):
                    self.ink[8 * c + x, 8 * r + y] = MEM[p + 6 + 8 * k + y] << x & 128 != 0
        self.kind = MEM[0x9740 + t]

    def save(self, pixel):
        """pixel(x, y) for each pixel of its cells, in the order of the original."""
        if not self.cells:
            return
        group_ = 'rooms' if self.t < 0x5B else 'frame'
        save('%s/t%02x' % (group_, self.t), 8, 8 * len(self.cells),
             lambda x, y: pixel(8 * self.cells[y >> 3][0] + x, 8 * self.cells[y >> 3][1] + (y & 7)), world())
