#!/usr/bin/env python3
"""Colours the loading screen: every dot of the original stays, in more colours."""
import math
import os

from PIL import Image

from look import ROOT, ramp, put_palette

FILE = os.path.join(ROOT, 'original', 'STARQUAK.TAP')
SCREEN = open(FILE, 'rb').read()[113:7025]
W, H = 256, 192


def ink(x, y):
    return SCREEN[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] << (x & 7) & 128 != 0


def attribute(x, y):
    return SCREEN[6144 + (y >> 3) * 32 + (x >> 3)]


RAMPS = [ramp((0, 0, 0), (0, 0, 1), (1, 0, 2), (2, 1, 3)),              # 0 the night
         ramp((0, 1, 1), (0, 3, 3), (1, 5, 5), (6, 7, 7)),              # 1 the frame
         ramp((0, 0, 2), (0, 1, 5), (1, 3, 7), (4, 6, 7)),              # 2 the lower half of the name
         ramp((2, 0, 0), (5, 0, 0), (7, 2, 0), (7, 5, 2)),              # 3 rocks and names in red
         ramp((1, 1, 3), (3, 3, 6), (6, 6, 7), (7, 7, 7)),              # 4 the light of the quake
         ramp((0, 2, 0), (1, 4, 0), (3, 6, 1), (7, 7, 4)),              # 5 green
         ramp((3, 2, 0), (6, 4, 0), (7, 6, 0), (7, 7, 5)),              # 6 yellow
         ramp((0, 1, 2), (0, 2, 4), (0, 4, 6), (2, 6, 7))]              # 7 the upper half of the name


def main():
    dots = {(x, y): ink(x, y) for y in range(H) for x in range(W)}
    lit = [(x, y) for (x, y), on in dots.items() if on and attribute(x, y) & 7 == 7 and not attribute(x, y) >> 3 & 7]
    near = {}
    for x, y in lit:                            # the light around the cracks
        for j in range(-5, 6):
            for i in range(-5, 6):
                q = (x + i, y + j)
                near[q] = min(near.get(q, 99), math.hypot(i, j))
    out = []
    for y in range(H):
        for x in range(W):
            a = attribute(x, y)
            on = dots[x, y]
            fore, back = a & 7, a >> 3 & 7
            colour = fore if on else back
            up = dots.get((x, y - 1), on) != on or dots.get((x - 1, y), on) != on
            down = dots.get((x, y + 1), on) != on or dots.get((x + 1, y), on) != on
            edge = 3 * up - 3 * down
            outside = x < 24 or x >= 232 or y < 24 or y >= 168
            if colour == 0:
                d = near.get((x, y), 99)
                v = 0 if outside else min(9, y // 24) if d > 5 else int(11 - d)
                if outside:
                    v = 1
                out.append(v)
                continue
            if colour == 5 and outside:
                t = 9 + 3 * math.cos((x + y) / 26) + edge
                if y >= 168 and 80 <= x < 176:  # the name: thin letters stay flat
                    t = 12
                k = 1
            elif colour == 5:
                t = 11 + edge * 0.6 + (95 - y) / 8
                k = 7
            elif colour == 1:
                t = 9 + edge - (y - 95) / 6
                k = 2
            elif colour == 2:
                t = 9 + edge * 0.7
                k = 3
            elif colour == 7:
                t = 12 + edge
                k = 4
            elif colour == 4:
                t, k = 11 + edge, 5
            elif colour == 6:
                t, k = 11 + edge, 6
            else:
                t, k = 9 + edge, 3
            out.append(16 * k + max(1, min(15, int(t))))
    im = Image.new('P', (W, H))
    im.putdata(out)
    colours = [c for r in RAMPS for c in r]
    colours += [(0, 0, 0)] * (256 - len(colours))
    colours[227] = (7, 0, 7)
    os.makedirs(os.path.join(ROOT, 'art', 'loading'), exist_ok=True)
    put_palette(im, colours).save(os.path.join(ROOT, 'art', 'loading', 'screen.png'))
    im.convert('RGB').resize((768, 576), 0).save(os.path.join(ROOT, 'build', 'art', 'loading.png'))


main()
