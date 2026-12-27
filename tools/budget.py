#!/usr/bin/env python3
"""Who takes how much of the flash: song generator, instruments, picture (by the names in the built ELF)."""
import subprocess, pathlib
r = pathlib.Path(__file__).parent.parent; who = {}
for f in ('compose', 'synth', 'ui'):
    subprocess.check_call(['gcc', '-std=gnu99', '-O0', '-w', '-c', str(r / 'core' / (f + '.c')), '-o', '/tmp/b.o'])
    for l in subprocess.check_output(['nm', '/tmp/b.o']).decode().split('\n'):
        p = l.split()
        if len(p) == 3 and p[1] in 'tTrRdD': who[p[2].split('.')[0]] = f
tot = dict.fromkeys(('compose', 'synth', 'ui'), 0); pcm = lib = 0
for l in subprocess.check_output(['readelf', '-sW', str(r / 'app/build/edmmachine.elf')]).decode().split('\n'):
    p = l.split()
    if len(p) < 8 or p[3] not in ('FUNC', 'OBJECT'): continue
    p[2] = int(p[2], 0)
    n = p[7].split('.')[0]; a = int(p[1], 16)
    if n in who and not (p[3] == 'OBJECT' and 0x1C00000 <= a < 0x1C80000): tot[who[n]] += int(p[2]); pcm += int(p[2]) * (n == 'PCMD'); lib += int(p[2]) * (n[0] == 'L' and n[1:] in ('HOOK', 'BASS', 'ARP', 'CR', 'DRUM', 'FILL', 'PROG', 'FORM'))
a = sum(tot.values()); img = (r / 'app/build/edmmachine.bin').stat().st_size
for k, n in (('compose', 'song generator'), ('synth', 'instruments'), ('ui', 'picture and panel')): print('%-18s %7d B  %4.1f %%' % (n, tot[k], 100 * tot[k] / a))
print('library %d, samples %d; own %d B, platform %d B, image %d B of 581564' % (lib, pcm, a, img - a, img))
