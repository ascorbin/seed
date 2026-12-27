/* a great many numbers: is every song four to seven minutes long, whole, in tune with itself, unlike the others, and the same twice?
 * cc -std=gnu99 -O2 core/synth.c core/compose.c tests/songs.c -lm */
#include <stdio.h>
#include <stdlib.h>
#include "../core/song.h"
static uint32_t mix(uint32_t h, uint32_t x) { return (h ^ x) * 0x9E3779B1u; }
static uint32_t sum(void) { uint32_t h = 2166136261u, i; const uint8_t *p = (const uint8_t *)song.ev; for (i = 0; i < song.nev * sizeof(Ev); i++) h = mix(h, p[i]); p = (const uint8_t *)song.part; for (i = 0; i < song.npart * sizeof song.part[0]; i++) h = mix(h, p[i]); return h; }
static int cmp(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
int main(int c, char **v)
{
    int N = c > 1 ? atoi(v[1]) : 20000, k, i, bad = 0, st[NSTYLE] = {0}, mn = 9999, mx = 0, dup = 0; uint32_t *h = malloc((size_t)N * 4), evmax = 0, voxmax = 0; double clash = 0, notes = 0, empty = 0, bars = 0, secs = 0, lo = 0, dens = 0;
    for (k = 0; k < N; k++) {
        uint32_t n = k < N / 2 ? (uint32_t)k : (uint32_t)(((uint64_t)k * 7919u * 104729u) % 1000000000u), s, a; static uint8_t seen[MAXBAR + 1]; int8_t *cv = 0; uint32_t ce = 0;
        cp_begin(n); while (cp_step() < 100) ; s = song_seconds(); h[k] = sum();
        if (k % 50 == 0) { cp_begin(n); while (cp_step() < 100) ; if (sum() != h[k]) { bad++; printf("FAIL %u: not the same twice\n", n); } }
        if ((int)s < mn) mn = (int)s; if ((int)s > mx) mx = (int)s; secs += s; st[song.style]++; if (cp_style(n) != song.style) { bad++; printf("FAIL %u: style\n", n); }
        if (s < 240 || s > 420) { bad++; if (bad < 20) printf("FAIL %u: %u s (%s, %d bars)\n", n, s, style_name(song.style), song.bars); }
        if (song.nev >= MAXEV || song.nvox >= MAXVOX || song.bars > MAXBAR || song.nsec > MAXSEC || song.npart >= MAXPART) { bad++; printf("FAIL %u: too big\n", n); }
        if (song.nev > evmax) evmax = song.nev; if (song.nvox > voxmax) voxmax = song.nvox;
        for (i = 0; i <= MAXBAR; i++) seen[i] = 0;
        for (a = 0; a < song.nev; a++) {
            const Ev *e = &song.ev[a]; int ch = e->ci & 7, g = e->gate >= 200 ? (e->gate - 198) * 48 : e->gate;
            if (a && e->t < song.ev[a - 1].t) { bad++; printf("FAIL %u: out of order\n", n); break; }
            if (e->t / TPBAR >= song.bars) { bad++; printf("FAIL %u: after the end\n", n); break; }
            seen[e->t / TPBAR] = 1;
            if (ch == C_CHORD) { cv = song.vox[e->note]; ce = e->t + (uint32_t)g; if (cv[0] < 1 || cv[0] > 5) { bad++; printf("FAIL %u: chord\n", n); } }
            if ((ch == C_LEAD || ch == C_PLUCK) && (e->note < 36 || e->note > 96)) { bad++; printf("FAIL %u: note %d\n", n, e->note); }
            if (ch == C_BASS && (e->note < 26 || e->note > 64)) { bad++; printf("FAIL %u: bass %d\n", n, e->note); }
            if (ch == C_LEAD && cv && e->t < ce && g >= 20) { int q, r = 0; for (q = 1; q <= cv[0]; q++) r |= ((e->note - cv[q]) % 12 + 12) % 12 == 1; clash += r; notes++; if (e->note > 88) lo++; }
        }
        for (i = 0; i < song.bars; i++) empty += !seen[i]; bars += song.bars; dens += (double)song.nev / song.bars;
    }
    qsort(h, (size_t)N, 4, cmp); for (k = 1; k < N; k++) dup += h[k] == h[k - 1];
    printf("%d songs, %d failed; %d:%02d to %d:%02d, mean %.0f s; at most %u events, %u chords; %d alike; lead rubs on %.2f %% of long notes; very high %.2f %%; empty bars %.2f %%; %.0f events a bar\n", N, bad, mn / 60, mn % 60, mx / 60, mx % 60, secs / N, evmax, voxmax, dup, 100 * clash / notes, 100 * lo / notes, 100 * empty / bars, dens / N);
    for (i = 0; i < NSTYLE; i++) printf("%s %d  ", style_name(i), st[i]); puts("");
    return bad != 0;
}
