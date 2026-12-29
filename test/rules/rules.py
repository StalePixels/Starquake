#!/usr/bin/env python3
"""Compares src/rules, compiled for this computer, with the original's code.

usage: rules.py [-s] [-n SEEDS] [ROOM ...]
Each seed is a game with random keys. With no ROOM, seeds start in rooms all
over the planet, in the core and at the start of the game. -s adds checks of
memory and of undefined results, and is slower. STARQUAKE_ROMS is the folder with MAME's
ROM set `spectrum`. The tape must be in original/. Results go to build/test/.
"""
import os, subprocess, sys, zipfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
TAP = os.path.join(ROOT, 'original', 'STARQUAK.TAP')
JOBS = 4


def rom():
    roms = os.environ.get('STARQUAKE_ROMS') or sys.exit('STARQUAKE_ROMS: the folder that has the spectrum ROM set of MAME')
    path = os.path.join(OUT, 'spectrum.rom')
    with zipfile.ZipFile(os.path.join(roms, 'spectrum.zip')) as z, open(path, 'wb') as f:
        f.write(z.read('spectrum.rom'))
    return path


def build(safe):
    exe = os.path.join(OUT, 'compare-safe' if safe else 'compare')
    rules = os.path.join(ROOT, 'src', 'rules')
    flags = ['-O1', '-g', '-fsanitize=address,undefined'] if safe else ['-O2']
    subprocess.run(['cc', '-DHOST', '-Wall', '-Wno-parentheses', *flags, '-o', exe, os.path.join(HERE, 'compare.c'),
                    os.path.join(HERE, 'z80.c'), *(os.path.join(rules, f) for f in sorted(os.listdir(rules)) if f.endswith('.c'))], check=True)
    return exe


def main():
    args, safe, seeds, rooms = sys.argv[1:], False, 160, []
    while args:
        a = args.pop(0)
        if a == '-s': safe = True
        elif a == '-n': seeds = int(args.pop(0))
        else: rooms.append(int(a))
    os.makedirs(OUT, exist_ok=True)
    path, exe = rom(), build(safe)
    games = [(s, rooms[s % len(rooms)] if rooms else -1 if s % 8 == 0 else 199 if s % 8 == 4 else (s * 37 + 5) % 512) for s in range(1, seeds + 1)]

    def play(g):
        return g, subprocess.run([exe, path, TAP, str(g[0]), '6000' if g[1] < 0 else '2500', str(g[1])], capture_output=True, text=True, timeout=100)
    bad = 0
    with ThreadPoolExecutor(JOBS) as pool:
        for g, r in pool.map(play, games):
            if r.returncode:
                bad += 1
                if bad < 4:
                    print((r.stdout + r.stderr)[-1500:])
    print('%d games, %d different' % (len(games), bad))
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
