#!/usr/bin/env python3
"""The struck things (core/pcm.h): snares, claps, hats, cymbals, percussion. Worked out here with as many partials as it takes and four
times the rate, so nothing folds back; on the FM-1 they lie as 4 bits a sample (IMA's way). No recordings: every one is made from
sines and noise."""
import sys, numpy as np
from scipy.signal import butter, sosfilt, resample_poly
FS = 44100; rng = np.random.default_rng(909)
def T(d, fs=FS): return np.arange(int(d * fs)) / fs
def nz(d): return rng.standard_normal(int(d * FS))
def bp(x, a, b, n=2): return sosfilt(butter(n, [a, min(b, FS * .49)], 'bp', fs=FS, output='sos'), x)
def hp(x, a, n=3): return sosfilt(butter(n, a, 'hp', fs=FS, output='sos'), x)
def lp(x, a, n=2): return sosfilt(butter(n, a, 'lp', fs=FS, output='sos'), x)
def ex(t, d): return np.exp(-6.9 * t / d)                     # -60 dB after d
def swp(t, f, a, k): return np.sin(2 * np.pi * (f * t + f * a * (1 - np.exp(-t / k)) * k))
def sat(x, g): return np.tanh(x * g) / np.tanh(g)
def cloud(d, lo, hi, n, dl, dh, tilt=0.):                     # a cymbal: a crowd of partials, the high ones die first
    t = T(d); y = np.zeros(len(t)); f = np.exp(rng.uniform(np.log(lo), np.log(hi), n))
    for q in f:
        u = np.log(q / lo) / np.log(hi / lo); y += np.sin(2 * np.pi * q * t + rng.uniform(0, 6.3)) * ex(t, dl + (dh - dl) * u) * (q / lo) ** tilt * rng.uniform(.4, 1)
    return y / np.sqrt(n)
def squares(d, base, parts):                                  # an analogue box's metal: six squares, band-limited sums
    t = T(d); y = 0
    for p in parts:
        f = base * p; k = 1
        while k * f < 19500: y = y + np.sin(2 * np.pi * k * f * t) / k; k += 2
    return y / len(parts)
SQ = [1, 1.4827, 1.8003, 2.5460, 2.6303, 3.8967]
def fade(y, ms=4):
    n = int(ms * FS / 1000); y = y.copy(); y[-n:] *= np.linspace(1, 0, n); return y
def clap(d, gaps, dec, lo, hi, tail=.35):
    t = T(d); e = np.zeros(len(t))
    for i, g in enumerate(gaps):
        m = t >= g; last = i == len(gaps) - 1
        e[m] = np.maximum(e[m], np.exp(-(t[m] - g) / (.0045 if not last else dec / 6.9)) * (1 if not last else .9))
    n = nz(d); return bp(n, lo, hi) * e + tail * hp(n, 2500) * e * .4
def snares():
    o = []
    t = T(.21); o.append(('CLAP', clap(.21, [0, .0098, .0201, .0296], .19, 750, 2600)))
    t = T(.20); o.append(('SNARE', sat(swp(t, 182, 1.1, .011) * ex(t, .13) + .55 * swp(t, 331, .5, .008) * ex(t, .09) + .75 * hp(nz(.2), 1100) * ex(t, .21), 1.6)))
    t = T(.30); y = .8 * swp(t, 196, 1.4, .013) * ex(t, .16) + .9 * bp(nz(.3), 900, 9500) * ex(t, .34) + 1.1 * clap(.3, [0, .008, .017], .30, 900, 5200); o.append(('BIG', sat(y, 1.8)))
    t = T(.17); y = swp(t, 236, 1.7, .006) * ex(t, .07) + .9 * bp(nz(.17), 1800, 12500) * ex(t, .15) + .35 * np.sin(2 * np.pi * 1130 * t) * ex(t, .018); o.append(('TRAP', sat(y, 2.0)))
    t = T(.05); o.append(('RIM', (np.sin(2 * np.pi * 1720 * t) + .7 * np.sin(2 * np.pi * 498 * t) * ex(t, .03)) * ex(t, .028) + .3 * hp(nz(.05), 3000) * ex(t, .008)))
    t = T(.21); y = 1.1 * swp(t, 204, 1.0, .009) * ex(t, .12) + .5 * swp(t, 411, .3, .01) * ex(t, .08) + .6 * bp(nz(.21), 1500, 8000) * ex(t, .16) + .5 * cloud(.21, 2600, 9000, 60, .16, .07); o.append(('BREAK', sat(y, 2.2)))
    t = T(.09); y = bp(nz(.09), 1500, 3400) * ex(t, .055) + .6 * np.sin(2 * np.pi * 2150 * t) * ex(t, .02); y += .7 * np.roll(y, 380) * (t > .0087); o.append(('SNAP', y))
    t = T(.23); y = clap(.23, [0, .0062, .0135, .0225, .034], .24, 1000, 3800, .5) + .4 * swp(t, 168, .8, .01) * ex(t, .1); o.append(('STACK', sat(y, 1.4)))
    return o
