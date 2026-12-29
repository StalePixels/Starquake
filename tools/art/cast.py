#!/usr/bin/env python3
"""Paints what moves, the things to take, and the letters."""
import json
import os

from look import CLEAR, EYE, INK, MEM, ROOT, WHITE, cast, save, world

SHADES = [1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13]       # 3 is what is not there

PICTURES = {p['id']: p for p in json.load(open(os.path.join(ROOT, 'gfx', 'pictures.json')))['pictures']}


def shape(id_):
    """The ink of a picture as it looks, and where each pixel is in the original's order."""
    p = PICTURES[id_]
    a, w, h = int(p['address'], 16), p['width_bytes'], p['height']
    bit = {(x, y): MEM[a + y * w + x // 8] << (x & 7) & 128 != 0 for y in range(h) for x in range(8 * w)}
    if w == 3:
        return bit, 24, 16, {k: k for k in bit}
    place = {(x + 8 * (y >> 3 & 1), y % 8 + 8 * (y >> 4)): (x, y) for x, y in bit}
    return {k: bit[v] for k, v in place.items()}, 16, h // 2, place


def parts(points):
    """The connected parts of a set of pixels."""
    points, out = set(points), []
    while points:
        todo, part = [points.pop()], []
        while todo:
            x, y = todo.pop()
            part.append((x, y))
            for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if q in points:
                    points.remove(q)
                    todo.append(q)
        out.append(part)
    return out


def paint(id_, group, eyes=True, flat=False, hole=INK):
    ink, w, h, place = shape(id_)
    paper = {(x, y) for x in range(-1, w + 1) for y in range(-1, h + 1) if not ink.get((x, y))}
    holes = [p for p in parts(paper) if (-1, -1) not in p]
    held = {q for p in holes for q in p}
    body = {k for k, v in ink.items() if v} | held
    colour = {}
    top, bottom = min((y for _, y in body), default=0), max((y for _, y in body), default=1)
    for x, y in body:
        # How round it is here: far from the edge is flat, near it turns away.
        light = 0
        for k in (1, 2, 3):
            light += ((x + k, y) in body) - ((x - k, y) in body) + ((x, y + k) in body) - ((x, y - k) in body)
        v = 6.5 + light * 0.75 - (y - top) / max(1, bottom - top) * 3
        if flat:
            v = 8 - (y - top) / max(1, bottom - top) * 4
        colour[x, y] = SHADES[max(1, min(11, int(v + 0.5)))]
    for q in held:
        colour[q] = hole
    if eyes:
        big = max((len(p) for p in parts(k for k, v in ink.items() if v)), default=0)
        for p in parts(k for k, v in ink.items() if v):
            if len(p) <= 9 and len(p) < big / 4 and all(q in body for x, y in p for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))):
                for q in p:
                    colour[q] = WHITE
    pic = {v: colour.get(k, CLEAR) for k, v in place.items()}
    p = PICTURES[id_]
    save(id_, 8 * p['width_bytes'], p['height'], lambda x, y: CLEAR if pic[x, y] == CLEAR else 16 * group + pic[x, y], cast())


def main():
    for id_ in PICTURES:
        kind, name = id_.split('/')
        if kind == 'cast':
            if name.startswith(('right', 'left', 'turn')):
                paint(id_, 8)
            elif name in ('pad', 'lift'):
                paint(id_, 9 if name == 'pad' else 8)
            elif name.startswith(('shot', 'bolt')):
                paint(id_, 10, flat=True)
            elif name in ('birth', 'burst'):
                paint(id_, 7, eyes=False)
            else:
                paint(id_, 2)
        elif kind == 'things':
            paint(id_, 2, eyes=False)
        elif kind == 'bits':
            paint(id_, 12 if name.startswith('step') else 11, eyes=False, flat=name.startswith('zap'))
    # The letters: light at the top. The program gives them their colour.
    save('font/letters', 8, 488, lambda x, y: 0x20 + (15, 14, 13, 12, 11, 10, 9, 8)[y & 7] if MEM[0xADDC + y] << x & 128 else CLEAR, world())
    save('font/signs', 8, 8, lambda x, y: 0x2F if MEM[0x5E71 + y] << x & 128 else CLEAR, world())


main()
