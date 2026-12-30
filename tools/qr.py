#!/usr/bin/env python3
"""The squares that tests/link.c prints (letters, width, rows), read by a program that knows nothing of ours: tests/link | tools/qr.py. Needs zxing-cpp, numpy."""
import sys, numpy as np, zxingcpp
k = 0
for l in sys.stdin:
    w = l.split(); z = int(w[1]); m = np.array([[255 * (1 - (int(r, 16) >> i & 1)) for i in range(z)] for r in w[2:]], 'u1')
    b = zxingcpp.read_barcodes(np.pad(np.kron(m, np.ones((4, 4), 'u1')), 24, constant_values=255))
    assert b and b[0].text == 'HTTPS://OWIMAHN.DE/SEED/?' + w[0], (w[0], b and b[0].text); k += 1
print(k, 'squares read')