def closed():
    o = []; d = .048; t = T(d)
    m = lambda b: squares(d, b, SQ)
    o.append(('9', (hp(cloud(d, 5200, 16500, 140, .06, .035), 5500) + .5 * hp(nz(d), 8000)) * ex(t, .052)))
    o.append(('8', hp(bp(m(205.3 * 2.6), 6800, 12500), 6500, 4) * ex(t, .05)))
    o.append(('TIGHT', hp(nz(d), 7800, 4) * ex(t, .024)))
    o.append(('DARK', bp(nz(d) + 2 * cloud(d, 3000, 8000, 60, .06, .04), 3400, 9000) * ex(t, .045)))
    o.append(('TRAP', hp(m(205.3 * 3.4) * 1.5 + .5 * nz(d), 7600, 4) * ex(t, .032)))
    o.append(('METAL', hp(squares(d, 613, [1, 1.33, 1.71, 2.13, 2.77, 3.61]), 5200, 3) * ex(t, .05)))
    o.append(('AIR', hp(nz(d), 9800, 4) * ex(t, .045)))
    o.append(('REAL', (hp(cloud(d, 3300, 15000, 220, .09, .04, .2), 3800) + .25 * hp(nz(d), 6000)) * ex(t, .06)))
    return o
def opened():
    o = []; d = .255; t = T(d)
    o.append(('9', (hp(cloud(d, 5000, 16500, 260, .5, .22), 5200) + .35 * hp(nz(d), 7800)) * ex(t, .42)))
    o.append(('8', hp(bp(squares(d, 205.3 * 2.6, SQ), 6500, 12500), 6200, 4) * ex(t, .40)))
    o.append(('NOISE', hp(nz(d), 7000, 4) * ex(t, .30)))
    o.append(('METAL', hp(squares(d, 613, [1, 1.33, 1.71, 2.13, 2.77, 3.61]), 5000, 3) * ex(t, .34)))
    o.append(('REAL', hp(cloud(d, 3000, 15000, 380, .6, .25, .1), 3500) * ex(t, .5)))
    return o
def rest():
    d = .50; t = T(d); o = [('RIDE', fade((hp(cloud(d, 2600, 14500, 300, 1.1, .35), 3000) + .55 * (np.sin(2 * np.pi * 3170 * t) + np.sin(2 * np.pi * 4630 * t)) * ex(t, .30)) * ex(t, .9), 60))]
    d = .075; t = T(d); o.append(('SHAKER', bp(nz(d), 5200, 12000) * np.minimum(1, t / .018) * ex(np.maximum(0, t - .018), .06)))
    d = .13; t = T(d); o.append(('TAMB', hp(cloud(d, 6000, 14500, 90, .22, .12), 5500) * (ex(t, .10) + .7 * (t > .024) * ex(np.maximum(0, t - .024), .12))))
    d = .86; t = T(d); o.append(('CRASH', fade((hp(cloud(d, 1700, 16000, 520, 2.2, .7), 1500) + .5 * hp(nz(d), 5000) * ex(t, .5)) * ex(t, 1.7) * np.minimum(1, t / .0015), 160)))
    return o
