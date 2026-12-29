#!/usr/bin/env python3
"""Plays the program on the Next, and compares its rules with the same rules here.

usage: play.py [-r] [-60] [-w] [-n PASSES] [SEED ...]
  -r   the release build     -60  the video at 60 Hz
  -w   the busiest scene, held in each pass. It compares only the time
STARQUAKE_HARNESS is the folder of pinesy-harness. It also says how many frames
the passes took: one each at 50 Hz. The runs have no sound.
"""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
HARNESS = os.environ.get('STARQUAKE_HARNESS') or sys.exit('STARQUAKE_HARNESS: the folder of pinesy-harness')
args = sys.argv[1:]
RELEASE, SIXTY, WORST = '-r' in args, '-60' in args, '-w' in args
PASSES = 1000
RUNS = os.path.join(OUT, 'runs')
if '-n' in args:
    PASSES = int(args.pop(args.index('-n') + 1))
BUILD = os.environ.get('STARQUAKE_BUILD') or os.path.join(ROOT, 'build', 'release' if RELEASE else 'debug')


def scenario(path, more=''):
    with open(path, 'w') as f:
        f.write('put %s/Starquake.nex /sq/Starquake.nex\nput %s/original/STARQUAK.TAP /sq/STARQUAK.TAP\nautostart .cd "/sq"\n'
                'autostart .nexload Starquake.nex\nno-network\nmame -nothrottle\nkeytiming 0.1 0.1 0.1\n%s' % (BUILD, ROOT, more))


def run(seed):
    tag = 'play%s%s%s' % (seed, '-60' if SIXTY else '', '-worst' if WORST else '')
    log, scn = os.path.join(OUT, tag + '.log'), os.path.join(OUT, tag + '.scn')
    scenario(scn, 'key 17 0\nkey 19.5 M\nseconds %d\ntimeout 100\n' % (22 + PASSES // 40))
    if os.path.exists(log):
        os.remove(log)
    env = dict(os.environ, SQ_MAP=os.path.join(BUILD, 'tmp', 'Starquake.map'), SQ_OUT=log, SQ_PASSES=str(PASSES), SQ_SEED=str(seed), SQ_GOD='1',
               SQ_60='1' if SIXTY else '', SQ_WORST='1' if WORST else '', PINESY_HARNESS_RUNS=RUNS, PINESY_HARNESS_PROBE=os.path.join(HERE, 'play.lua'))
    r = subprocess.run([os.path.join(HARNESS, 'run.py'), scn], env=env, capture_output=True, text=True)
    if not os.path.exists(log):
        return False, '%s: no log. %s' % (tag, r.stdout[-300:])
    c = subprocess.run([os.path.join(OUT, 'replay'), os.path.join(ROOT, 'original', 'STARQUAK.TAP'), log], capture_output=True, text=True)
    t = [float(x) for x in re.findall(r'^T ([\d.]+)', open(log).read(), re.M)]
    gaps = [b - a for a, b in zip(t, t[1:])]
    slow = sum(g > (0.038 if SIXTY else 0.022) for g in gaps)      # at 60 Hz one of five passes has two frames
    end = re.search(r'^END .*', open(log).read(), re.M)
    return (WORST or c.returncode == 0) and bool(end), '%s: %s %s; %d passes longer than a frame, mean of all but those %.2f ms' % (
        tag, 'the busiest scene' if WORST else c.stdout.strip()[-900:], end.group(0) if end else 'no end', slow, 1000 * sum(g for g in gaps if g <= (0.038 if SIXTY else 0.022)) / max(1, len(gaps) - slow))


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    rules = os.path.join(ROOT, 'src', 'rules')
    subprocess.run(['cc', '-DHOST', '-O2', '-w', '-o', os.path.join(OUT, 'replay'), os.path.join(HERE, 'replay.c'),
                    *(os.path.join(rules, f) for f in os.listdir(rules) if f.endswith('.c'))], check=True)
    seeds = [a for a in args if a[0] != '-'] or ['1', '2']
    with ThreadPoolExecutor(2) as pool:
        results = list(pool.map(run, seeds))
    for ok, text in results:
        print('ok    ' if ok else 'FAIL  ', text)
    sys.exit(not all(ok for ok, _ in results))
