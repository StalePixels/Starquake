#!/usr/bin/env python3
"""Paints what is behind the rooms: five pictures of 256 x 144 that are this
game's own, one for each part of the planet. The left side joins the right side.

They have the 32 indexes from BACK: 16 for the far things and 16 for the near ones.
Writes data/back.bin, the pictures, and data/zones.bin, their colours.
"""
import math
import os
import random

from PIL import Image

from look import BACK, ROOT, ZONES, put_palette, world

W, H = 256, 144
FAR, NEAR = 0, 16


def wave(x, seed, parts, size):
    """A line that is the same at both sides."""
    r = random.Random(seed)
    v = 0
    for k in parts:
        v += math.sin(2 * math.pi * (k * x / W + r.random())) * size / k ** 0.8
    return v


def steps(v, n):
    return max(0, min(n - 1, int(v)))


def sky():
    p = [[FAR + steps(y / 14, 11) for _ in range(W)] for y in range(H)]
    r = random.Random(4)
    for _ in range(70):                         # stars
        x, y = r.randrange(W), r.randrange(100)
        p[y][x] = NEAR + r.choice((5, 7, 10))
    cx, cy, size = 188, 42, 25                  # a moon with a ring
    for y in range(cy - size, cy + size + 1):
        for x in range(cx - size, cx + size + 1):
            d = math.hypot(x - cx, y - cy)
            if d <= size:
                lit = ((cx - x) + (cy - y)) / size * 2.2
                p[y][x] = NEAR + steps(4 + lit + (1 if (y + int(3 * math.sin(x / 7))) % 9 < 3 else 0), 9)
    for x in range(cx - 44, cx + 45):
        y0 = cy + (x - cx) * -0.22
        t = math.sqrt(max(0, 1 - ((x - cx) / 44) ** 2)) * 6
        for s in (1, -1):
            y = int(y0 + s * t)
            if s > 0 or math.hypot(x - cx, y - cy) > size:
                p[y][x] = NEAR + 8
                p[y + 1][x] = NEAR + 5
    for level, (base, size, shade) in enumerate(((104, 15, 2), (122, 11, 0))):      # hills
        for x in range(W):
            top = int(base + abs(wave(x, 20 + level, (2, 3, 7), size)) * -1 + wave(x, 30 + level, (13, 21), 5))
            for y in range(max(0, top), H):
                p[y][x] = (NEAR + shade + 1) if y < top + 2 else (NEAR + shade if (y - top) < 14 else FAR + 1)
    return p


def cave():
    p = [[FAR + 1] * W for _ in range(H)]
    for level, (shade, size, keep) in enumerate(((3, 26, 40), (6, 22, 22))):
        for x in range(W):
            roof = keep - 6 + wave(x, 50 + level, (2, 3, 5), size * 0.6) + abs(wave(x, 60 + level, (9, 17), 9))
            floor = H - keep + 6 + wave(x, 70 + level, (1, 3, 4), size * 0.6) - abs(wave(x, 80 + level, (8, 13), 9))
            for y in range(H):
                if y < roof:
                    d = roof - y
                elif y > floor:
                    d = y - floor
                else:
                    continue
                band = (y + int(wave(x, 90 + level, (4, 6), 7))) % 18
                p[y][x] = FAR + shade + (3 if d < 2 else 1 if band < 2 else 0)
    r = random.Random(9)
    for _ in range(7):                          # crystals
        x0, y0, n = r.randrange(W), r.randrange(50, 100), r.randrange(8, 17)
        for k in range(-3, 4):
            top = n - abs(k) * 3
            for y in range(-top, top + 1):
                p[(y0 + y) % H][(x0 + k) % W] = NEAR + (6 if k < 0 else 4 if k == 0 else 2)
    return p


