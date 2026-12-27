"""How loud is each instrument heard? Measures all 64 alone (K weighting, the loudest 100 ms) and writes core/gains.h so that each group is even."""
import subprocess, re, sys, numpy as np
from scipy.signal import lfilter
SR = 44100; OFF = {(4, 7): -1.5, (5, 6): -1, (7, 4): 5, (7, 2): 2, (7, 5): -4, (7, 6): -4, (7, 1): -3, (1, 4): 3, (7, 8): 5, (7, 9): -5, (7, 10): -5, (7, 11): -9, (7, 12): -6, (7, 13): 2, (7, 15): -5, (3, 12): -1, (5, 13): -1}; T = [-13.0, -15.5, -20.0, -17.0, -17.5, -16.5, -18.5, -18.5]; PK = [-3.0, -3.0, -4, -5, -6, -5, -5, -4]
def K(x): return lfilter([1, -2, 1], [1, -1.99004745483398, .99007225036621], lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, .73248077421585], x))
def loud(y, n=4410): e = np.convolve(y * y, np.ones(n) / n, 'valid')[::200]; return 10 * np.log10(e.max() + 1e-12)
def run():
    subprocess.check_call('gcc -std=gnu99 -O2 -w -DEM_NOLIMIT core/synth.c core/compose.c port/host/level.c -lm -o /tmp/lev && /tmp/lev > /tmp/lev.raw', shell=True)
    return np.fromfile('/tmp/lev.raw', '<f4').reshape(128, -1, 2)
g = np.ones(128)
try: g = np.array([float(x) for x in re.findall(r'([\d.]+)f', open('core/gains.h').read())])
except OSError: pass
def write(): open('core/gains.h', 'w').write('/* made by tests/calibrate.py */\n' + ''.join('%.3ff,%s' % (x, '\n' if i % 8 == 7 else ' ') for i, x in enumerate(g)))
write()
for it in range(4):
    R = run(); rows = []
    for i in range(128):
        x = R[i]; m = x.mean(1); k = loud(K(m)); pk = 20 * np.log10(abs(x).max() + 1e-9); c = i // 16
        side = 10 * np.log10((np.mean((x[:, 0] - x[:, 1]) ** 2) + 1e-12) / (np.mean((x[:, 0] + x[:, 1]) ** 2) + 1e-12))
        sp = np.abs(np.fft.rfft(m)) ** 2; f = np.fft.rfftfreq(len(m), 1 / SR); cen = (sp * f).sum() / (sp.sum() + 1e-12); rows.append((k, pk, side, cen, m.mean()))
        g[i] = np.clip(g[i] * 10 ** (min(T[c] + OFF.get((i // 16, i % 16), 0) - k, PK[c] - pk) / 20), .05, 12)
    if it < 3: write()
for i, r in enumerate(rows): print('%d.%d loud %6.1f peak %6.1f side %6.1f centre %6.0f dc %+.4f' % (i // 16, i % 16, *r))
