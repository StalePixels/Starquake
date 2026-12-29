#!/usr/bin/env python3
"""Records the tune of the menu on the Next to a file, and compares it with the
times of the original's speaker. It plays nothing on this computer.

usage: sound.py [-r]     STARQUAKE_HARNESS is the folder of pinesy-harness.
"""
import os
import subprocess
import sys
import wave

import numpy as np

from play import HARNESS, OUT, ROOT, RUNS, scenario

LINE = 15625.0                      # samples a second: one for each video line


def main():
    exe, ours = os.path.join(OUT, 'record'), os.path.join(OUT, 'tune3.raw')
    subprocess.run(['cc', '-DHOST', '-O2', '-o', exe, os.path.join(ROOT, 'test', 'sound', 'record.c'), os.path.join(ROOT, 'src', 'wave.c')], check=True)
    subprocess.run([exe, os.path.join(ROOT, 'original', 'STARQUAK.TAP'), ours, 'tune', '3'], check=True)
    cfg, wav, scn = (os.path.join(OUT, n) for n in ('dacs.cfg', 'menu.wav', 'sound.scn'))
    with open(cfg, 'w') as f:       # the DACs that rest at the bottom would hide the others
        f.write('<mameconfig version="10"><system name="tbblue"><mixer>' + ''.join(
            '<device_volume device=":dac%d" gain="%s" />' % (n, g) for n, g in enumerate(('0.2', '0', '0', '0.2'))) + '</mixer></system></mameconfig>\n')
    scenario(scn, 'seconds 17\ntimeout 90\ncfg %s\nmame -wavwrite %s\n' % (cfg, wav))
    subprocess.run([os.path.join(HARNESS, 'run.py'), scn], env=dict(os.environ, PINESY_HARNESS_RUNS=RUNS), stdout=subprocess.DEVNULL)
    with wave.open(wav) as w:
        rate, ch = w.getframerate(), w.getnchannels()
        got = np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').reshape(-1, ch)[:, 0].astype(float)
    os.remove(wav)
    want = np.frombuffer(open(ours, 'rb').read(), dtype=np.uint8).astype(float)[:int(2 * LINE)]
    best = (0, 0)
    # The exact rate of the lines depends on the video mode, so try a few near it.
    for f in np.linspace(0.97, 1.03, 61):
        t = np.arange(int(len(want) / (LINE * f) * rate)) * LINE * f / rate
        a = want[np.minimum(t.astype(int), len(want) - 1)]
        a = a - a.mean()
        b = got[int(9 * rate):]
        n = 1 << int(np.ceil(np.log2(len(a) + len(b))))
        c = np.fft.irfft(np.fft.rfft(b - b.mean(), n) * np.conj(np.fft.rfft(a, n)), n)[:len(b) - len(a)]
        k = int(np.argmax(c))
        part = b[k:k + len(a)] - b[k:k + len(a)].mean()
        r = c[k] / (np.linalg.norm(a) * np.linalg.norm(part) + 1e-9)
        best = max(best, (r, f))
    print('the tune of the menu: %.2f alike, at %.3f of the speed' % best)
    sys.exit(int(best[0] < 0.7 or abs(best[1] - 1) > 0.02))


main()
