#!/usr/bin/env python3
"""Paints the tiles of the rooms, and of the panel and the frame."""
from look import CHANCE, CLEAR, Tile

REACH = 4


def base_of(attribute):
    """The colours of ink and paper; None is what is behind the tile."""
    low = attribute & 63
    if low in (0, 54):
        return CHANCE, None
    ink, paper = attribute & 7, attribute >> 3 & 7
    return ink, paper or None


def paint(t):
    w, h = 64, 48
    ink = t.ink
    if not t.cells:
        return
    right = 8 * max(c for c, _ in t.cells) + 8
    bottom = 8 * max(r for _, r in t.cells) + 8
    rock = t.kind & 0xF0 in (0x10, 0x20, 0x30, 0x40)

    def at(x, y):
        """Ink; past the edge a rock goes on with itself."""
        if (x, y) in ink:
            return ink[x, y]
        if rock and not (0 <= x < 32 and 0 <= y < 24):
            return ink.get((x % 32, y % 24), False)
        return False

    def inside(x, y):
        """Between ink on two sides: a dark part of the thing, not a hole in it."""
        if at(x, y):
            return True
        across = any(at(x - k, y) for k in range(1, REACH + 1)) and any(at(x + k, y) for k in range(1, REACH + 1))
        down = any(at(x, y - k) for k in range(1, REACH + 1)) and any(at(x, y + k) for k in range(1, REACH + 1))
        return across and down or (across or down) and rock and 0 < y % 24

    solid = {(x, y): inside(x, y) for x in range(-3, w + 3) for y in range(-3, h + 3)}

    def pixel(x, y):
        if t.t in (0x88, 0x89):                 # small letters: two flat colours
            return 0x2D if ink[x, y] else 0x21
        colour, paper = base_of(t.attribute[x >> 3, y >> 3])
        on = ink[x, y]
        # Light from above, on the left: how much of the thing is on each side.
        light = 0
        for k in (1, 2):
            light += solid[x + k, y] - solid[x - k, y] if 0 <= x - k and x + k < w else 0
            light += 2 * (solid[x, y + k] - solid[x, y - k]) if 0 <= y - k and y + k < h else 0
        edge = (not at(x, y - 1)) - (not at(x, y + 1)) + ((not at(x - 1, y)) - (not at(x + 1, y))) * 0.5
        if paper is not None:                   # two colours: a flat thing with lines
            if on:
                return 16 * colour + (11 if colour else 0) + int(edge)
            return 16 * paper + 9 + (1 if x & 31 < 12 else -1 if x & 31 > 24 else 0)
        if on:
            return 16 * colour + max(5, min(15, int(9.5 + light * 0.9 + edge * 1.5)))
        if solid[x, y]:
            return 16 * colour + max(1, min(5, int(2.5 + light * 0.4 + (1 if at(x, y + 1) else 0))))
        return CLEAR

    t.save(pixel)


for n in list(range(0x5B)) + list(range(0x88, 0x98)):
    paint(Tile(n))
