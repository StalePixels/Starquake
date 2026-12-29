#!/usr/bin/env python3
"""Decodes every item of map.json and writes pictures and texts to build/map/.

It stops when an item is outside the file or over another one, when a tile, a text
or a tune does not end where its item ends, and when a table leads to nothing.
Then it lists the bytes of the tape that are in no item.
"""
import json
import os
import sys

from PIL import Image

from orig import DATA, MEM, OUT, SRC

HERE = os.path.dirname(os.path.abspath(__file__))
ITEMS = json.load(open(os.path.join(HERE, 'map.json')))
INKS = [(0, 0, 0), (0, 0, 255), (255, 0, 0), (255, 0, 255), (0, 255, 0), (0, 255, 255), (255, 255, 0), (255, 255, 255)]


def fail(it, why):
    sys.exit('%s: %s' % (it['id'], why))


def data(it):
    p = it['pieces'][0]
    if p['offset'] < 0 or p['offset'] + p['length'] > len(DATA):
        fail(it, 'outside the file')
    return DATA[p['offset']:p['offset'] + p['length']]


def bits(im, x, y, byte, on=255, off=0):
    for k in range(8):
        im.putpixel((x + k, y), on if byte >> (7 - k) & 1 else off)


def screen(d):
    im = Image.new('RGB', (256, 192))
    for y in range(192):
        for x in range(32):
            a = d[6144 + (y >> 3) * 32 + x]
            bits(im, 8 * x, y, d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x], INKS[a & 7], INKS[a >> 3 & 7])
    return im


def tile(it, d):
    n = it['cells']
    where = [(c, r) for r in range(6) for c in range(8) if d[n + r] << c & 128]
    if len(where) != n or len(d) != 9 * n + 6:
        fail(it, 'the number of cells')
    im = Image.new('RGB', (64, 48), (64, 0, 64))
    for k, (c, r) in enumerate(where):
        a = d[n - 1 - k]
        ink = INKS[a & 7] if a & 63 not in (0, 54) else INKS[7]
        paper = INKS[a >> 3 & 7] if a & 63 != 54 else INKS[0]
        for y in range(8):
            bits(im, 8 * c, 8 * r + y, d[n + 6 + 8 * k + y], ink, paper)
    return im


def picture(it, d):
    if it['kind'] == 'screen':
        return screen(d)
    if it['kind'] == 'tile':
        return tile(it, d)
    if it['kind'] == 'cells':
        im = Image.new('L', (8 * it['width'], 8 * it['height']))
        for n, b in enumerate(d):
            bits(im, n // 8 % it['width'] * 8, n // 8 // it['width'] * 8 + n % 8, b)
        return im
    w = it['width_bytes']
    if len(d) != w * it['height'] * it.get('copies', it.get('count', 1)):
        fail(it, 'the size')
    im = Image.new('L', (8 * w, len(d) // w))
    for n, b in enumerate(d):
        bits(im, n % w * 8, n // w, b)
    return im


def text(d):
    s, n = '', 0
    while n < len(d) - 1:
        c = d[n]
        k = {0x10: 1, 0x11: 1, 0x12: 1, 0x13: 1, 0x14: 1, 0x15: 1, 0x16: 2}.get(c, 0)
        s += chr(c) if 32 <= c < 127 else '<%s>' % ' '.join('%d' % v for v in d[n:n + k + 1])
        n += k + 1
    return s


def main():
    owner, texts = {}, []
    for it in ITEMS:
        d = data(it)
        at = it['pieces'][0]['offset']
        if 'address' in it and SRC[int(it['address'], 16)] != at:
            fail(it, 'the address')
        for k in range(at, at + len(d)):
            if k in owner:
                fail(it, 'over %s' % owner[k])
            owner[k] = it['id']
        if it['kind'] in ('screen', 'tile', 'cells', 'sprite', 'glyphs'):
            path = os.path.join(OUT, it['id'] + '.png')
            os.makedirs(os.path.dirname(path), exist_ok=True)
            picture(it, d).save(path)
        elif it['kind'] == 'text':
            if d[-1] != 255 or 255 in d[:-1]:
                fail(it, 'the end')
            texts.append('%s %s' % (it['id'], text(d)))
        elif it['kind'] == 'tune' and (d[-1] or 0 in d[1:-1]):
            fail(it, 'the end')
    with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
        f.write('\n'.join(texts) + '\n')
    # Rooms lead to blocks, blocks to tiles, tiles to pictures.
    tiles = {it['tile'] for it in ITEMS if it['kind'] == 'tile'}
    for a in range(0x7530, 0x7530 + 6144):
        for k in range(4):
            t = MEM[0x9840 + 4 * MEM[a] + k]
            p = MEM[0xEB23 + 2 * t] | MEM[0xEB24 + 2 * t] << 8
            n = sum(bin(MEM[p + r]).count('1') for r in range(6))
            if SRC[p] not in owner or not owner[SRC[p - n if n else p]].startswith('rooms/'):
                sys.exit('block %d leads to tile %d, which is no item' % (MEM[a], t))
    gaps, start = [], None
    for k in range(len(DATA) + 1):
        if k < len(DATA) and k not in owner:
            start = k if start is None else start
        elif start is not None:
            gaps.append((start, k))
            start = None
    print('%d items. In no item, %d bytes:' % (len(ITEMS), sum(b - a for a, b in gaps)))
    for a, b in gaps:
        m = a - 7050 + 0x4000
        print('  %d:%d  0x%04X  %s' % (a, b - a, m, DATA[a:min(b, a + 12)].hex(' ')))


if __name__ == '__main__':
    main()