def works():
    p = [[FAR + 2] * W for _ in range(H)]
    for y in range(H):                          # plates
        for x in range(W):
            u, v = (x + 32 * (y // 48 & 1)) % 64, y % 48
            if u == 0 or v == 0:
                p[y][x] = FAR + 0
            elif u == 1 or v == 1:
                p[y][x] = FAR + 6
            elif (u in (5, 6, 58, 59) and v in (5, 6, 42, 43)):
                p[y][x] = FAR + (8 if u in (5, 58) and v in (5, 42) else 4)
    for y0, n in ((18, 9), (30, 5), (112, 12)):        # pipes
        for y in range(y0, y0 + n):
            for x in range(W):
                k = (y - y0) / (n - 1)
                p[y][x] = NEAR + (8 if 0.2 < k < 0.36 else 5 if k < 0.6 else 3)
                if (x + y0 * 3) % 128 < 8 and n > 6:
                    p[y][x] = NEAR + (10 if k < 0.36 else 6)
    for x0, n in ((40, 10), (170, 7)):
        for x in range(x0, x0 + n):
            for y in range(H):
                k = (x - x0) / (n - 1)
                p[y][x] = NEAR + (7 if 0.15 < k < 0.4 else 4 if k < 0.65 else 2)
                if y % 72 < 7:
                    p[y][x] = NEAR + (9 if k < 0.4 else 5)
    return p


def roots():
    p = [[FAR + 1 + (y // 36 & 1) for _ in range(W)] for y in range(H)]
    for n, (thick, shade, base) in enumerate(((7, 3, FAR), (9, 6, FAR), (6, 3, NEAR), (10, 5, NEAR), (5, 7, NEAR))):
        for x in range(W):
            mid = H * (n + 0.7) / 5.2 + wave(x, 110 + n, (1, 2, 5), 17)
            w = thick + wave(x, 120 + n, (3, 7), 2)
            for y in range(int(mid - w), int(mid + w) + 1):
                if 0 <= y < H:
                    k = (y - mid) / w
                    p[y][x] = base + shade + (3 if k < -0.7 else 1 if k < -0.1 else 0 if k < 0.6 else -2)
    r = random.Random(3)
    for _ in range(16):                         # pods
        x0, y0, n = r.randrange(W), r.randrange(H), r.randrange(3, 8)
        for y in range(-n, n + 1):
            for x in range(-n, n + 1):
                if x * x + y * y <= n * n and 0 <= y0 + y < H:
                    p[y0 + y][(x0 + x) % W] = NEAR + (8 if x + y < -n * 0.7 else 5 if x + y < n * 0.6 else 3)
    return p


def temple():
    p = [[FAR + 1] * W for _ in range(H)]
    for y in range(H):                          # stones
        for x in range(W):
            u, v = (x + 16 * (y // 16 & 1)) % 32, y % 16
            p[y][x] = FAR + (0 if u == 0 or v == 0 else 5 if u == 1 or v == 1 else 3)
    for x0 in (32, 160):                        # arches, with the night in them
        for y in range(24, H):
            for x in range(-34, 35):
                d = math.hypot(x, y - 58) if y < 58 else abs(x)
                if d <= 34:
                    v = NEAR + (7 if d > 32 else 5 if d > 28 else 3) if d > 26 else FAR + (0 if y < 110 else 1)
                    if d > 26 and (y >= 58 and (y - 58) % 14 == 0 or y < 58 and int(math.degrees(math.atan2(58 - y, x)) / 18 * 10) % 10 == 0):
                        v = NEAR + 1
                    p[y][(x0 + x) % W] = v
    for x0 in (96, 224):                        # pillars
        for y in range(H):
            wide = 15 if y < 10 or y > 133 else 13 if y < 16 or y > 127 else 10
            for x in range(-wide, wide + 1):
                k = x / wide
                v = 8 if -0.7 < k < -0.4 else 6 if k < 0 else 4 if k < 0.6 else 2
                if wide == 10 and x % 5 == 0:
                    v -= 2
                p[y][(x0 + x) % W] = NEAR + v
    return p


def main():
    data = os.path.join(ROOT, 'data')
    os.makedirs(data, exist_ok=True)
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    out, colours = b'', b''
    sheet = Image.new('RGB', (W * 2 + 4, (H + 4) * 5))
    for n, (name, make) in enumerate((('sky', sky), ('cave', cave), ('works', works), ('roots', roots), ('temple', temple))):
        p = bytes(BACK + v for row in make() for v in row)
        im = put_palette(Image.frombytes('P', (W, H), p), world(name)).convert('RGB')
        im.save(os.path.join(ROOT, 'build', 'art', 'back_%s.png' % name))
        sheet.paste(im, (0, n * (H + 4)))
        out += p
        colours += bytes(v for r, g, b in ZONES[name] for v in (r << 5 | g << 2 | b >> 1, b & 1))
    sheet.save(os.path.join(ROOT, 'build', 'art', 'back.png'))
    open(os.path.join(data, 'back.bin'), 'wb').write(out)
    open(os.path.join(data, 'zones.bin'), 'wb').write(colours)


if __name__ == '__main__':
    main()