def perc():
    o = []
    def dr(d, f, a, k, dec, n=.2, h=0): t = T(d); return sat(swp(t, f, a, k) * ex(t, dec) + h * np.sin(2 * np.pi * f * 1.52 * t) * ex(t, dec * .5) + n * bp(nz(d), 900, 5000) * ex(t, .02), 1.4)
    o.append(('CONGA H', dr(.17, 312, .22, .010, .20, .35, .35))); o.append(('CONGA L', dr(.20, 198, .25, .012, .24, .3, .3))); o.append(('BONGO', dr(.12, 455, .25, .007, .12, .3, .3)))
    t = T(.07); o.append(('CLAVE', np.sin(2 * np.pi * 2480 * t) * ex(t, .07)))
    t = T(.17); y = 0
    for f in (562, 845):
        for k in range(1, 13, 2): y = y + np.sin(2 * np.pi * f * k * t) / k
    o.append(('BELL', bp(y, 500, 5000) * (.6 * ex(t, .22) + .4 * ex(t, .05))))
    o.append(('TOM H', dr(.22, 168, .75, .03, .26, .15))); o.append(('TOM L', dr(.26, 104, .75, .035, .32, .15)))
    t = T(.06); o.append(('BLIP', swp(t, 870, 1.6, .006) * ex(t, .06)))
    return [(n, resample_poly(y, 1, 2)) for n, y in o]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]
ST = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
def enc(y):                                                    # each nibble is the best of the sixteen, looking one ahead
    y = np.round(y / np.abs(y).max() * 30000).astype(int); p, i = 0, 40; out = []; rec = []
    def step(p, i, n):
        s = ST[i]; d = s >> 3
        if n & 4: d += s
        if n & 2: d += s >> 1
        if n & 1: d += s >> 2
        return max(-32768, min(32767, p - d if n & 8 else p + d)), max(0, min(88, i + IDX[n & 7]))
    for k in range(len(y)):
        nx = y[k + 1] if k + 1 < len(y) else y[k]; best = None
        for n in range(16):
            q, j = step(p, i, n); e = (q - y[k]) ** 2; r = max(0, abs(nx - q) - ST[j] * 1.87) ** 2
            if best is None or e + r < best[0]: best = (e + r, n, q, j)
        out.append(best[1]); p, i = best[2], best[3]; rec.append(p)
    if len(out) & 1: out.append(0)
    rec = np.array(rec); err = 10 * np.log10(np.mean(y.astype(float) ** 2) / np.mean((rec - y).astype(float) ** 2))
    return bytes(out[a] | out[a + 1] << 4 for a in range(0, len(out), 2)), err, rec
G = [snares(), closed(), opened(), rest(), perc()]; blob = b''; tab = []; wav = []
for g, grp in enumerate(G):
    for n, y in grp:
        y = fade(y); b, err, rec = enc(y); rms = np.sqrt(np.mean((rec[:2200] / 30000.) ** 2))
        tab.append((len(blob), len(y), 1 if g == 4 else 0, n, rms)); blob += b; wav += [rec, np.zeros(6000)]
        print('%-8s %5d samples  %5.1f dB' % (n, len(y), err), file=sys.stderr)
with open(sys.argv[1], 'w') as f:
    f.write('/* made by tools/pcm.py: do not edit */\n#pragma once\n#include <stdint.h>\nenum { PCM_SNARE = 0, PCM_CLOSED = 8, PCM_OPEN = 16, PCM_RIDE = 21, PCM_SHAKER, PCM_TAMB, PCM_CRASH, PCM_PERC, NPCM = 33 };\n')
    f.write('typedef struct { uint32_t at, n; uint8_t half; float g; } Pcm;       /* half: at half the rate */\nstatic const Pcm PCM[NPCM] = {\n')
    for a, n, h, nm, r in tab: f.write('    {%d, %d, %d, %.3ff},    /* %s */\n' % (a, n, h, min(2.0, .30 / r), nm))
    f.write('};\nstatic const uint8_t PCMD[%d] = {\n' % len(blob))
    for a in range(0, len(blob), 40): f.write(','.join(map(str, blob[a:a + 40])) + ',\n')
    f.write('};\n')
print(len(blob), 'bytes', file=sys.stderr)
if len(sys.argv) > 2:
    import scipy.io.wavfile as w; w.write(sys.argv[2], FS, np.concatenate(wav).astype(np.int16))
