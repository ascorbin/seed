#!/usr/bin/env python3
"""The card picture, drawn anew at a higher resolution from the small one: tools/card.py docs/img/seed.png FONT.ttf OUT.png [SIZE]
The timeline's blocks come from the small picture; letters and digits are drawn from their outlines, at the places core/ui.c gives them."""
import sys, math, re, os, cairocffi as C, numpy as np
from PIL import Image, ImageDraw, ImageFont
here = os.path.dirname(os.path.abspath(__file__)); K = 8; W = 240
src = open(here + '/type.py').read(); ns = {'math': math, 'C': C, 'np': np}
exec(src[src.index('W, H, S, R'):src.index('def digit')], ns); D, S, R, H, m = ns['D'], ns['S'], ns['R'], ns['H'], ns['m']
im = Image.open(sys.argv[1]).convert('RGB'); bg = im.getpixel((1, 1)); ink = im.getpixel((35 - 3, 190)); ink = min((im.getpixel((x, 41 - 1)) for x in range(9, 230)), key=sum)
def F(px): return ImageFont.truetype(sys.argv[2], px)
small, big = F(12), F(18); sm, bm = F(12 * K), F(18 * K)
def adv(f, px, ch): return max(1, math.ceil(f.getlength(ch) - (.35 if px < 14 else 0)))
def wide(b, s): f, px = (big, 18) if b else (small, 12); return sum(adv(f, px, c) for c in s)
o = Image.new('RGB', (W * K, W * K), bg); d = ImageDraw.Draw(o)
o.paste(im.crop((0, 168, W, 208)).resize((W * K, 40 * K), 0), (0, 168 * K))
d.rectangle((8 * K, 40 * K, 232 * K - 1, 41 * K - 1), fill=ink)
def text(b, s, x, y, al=0, col=None):
    if al: x -= wide(b, s) // 2 if al == 1 else wide(b, s)
    f, px, big_f, asc = (big, 18, bm, 13) if b else (small, 12, sm, 9)
    for c in s: d.text((x * K, (y + asc) * K), c, fill=col or ink, font=big_f, anchor='ls', stroke_width=0 if b else 1); x += adv(f, px, c)
text(1, 'MINIMAL TECHNO', 8, 8); text(1, '124', 232, 8, 2); text(0, 'INTRO', 8, 27); text(0, 'D# DORIAN', 232, 27, 2)
for k, r in enumerate((('KNOB 1 GROUP', '2 SOUND', '3 LEVEL', 'KEYS PLAY'), ('SEL GENRE', 'LFO LIKES HISTORY', 'ENV SWAP'), ('SEQ ROLL LOOP', 'ARP KEYS', 'EDIT TEMPO KEY'), ('GLOBAL MIDI STEMS', 'FX RACK', 'SAVE SLOTS'))):
    gap = (W - 16 - sum(wide(0, s) for s in r)) // (len(r) - 1); x = 8
    for i, s in enumerate(r): last = i == len(r) - 1; text(0, s, 232 if last else x, 43 + 12 * k + (k > 0), 2 if last else 0); x += wide(0, s) + gap
NX = lambda i: 8 + i * 23 + i // 3 * 10
for i, s in enumerate(('PRESETS', 'ALGORITHM', 'SELECT')): text(0, s, NX(i * 3) + 33, 155, 1)
text(1, '0:30', 8, 209); text(1, '5:09', 232, 209, 2); text(0, 'KNOB 4 SCROLL', 120, 211, 1); text(0, 'PLAY STOPS', 8, 227); text(0, 'REC COMPOSES', 232, 227, 2)
w = wide(0, 'FAVORITE'); d.rectangle(((114 - w // 2) * K, 225 * K, (118 - w // 2 + w) * K - 1, 238 * K - 1), fill=ink); text(0, 'FAVORITE', 116, 227, 1, bg)
# digits: type.py's own drawing, larger
body = src[src.index('def digit'):src.index('def pack')].replace('C.ImageSurface(C.FORMAT_A8, W, H); c = C.Context(s);', 'C.ImageSurface(C.FORMAT_A8, W * K, H * K); c = C.Context(s); c.scale(K, K);').replace('reshape(H, s.get_stride())[:, :W]', 'reshape(H * K, s.get_stride())[:, :W * K]')
ns.update(K=K); exec(body, ns)
for i, c in enumerate('640404087'): g = Image.fromarray(ns['digit'](int(c))); o.paste(Image.new('RGB', g.size, ink), (NX(i) * K, 97 * K), g)
n = int(sys.argv[4]) if len(sys.argv) > 4 else 512; o.resize((n, n), Image.LANCZOS).save(sys.argv[3], optimize=True)
