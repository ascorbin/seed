#!/usr/bin/env python3
"""The digits (drawn here, for this machine: one line of ink that goes round square corners) and the small letters (Barlow Semi
Condensed SemiBold, OFL) as 4 bits a pixel: core/type.h"""
import sys, math, cairocffi as C, numpy as np
from PIL import Image, ImageDraw, ImageFont
W, H, S, R = 21, 54, 6.6, 8.5                       # a digit, its line, its corners
a, b, t, m, u = S / 2, W - S / 2, S / 2, H * .475, H - S / 2
D = {0: [[(a, t + 12), (a, t), (b, t), (b, u), (a, u), (a, t + 12), 'z']], 1: [[(3, t), (W / 2 + 2.4, t), (W / 2 + 2.4, H)]],
     2: [[(a, 14), (a, t), (b, t), (b, m), (a, m), (a, u), (W, u)]], 3: [[(a, 14), (a, t), (b, t), (b, m), (7, m)], [(b - 6, m), (b, m), (b, u), (a, u), (a, H - 14)]],
     4: [[(a, 0), (a, m + 6), (W, m + 6)], [(b, 0), (b, H)]], 5: [[(W, t), (a, t), (a, m), (b, m), (b, u), (a, u), (a, H - 14)]],
     6: [[(b, 14), (b, t), (a, t), (a, u), (b, u), (b, m), (a, m)]], 7: [[(0, t), (b, t), (b, 15), (W / 2 - 3, 36), (W / 2 - 3, H)]],
     8: [[(a, m - 9), (a, t), (b, t), (b, m), (a, m), (a, m - 9), 'z'], [(a, m + 9), (a, m), (b, m), (b, u), (a, u), (a, m + 9), 'z']], 9: [[(a, H - 14), (a, u), (b, u), (b, t), (a, t), (a, m), (b, m)]],
     10: [[(b, 14), (b, t), (a, t), (a, m), (b, m), (b, u), (a, u), (a, H - 14)]], 11: [[(W, t), (a, t), (a, u), (W, u)], [(a, m), (W - 3, m)]], 12: [[(0, t), (b, t), (b, u), (0, u)], [(a, 0), (a, H)]]}      # S, E, D for the name
def digit(n):
    s = C.ImageSurface(C.FORMAT_A8, W, H); c = C.Context(s); c.set_line_width(S); c.set_line_cap(C.LINE_CAP_BUTT); c.set_line_join(C.LINE_JOIN_MITER)
    for p in D[n]:
        z = p[-1] == 'z'; p = p[:-1] if z else p; c.move_to(*p[0])
        for i in range(1, len(p) - 1):
            (x0, y0), (x, y), (x1, y1) = p[i - 1], p[i], p[i + 1]; la, lb = math.hypot(x - x0, y - y0), math.hypot(x1 - x, y1 - y); r = min(R, la / 2 if i > 1 else la, lb / 2 if i < len(p) - 2 else lb)
            if n == 7 and i > 1: r = 3
            if n in (3, 8) and y == m: r = 3.5
            c.line_to(x - (x - x0) / la * r, y - (y - y0) / la * r); c.curve_to(x - (x - x0) / la * r * .42, y - (y - y0) / la * r * .42, x + (x1 - x) / lb * r * .42, y + (y1 - y) / lb * r * .42, x + (x1 - x) / lb * r, y + (y1 - y) / lb * r)
        c.line_to(*p[-1]); c.stroke()
    s.flush(); return np.frombuffer(bytes(s.get_data()), np.uint8).reshape(H, s.get_stride())[:, :W].copy()
def pack(im): v = [min(15, (int(x) + 8) // 17) for x in im.flatten()]; v += [0] * (len(v) & 1); return [v[i] | v[i + 1] << 4 for i in range(0, len(v), 2)]
dg = [digit(n) for n in range(13)]
CH = ' 0123456789:./-+#*ABCDEFGHIJKLMNOPQRSTUVWXYZacdeiklrs'
def font(px, h, asc):
    f = ImageFont.truetype(sys.argv[2], px); gl = []
    for ch in CH:
        w = max(1, math.ceil(f.getlength(ch) - (.35 if px < 14 else 0))); im = Image.new('L', (w, h), 0); ImageDraw.Draw(im).text((0, asc), ch, 255, font=f, anchor='ls'); g = np.array(im).astype(float)
        gl.append(np.minimum(255, g * (1.25 if px < 14 else 1)).astype(int))
    return gl
with open(sys.argv[1], 'w') as o:
    o.write('/* made by tools/type.py: do not edit */\n#pragma once\n#include <stdint.h>\n#define DW %d\n#define DH %d\nstatic const uint8_t DIG[13][%d] = {\n' % (W, H, (W * H + 1) // 2))
    for d in dg: o.write('{' + ','.join(map(str, pack(d))) + '},\n')
    o.write('};\nstatic const char LCH[] = "%s";\ntypedef struct { uint8_t h; const uint8_t *w; const uint16_t *at; const uint8_t *b; } Font;\n' % CH)
    for n, px, h, asc in (('BIG', 18, 14, 13), ('SMALL', 12, 10, 9)):
        gl = font(px, h, asc); at = 0; bl = []; ats = []
        for g in gl: ats.append(at); p = pack(g); bl += p; at += len(p)
        o.write('static const uint8_t %s_W[] = {%s};\nstatic const uint16_t %s_A[] = {%s};\nstatic const uint8_t %s_B[] = {%s};\nstatic const Font %s = {%d, %s_W, %s_A, %s_B};\n' % (n, ','.join(str(g.shape[1]) for g in gl), n, ','.join(map(str, ats)), n, ','.join(map(str, bl)), n, h, n, n, n))
if len(sys.argv) > 3: Image.fromarray(255 - np.concatenate([np.pad(d, ((4, 4), (3, 3))) for d in dg], 1)).resize((28 * 13 * 4, 62 * 4), 0).save(sys.argv[3])
