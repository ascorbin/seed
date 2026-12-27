/* The forge: makes the library the composer on the FM-1 works with (core/lib.h). It invents a great many phrases, judges each
 * by the rules of the trade and keeps the best of every kind: not the best few, which would all sound alike, but the best one in
 * each cell of a map (how dense, how syncopated, how wide ...). A computer can do in a minute what the FM-1 could not do in a day.
 *   cc -O2 tools/forge.c -lm -o forge && ./forge core/lib.h */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
static uint64_t S = 88172645463325252ull;
static uint32_t r32(void) { S ^= S << 13; S ^= S >> 7; S ^= S << 17; return (uint32_t)(S >> 20); }
static int R(int n) { return (int)(r32() % (uint32_t)n); }
static double U(void) { return r32() / 4294967296.0; }
static int P(double p) { return U() < p; }
#define PICK(a) a[R((int)(sizeof a / sizeof *a))]
static double bell(double x, double m, double s) { double d = (x - m) / s; return exp(-d * d); }
static int met(int s) { s &= 15; return s == 0 ? 4 : s == 8 ? 3 : s % 4 == 0 ? 2 : s % 2 == 0 ? 1 : 0; }
static double synco(const uint8_t *on, int n)       /* onsets on weak places that hold over a strong one */
{
    int i, k; double q = 0, c = 0;
    for (i = 0; i < n; i++) if (on[i]) { c++; for (k = 1; k < 4; k++) { if (on[(i + k) % n]) break; if (met(i + k) > met(i)) { q += met(i + k) - met(i); break; } } }
    return c ? q / c : 0;
}
/* ---- the map ---- */
typedef struct { double f; uint8_t d[64]; } It;
#define CELLS 4096
static It cell[CELLS];
static void clear_(void) { int i; for (i = 0; i < CELLS; i++) cell[i].f = -1; }
static void offer(int c, double f, const uint8_t *d, int n) { c = ((c % CELLS) + CELLS) % CELLS; if (f > cell[c].f) { cell[c].f = f; memcpy(cell[c].d, d, (size_t)n); } }
static int byf(const void *a, const void *b) { double x = ((const It *)a)->f, y = ((const It *)b)->f; return x < y ? 1 : x > y ? -1 : 0; }
static int harvest(FILE *o, int want, int n, int far_, void (*emit)(FILE *, const uint8_t *))
{
    static It got[4096]; int i, j, k = 0, pass; double worst = 9;
    qsort(cell, CELLS, sizeof *cell, byf);
    for (pass = far_; pass >= 0 && k < want; pass--) for (i = 0; i < CELLS && k < want; i++) {
        int ok = 1;
        if (cell[i].f < 0) continue;
        for (j = 0; j < k && ok; j++) { int d = 0, q; for (q = 0; q < n; q++) d += got[j].d[q] != cell[i].d[q]; if (d <= pass) ok = 0; }
        if (ok) { got[k++] = cell[i]; if (cell[i].f < worst) worst = cell[i].f; cell[i].f = -1; }
    }
    if (k < want) fprintf(stderr, "  only %d of %d\n", k, want);
    for (i = 0; i < want; i++) emit(o, got[i % (k ? k : 1)].d);
    fprintf(stderr, "  %d kept, worst %.2f best %.2f\n", k, worst, got[0].f);
    return k;
}
static void raw32(FILE *o, const uint8_t *d) { int i; fputc('{', o); for (i = 0; i < 32; i++) fprintf(o, "%d,", d[i]); fputs("},\n", o); }

/* ---- melodies: 32 steps; 0 rest, 1..30 a degree (8 is the tonic, 15 the one above), 31 held; +32 accent ---- */
typedef struct { const char *nm; const char *t[7]; double dmin, dmax, syn, len, step; int rng; } HC;
static const HC HK[10] = {
    {"euphoric", {"x.x.x.x.x.x.x.x.", "x..x..x.x..x..x.", "x.x.x..x..x.x.x.", "x...x.x.x...x.x.", "x.xx.xx.x.xx.xx.", "x..x.x..x..x.x..", "x.x..x.x.x..x.x."}, 12, 22, 0.5, 0.3, 0.6, 9},
    {"three",    {"x..x..x...x...x.", "x..x..x..x..x.x.", "x..x..x.x..x..x.", "x..x..x.....x.x.", "..x..x..x..x..x.", "x..x...x..x.x...", "x..x..x...x.x..."}, 8, 16, 1.2, 0.5, 0.55, 9},
    {"long",     {"x.......x.......", "x.....x.....x...", "x...........x.x.", "x.....x.........", "x...x...........", "x.........x.x...", "........x...x..."}, 3, 9, 0.5, 0.9, 0.6, 8},
    {"riff",     {"x.xx.xx.x.xx.x.x", "xx.x.xx.xx.x.x..", "x.x.xx.x..xx.xx.", "xxx.x.x.xxx..x..", "x..xx.x.x..xx.xx", "x.xx..xx.xx.x.x.", ".xx.xx.x.xx.xx.x"}, 15, 26, 0.6, 0.15, 0.45, 8},
    {"call",     {"x..x..x.........", "..x.x.x.........", "x.x...x.........", "....x..x..x.....", "x.xx.x..........", "......x.x.x..x..", "x...x.x........."}, 4, 10, 0.8, 0.3, 0.5, 7},
    {"island",   {"x..x..x...x..x..", "..x..x..x.x.....", "x..x....x..x....", "..x...x...x..x..", "x...x..x..x.....", "..x.x..x..x.x...", "x..x.x....x.x..."}, 7, 15, 1.0, 0.35, 0.65, 8},
    {"half",     {"x.....x...x.....", "x.......x..x..x.", "x..x............", "x.x.x.....x.....", "x.....x.....x.x.", "x...x...x..x..x.", "x.....x..x......"}, 5, 13, 0.7, 0.6, 0.5, 10},
    {"roll",     {"x..x..x..x..x...", "x...x..x....x..x", "x.x..x..x.x..x..", "..x..x....x..x..", "x......x..x.....", "x..x....x.x.....", "x.x.x...x..x...."}, 7, 17, 1.0, 0.4, 0.55, 9},
    {"blips",    {"x......x........", "...x......x.....", "x..x............", "......x..x......", "..x.......x..x..", "x.........x.....", "...x..x......x.."}, 2, 9, 1.1, 0.15, 0.35, 6},
    {"strange",  {"x...x..x.xx.....", "..xx.......x...x", "x....x....x....x", ".x...xx..x.....x", "xx.....x...x....", "x..x.x........xx", "....x.xx....x..."}, 4, 15, 1.2, 0.35, 0.25, 13}};
static double hook_score(const uint8_t *h, const HC *c, int *key)
{
    uint8_t on[32]; int nt[32], at[32], n = 0, i, k, lo = 99, hi = 0, hiat = 0, his = 0, pc[7] = {0};
    double f = 0, w = 0, st = 0, sm = 0, lp = 0, rep = 0, ent = 0, r1 = 0, p1 = 0, r1n = 0, cell_ = 0, sy, len = 0;
    for (i = 0; i < 32; i++) { int v = h[i] & 31; on[i] = v && v != 31; if (on[i]) { nt[n] = v; at[n++] = i; pc[(v + 6) % 7]++; if (v < lo) lo = v; if (v > hi) { hi = v; hiat = i; his = 1; } else if (v == hi) his++; } if (v == 31) len++; }
    if (n < c->dmin || n > c->dmax) return -1;
    for (i = 0; i < n; i++) { double q = met(at[i]) + 0.3; int d = (nt[i] + 6) % 7; w += q; st += q * (d == 0 || d == 4 ? 1.0 : d == 2 ? 0.95 : d == 1 || d == 6 ? 0.35 : d == 5 ? 0.45 : 0.1); }
    for (i = 0; i + 1 < n; i++) { int d = abs(nt[i + 1] - nt[i]); if (d == 1 || d == 2) sm++; if (d == 0) rep++; if (d > 4) { lp++; if (i + 2 < n) { int b = nt[i + 2] - nt[i + 1], a = nt[i + 1] - nt[i]; if (a * b > 0) lp += 1.5; } } if (d > 7) lp += 3; }
    for (i = 0; i < 16; i++) { r1 += on[i] == on[i + 16]; if (on[i] && on[i + 16]) { r1n++; p1 += (h[i] & 31) == (h[i + 16] & 31); } }
    for (i = 0; i < 7; i++) if (pc[i]) { double q = (double)pc[i] / n; ent -= q * log2(q); }
    for (i = 0; i + 3 < n; i++) for (k = i + 2; k + 2 < n; k++) if (nt[i + 1] - nt[i] == nt[k + 1] - nt[k] && nt[i + 2] - nt[i + 1] == nt[k + 2] - nt[k + 1] && at[i + 1] - at[i] == at[k + 1] - at[k]) { cell_++; break; }
    sy = synco(on, 32);
    f += 2.2 * bell(st / w, 0.80, 0.16);
    f += 1.6 * bell(sm / (n - 1), c->step, 0.22) - 0.5 * lp / n * 4;
    f += 1.0 * bell(rep / (n - 1), 0.15, 0.2);
    f += 1.6 * bell(r1 / 16, 0.86, 0.14) + 1.2 * bell(r1n ? p1 / r1n : 0, 0.55, 0.3);
    f += 1.3 * bell(ent, 1.9, 0.5) + 1.0 * bell(hi - lo, c->rng - 1, 2.2);
    f += 0.8 * bell(sy, c->syn, 0.5) + 0.7 * bell(len / 32, c->len, 0.3);
    f += 0.7 * (his <= 2) + 0.7 * bell(hiat / 31.0, 0.65, 0.3);
    f += 0.9 * bell(cell_ / (n > 4 ? n - 3 : 1), 0.5, 0.35);
    k = (nt[n - 1] + 6) % 7; f += (k == 0 || k == 4 || k == 1 ? 0.7 : 0) - (k == 3 ? 0.4 : 0);
    if (abs(nt[n - 1] - nt[0]) > 6) f -= 0.5;
    if (hi > 23 || lo < 4) f -= 2;
    *key = (n - (int)c->dmin) / 2 * 5 + (int)fmin(sy * 3, 4);
    *key = (*key * 4 + abs(hi - lo) / 3) * 5 + (nt[0] + 6) % 7 % 5; *key = *key * 3 + (nt[n / 2] > nt[0] ? 0 : nt[n / 2] < nt[0] ? 1 : 2);
    return f;
}
static void hook_make(uint8_t *h, const HC *c)
{
    char a[17], b[17]; int i, k, cur, bar, dir, cn, ce[8]; uint8_t bars[2][16];
    static const int start[] = {8, 10, 12, 12, 15, 15, 17, 19, 8, 13, 14}, iv[] = {1, 1, -1, -1, 2, -2, 0, 3, -3, 4, -4, 1, -1, 2, -2, 5, 7};
    strcpy(a, PICK(c->t)); strcpy(b, P(0.65) ? a : PICK(c->t));
    for (i = 0; i < 16; i++) { if (P(0.05)) a[i] = a[i] == 'x' ? '.' : 'x'; }
    if (P(0.65)) memcpy(b, a, 16);
    for (i = 0; i < 16; i++) if (P(i > 9 ? 0.16 : 0.03)) b[i] = b[i] == 'x' ? '.' : 'x';
    cn = 2 + R(4); for (i = 0; i < cn; i++) ce[i] = PICK(iv);        /* a cell of intervals that comes back */
    cur = PICK(start); dir = 0; k = 0;
    for (bar = 0; bar < 2; bar++) {
        const char *t = bar ? b : a; int st = cur;
        for (i = 0; i < 16; i++) {
            if (t[i] != 'x') { bars[bar][i] = 0; continue; }
            bars[bar][i] = (uint8_t)(cur < 2 ? 2 : cur > 24 ? 24 : cur);
            cur += k < cn * 3 || P(0.7) ? ce[k % cn] : PICK(iv); k++;
            if (cur > 20) cur -= 2 + R(3); if (cur < 6) cur += 2 + R(3);
            if (P(0.35)) { int d = (cur + 6) % 7; if (d == 3 || d == 5) cur--; else if (d == 1 && P(0.5)) cur++; }
        }
        if (bar == 0 && P(0.75)) { int tr = P(0.55) ? 0 : PICK(iv) / 2, cut = 6 + R(8); (void)st; for (i = 0; i < 16; i++) if (b[i] == 'x') { if (i < cut && a[i] == 'x') bars[1][i] = (uint8_t)(bars[0][i] + tr); else { int d = i ? bars[1][i - 1] : 0, q = i; while (q > 0 && !d) d = bars[1][--q]; if (!d) d = bars[0][0]; if (!d) d = 12; d += PICK(iv); if (i > 11 && P(0.5)) d = P(0.5) ? 8 : 12; bars[1][i] = (uint8_t)(d < 2 ? 2 : d > 24 ? 24 : d); } } else bars[1][i] = 0; break; }
    }
    (void)dir;
    for (i = 0; i < 32; i++) h[i] = bars[i >> 4][i & 15];
    for (i = 0; i < 32; i++) if (h[i] && h[i] != 31) {
        int l = 1, m; while (i + l < 32 && !h[i + l]) l++;
        m = P(c->len) ? l : 1 + R(l); if (m > 14) m = 14;
        for (k = 1; k < m; k++) h[i + k] = 31;
        if (met(i) >= 2 ? P(0.4) : P(0.2)) h[i] |= 32;
    }
}
/* ---- basses: 32 steps; 0 rest, else bits 0-3 tone (1 root 2 fifth 3 octave 4 third 5 seventh 6 leading into the next chord
 * 7 fourth 8 second octave fifth 9 low fifth), bit 4 slide, bits 5-7 length: 1 2 3 4 6 8 12 16 steps ---- */
static const int BL[8] = {1, 2, 3, 4, 6, 8, 12, 16};
typedef struct { const char *nm; const char *t[6]; double dmin, dmax, syn, len, slide, col; } BC;
static const BC BS[15] = {
    {"offbeat", {"..x...x...x...x.", "..x...x...x...xx", "..x..xx...x...x.", "..xx..x...xx..x.", "..x...x..xx...x.", "..x...x...x..xx."}, 7, 14, 1.0, .6, .03, .25},
    {"roll16",  {".xxx.xxx.xxx.xxx", ".xxx.xxx.xxx.xxx", ".xxx.xxx.xxx.xx.", ".xx..xxx.xxx.xxx", ".xxx.x.x.xxx.xxx", ".xxx.xxx.x.x.xxx"}, 18, 24, .3, .1, .02, .12},
    {"house",   {"x..x..x...x..x..", "..x..x.x..x..x..", "x..x...x..x...x.", "x.....x..x..x.x.", "..xx..x...x.x..x", "x..x..x.x...x..x"}, 8, 16, .9, .35, .05, .35},
    {"disco",   {"x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.xx", "x.xxx.x.x.x.x.x.", "x.x.xxx.x.x.x.x.", "x.x..xx.x.x..xx.", "x..xx.x.x..xx.x."}, 12, 22, .3, .4, .03, .6},
    {"acid",    {"x.xx.xx.x.xx.xxx", "xxx.xx.xxx.xxx.x", "x.xxx.xxx.x.xx.x", "xx.xx.xxx.xx.x.x", "x..xxx.xx.xx.x.x", "xxxxxx.xx.xxxxx."}, 17, 28, .4, .2, .28, .55},
    {"sustain", {"x...............", "x.......x.......", "x.............x.", "x...........x...", "x.....x.........", "x.........x....."}, 2, 6, .3, 1, .12, .2},
    {"reese",   {"x.....x...x.....", "x..x......x.....", "x.........x..x..", "x.....x.........", "x..x..x.........", "x.........x.x..."}, 4, 9, .8, .9, .15, .35},
    {"wobble",  {"x.......x..x....", "x...x.......x.x.", "x.....x.x.......", "x..x..x.....x...", "x...x...x.x.x.x.", "x.......x.....x."}, 4, 12, .5, .8, .1, .4},
    {"garage",  {"x..x..x...x..x..", "x.....x..x...x..", "x..x.....xx...x.", "...x..x...x..x..", "x...x..x..x.....", "x..x......x..x.x"}, 6, 14, 1., .45, .1, .4},
    {"gallop",  {"..xx..xx..xx..xx", ".xx..xx..xx..xx.", "..x.xx..x.xx..x.", "..xx..xx..x.xxx.", ".xx.xx.xx.xx.xx.", "..xx.xxx..xx.xxx"}, 14, 22, .5, .25, .02, .2},
    {"pedal",   {"x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx", "x..x..x..x..x.x.", "x.xxx.xxx.xxx.xx", ".xx..xx..xx..xx.", "x..xx..xx..xx.x."}, 11, 32, .5, .2, .02, .15},
    {"eight08", {"x.........x.....", "x......x..x.....", "x..x......x.....", "x.....x.........", "x..x..x.........", "x.........x..x.."}, 3, 9, .8, .9, .3, .3},
    {"rolling", {".xxx.xxx.xxx.xxx", ".xx..xx..xx..xx.", "..xx.xx...xx.xx.", ".x.x.x.x.x.x.x.x", ".xxx.x.x.xxx.x..", "..xx..x...xx..x."}, 13, 26, .6, .15, .04, .2},
    {"sparse",  {"...x......x.....", "..x....x........", "......x...x.....", "...x..x.......x.", "..x.......x..x..", "x......x........"}, 3, 10, 1.1, .3, .12, .4},
    {"strange", {"x....x....x....x", "x..xx......x.x..", "..x.xx....x.....", "x......xx...x...", ".x..x.x.....xx..", "x.x....x..x....."}, 6, 16, 1.1, .4, .2, .6}};
static double bass_score(const uint8_t *b, const BC *c, int *key)
{
    uint8_t on[32]; int i, n = 0, tn[12] = {0}, sl = 0, last = 0, big = 0; double f = 0, r = 0, p = 0, q = 0, len = 0, w = 0, root = 0, col, sy;
    for (i = 0; i < 32; i++) { int t = b[i] & 15; on[i] = t != 0; if (t) { static const int H[10] = {0, 0, 4, 7, 2, 6, -1, 3, 11, -3}; n++; tn[t]++; sl += b[i] >> 4 & 1; len += BL[b[i] >> 5]; w += met(i) + .4; root += (met(i) + .4) * (t == 1 ? 1 : t == 3 ? .8 : t == 2 || t == 9 ? .5 : 0); if (last && abs(H[t] - H[last]) > 8) big++; last = t; } }
    if (n < c->dmin || n > c->dmax) return -1;
    for (i = 0; i < 16; i++) { r += on[i] == on[i + 16]; if (on[i] && on[i + 16]) { q++; p += b[i] == b[i + 16]; } }
    col = 1 - (double)tn[1] / n; sy = synco(on, 32);
    f += 2 * bell(root / w, 1 - c->col * .7, .2) + 1.5 * bell(col, c->col, .18) + 1.5 * bell(r / 16, .9, .12) + bell(q ? p / q : 0, .7, .3);
    f += 1.2 * bell(sy, c->syn, .45) + bell(len / 32, c->len, .25) + .8 * bell((double)sl / n, c->slide, .12) - .4 * big;
    for (i = 0; i < 32; i++) if (on[i]) break;
    f += (b[i] & 15) == 1 ? .8 : 0;
    if (tn[6] > 1) f -= .5; for (i = 0; i < 28; i++) if ((b[i] & 15) == 6) f -= .8;
    *key = ((n - (int)c->dmin) * 5 + (int)fmin(sy * 3, 4)) * 5 + (int)(col * 5); *key = (*key * 4 + (int)fmin(len / 9, 3)) * 3 + sl % 3;
    return f;
}
static void bass_make(uint8_t *b, const BC *c)
{
    char a[33]; int i, k; static const int col[] = {3, 3, 3, 2, 2, 5, 5, 4, 7, 9, 8};
    memcpy(a, PICK(c->t), 16); memcpy(a + 16, P(.7) ? a : PICK(c->t), 16);
    for (i = 0; i < 32; i++) if (P(i > 26 ? .2 : i > 12 && i < 16 ? .08 : .03)) a[i] = a[i] == 'x' ? '.' : 'x';
    for (i = 0; i < 32; i++) {
        int l = 1, t, g; if (a[i] != 'x') { b[i] = 0; continue; }
        while (i + l < 32 && a[i + l] != 'x') l++;
        t = P(c->col) ? PICK(col) : 1; if (i > 27 && P(.25)) t = 6;
        if (i >= 16 && i < 28 && b[i - 16] && P(.75)) t = b[i - 16] & 15;
        g = P(c->len) ? l : 1 + R(l); for (k = 7; k > 0 && BL[k] > g; k--) ;
        b[i] = (uint8_t)(t | (P(c->slide) ? 16 : 0) | k << 5);
    }
}
/* ---- arpeggios: 32 nibbles; 0 rest, 1..14 the chord's tones from below, going up over the octaves ---- */
static void arp_make(uint8_t *d, int c)
{
    int i, len, cyc[16], n, base = 1 + R(4), x = base; static const int L0[] = {4, 8, 8, 16, 6}, L1[] = {3, 5, 6, 7, 3, 12}, L2[] = {8, 16, 6};
    char g[16];
    len = c == 1 ? PICK(L1) : c == 0 || c == 4 ? PICK(L0) : c == 5 ? 2 + 2 * R(3) : c == 6 ? 5 + 2 * R(4) : PICK(L2);
    for (i = 0; i < 16; i++) { n = c == 0 ? (P(.7) ? 1 : -1) : c == 4 ? (i / 3 % 2 ? -1 : 1) * (1 + P(.2)) : c == 5 ? (i & 1 ? 1 + R(4) : -(1 + R(4))) : R(5) - 2; if (c == 6) n = R(7) - 3; if (c == 7) n = R(9) - 4; cyc[i] = x; x += n; while (x > 10) x -= 4 + R(3); while (x < 1) x += 3; }
    { int e = c == 2 ? 5 + R(6) : c == 3 ? 3 + R(4) : c == 6 ? 9 + R(5) : c == 7 ? 2 + R(3) : 16, ro = R(4); for (i = 0; i < 16; i++) g[i] = (char)((i * e) % 16 < e); for (i = 0; i < ro; i++) { char q = g[15]; memmove(g + 1, g, 15); g[0] = q; } if (c < 2 || c > 3) for (i = 0; i < 16; i++) if (P(.08)) g[i] = 0; }
    for (i = 0; i < 32; i++) d[i] = (uint8_t)(g[i & 15] ? cyc[i % len] : 0);
    if (P(.5)) for (i = 24 + R(4); i < 32; i++) if (d[i]) { int v = d[i] + R(5) - 2; d[i] = (uint8_t)(v < 1 ? 1 : v > 12 ? 12 : v); }
}
static double arp_score(const uint8_t *d, int c, int *key)
{
    int i, n = 0, last = 0, lo = 20, hi = 0, rp = 0, j = 0, u[16] = {0}, k = 0, up = 0; double f = 0; uint8_t on[32];
    static const double dn[8] = {29, 28, 18, 10, 28, 27, 21, 6};
    for (i = 0; i < 32; i++) { on[i] = d[i] != 0; if (d[i]) { n++; if (last) { rp += last == d[i]; if (abs(last - d[i]) > 5) j++; up += d[i] > last; } last = d[i]; u[last]++; if (last < lo) lo = last; if (last > hi) hi = last; } }
    for (i = 0; i < 16; i++) k += u[i] > 0;
    if (n < 3) return -1;
    f = 2 * bell(n, dn[c], 4) + bell(hi - lo, c == 5 ? 4 : 6, 2.5) + bell(k, c == 5 ? 3 : 6, 2) + bell((double)rp / n, .06, .15) + bell((double)j / n, .06, .12) + (on[0] ? .6 : 0) + .6 * bell(hi, 8, 3);
    *key = (((n / 3) * 5 + (hi - lo) / 2) * 4 + (int)fmin(synco(on, 32) * 2, 3)) * 5 + k % 5; *key = *key * 3 + up * 3 / (n + 1);
    return f;
}
static void nib32(FILE *o, const uint8_t *d) { int i; fputc('{', o); for (i = 0; i < 32; i += 2) fprintf(o, "%d,", d[i] | d[i + 1] << 4); fputs("},\n", o); }
/* ---- chord rhythms: 32 x 2 bits; 0 rest 1 hit 2 held 3 accented hit ---- */
static const char *const CR[8][6] = {
    {"x---------------", "x-------x-------", "x-----------x---", "x-------------x-", "x-----x---------", "x---------x-----"},
    {"..x...x...x...x.", "..x...x...x...xx", "..x-..x-..x-..x-", "..x...x..xx...x.", "..xx..x...xx..x.", "..x...x-..x...x."},
    {"x..x..x...x..x..", "...x..x....x..x.", "x..x......x.....", "..x..x....x..x..", "x......x..x.....", "x-.x-...x-.x-..."},
    {"xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx", "x.x.xx.xx.x.xx.x", "xx.xx.xx.xx.xx.x", "x.xx.xx.x.xx.xx.", "xxx.xxx.xxx.xx.x"},
    {"x--x--x-x--x--x-", "x-----x-x-----x-", "x--x--x---x-x-x-", "x---x-x---x-x---", "x--x--x--x--x-x-", "x-x-x-----x-x-x-"},
    {"x..x-....x..x-..", "..x-...x..x-....", "x-...x..x-...x..", "...x-..x-...x-..", "x..x..x-....x...", "..x..x-...x..x-."},
    {"x--x--x-----x---", "x--x--x---x---x-", "x--x--x-----x-x-", "x-----x--x--x---", "x--x-----x--x---", "x--x--x-x--x----"},
    {"x---x---x---x---", ".x-..x-..x-..x-.", "x-..x-..x-..x-..", ".xxx.xxx.xxx.xxx", "x---x---x---x-x-", ".x--.x--.x--.x--"}};
static void cr_make(uint8_t *d, int c)
{
    char a[33]; int i;
    memcpy(a, PICK(CR[c]), 16); memcpy(a + 16, P(.65) ? a : PICK(CR[c]), 16); a[32] = 0;
    for (i = 0; i < 32; i++) if (P(i > 25 ? .16 : .025)) a[i] = "x.-x"[R(4)]; 
    for (i = 0; i < 32; i++) { if (a[i] == '-' && (i == 0 || a[i - 1] == '.')) a[i] = '.'; d[i] = a[i] == 'x' ? (P(met(i) > 1 ? .5 : .2) ? 3 : 1) : a[i] == '-' ? 2 : 0; }
}
static double cr_score(const uint8_t *d, int c, int *key)
{
    static const double dn[8] = {3, 9, 9, 24, 13, 9, 9, 9}, sy_[8] = {.2, 1.2, 1, .4, .9, 1, 1, .4}; uint8_t on[32]; int i, n = 0, ac = 0, h = 0, r = 0; double sy;
    for (i = 0; i < 32; i++) { on[i] = d[i] & 1; n += on[i]; ac += d[i] == 3; h += d[i] == 2; } for (i = 0; i < 16; i++) r += on[i] == on[i + 16];
    if (!n) return -1; sy = synco(on, 32);
    *key = ((n * 5 + (int)fmin(sy * 3, 4)) * 5 + h / 7) * 4 + ac % 4;
    return 2 * bell(n, dn[c], 3) + 1.5 * bell(sy, sy_[c], .5) + bell(r / 16., .9, .15) + .5 * bell((double)ac / n, .35, .3);
}
static void two32(FILE *o, const uint8_t *d) { int i; fputc('{', o); for (i = 0; i < 32; i += 4) fprintf(o, "%d,", d[i] | d[i + 1] << 2 | d[i + 2] << 4 | d[i + 3] << 6); fputs("},\n", o); }
/* ---- drums: nine lanes of 32 bits: kick, snare, ghost, closed, open, ride or shaker, percussion 1 and 2, accents ---- */
typedef struct { const char *nm; const char *k[4], *s[3], *c[4], *o[3], *r[3]; double pd, gd, kv; } DC;
static const DC DR[16] = {
    {"house",  {"x...x...x...x...", "x...x...x...x...", "x...x...x...x...", "x...x...x...x..x"}, {"....x.......x...", "....x.......x...", "....x.......x..x"}, {"..x...x...x...x.", "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx", "..xx..xx..xx..xx"}, {"..x...x...x...x.", "..x...x...x...x.", "......x.......x."}, {"xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x.", "x.xxx.xxx.xxx.xx"}, .22, .08, .02},
    {"techno", {"x...x...x...x...", "x...x...x...x...", "x...x...x...x...", "x...x...x...x.x."}, {"....x.......x...", "............x...", "................"}, {"..x...x...x...x.", ".xxx.xxx.xxx.xxx", "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx"}, {"..x...x...x...x.", "......x.......x.", "..x...x...x...x."}, {"x...x...x...x...", "x.x.x.x.x.x.x.x.", "..x...x...x...x."}, .28, .06, .01},
    {"trance", {"x...x...x...x...", "x...x...x...x...", "x...x...x...x...", "x...x...x...x..."}, {"....x.......x...", "....x.......x...", "....x.......x.x."}, {"..x...x...x...x.", "x.xxx.xxx.xxx.xx", "xxxxxxxxxxxxxxxx", "..xx..xx..xx..xx"}, {"..x...x...x...x.", "..x...x...x...x.", "..x...x...x...x."}, {"x...x...x...x...", "x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx"}, .15, .04, .01},
    {"psy",    {"x...x...x...x...", "x...x...x...x...", "x...x...x...x...", "x...x...x...x..."}, {"....x.......x...", "....x.......x...", "............x..."}, {"..x...x...x...x.", "x.x.x.x.x.x.x.x.", ".xxx.xxx.xxx.xxx", "..xx..x...xx..x."}, {"..x...x...x...x.", "..x...x...x...x.", "......x...x...x."}, {"xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx", "x.x.x.x.x.x.x.x."}, .25, .04, .01},
    {"electro",{"x...x...x...x...", "x...x..xx...x...", "x...x...x.x.x...", "x..xx...x...x..x"}, {"....x.......x...", "....x.......x...", "....x..x....x..."}, {"x.x.x.x.x.x.x.x.", "..x...x...x...x.", "xxxxxxxxxxxxxxxx", "x.xx..xxx.xx..xx"}, {"..x...x...x...x.", "......x.......x.", "...x..x....x..x."}, {"x.x.x.x.x.x.x.x.", "x...x...x...x...", "..x...x...x...x."}, .22, .1, .05},
    {"half",   {"x...............", "x..x............", "x.....x..x......", "x.........x....."}, {"........x.......", "........x.......", "........x......x"}, {"x.x.x.x.x.x.x.x.", "x..x..x.x..x..x.", "xxxxxxxxxxxxxxxx", "x.x...x.x.x...x."}, {"......x.........", "..............x.", "......x.......x."}, {"x...x...x...x...", "x.x.x.x.x.x.x.x.", "................"}, .16, .12, .06},
    {"trap",   {"x......x..x.....", "x.........x..x..", "x..x......x.....", "x.....x...x....."}, {"........x.......", "........x.......", "........x......."}, {"x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx", "x.x.xxx.x.x.x.xx", "x.xxx.x.x.xxx.x."}, {"......x.........", "..........x.....", "..............x."}, {"................", "x.......x.......", "................"}, .2, .05, .05},
    {"dnb",    {"x.........x.....", "x..x......x.....", "x.........x..x..", "x.....x...x....."}, {"....x.......x...", "....x.......x...", "....x.......x..."}, {"x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx", "x.x.xx.xx.x.xx.x", "x.xxx.xxx.xxx.xx"}, {"......x.........", "..x.......x.....", "..............x."}, {"x.x.x.x.x.x.x.x.", "x...x...x...x...", "xxxxxxxxxxxxxxxx"}, .15, .25, .04},
    {"garage", {"x.........x.....", "x......x..x.....", "x.....x...x....x", "x..x......x....."}, {"....x.......x...", "....x.......x...", "....x..x....x..."}, {"x.xx..x.x.xx..x.", "..x..xx...x..xx.", "x..x..x.x..x..x.", "x.x.xxx.x.x.x.xx"}, {"..x...x...x...x.", "......x.......x.", "..x.......x....."}, {"xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x.", "................"}, .22, .2, .05},
    {"breaks", {"x.....x...x.....", "x.x.......x..x..", "x......x..x.....", "x..x..x...x....."}, {"....x.......x...", "....x..x.x..x...", "....x.......x..."}, {"x.x.x.x.x.x.x.x.", "x.xxx.x.x.xxx.x.", "xxxxxxxxxxxxxxxx", "x.x.x.xxx.x.x.xx"}, {"......x.........", "..............x.", "......x.......x."}, {"x.x.x.x.x.x.x.x.", "x...x...x...x...", "xxxxxxxxxxxxxxxx"}, .2, .25, .06},
    {"hard",   {"x...x...x...x...", "x...x...x...x...", "x...x...x...x...", "x...x...x...x..."}, {"....x.......x...", "................", "....x.......x..."}, {"..x...x...x...x.", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", "xxxxxxxxxxxxxxxx"}, {"..x...x...x...x.", "..x...x...x...x.", "......x.......x."}, {"x...x...x...x...", "................", "x.x.x.x.x.x.x.x."}, .12, .03, .01},
    {"disco",  {"x...x...x...x...", "x...x...x...x...", "x...x...x...x...", "x...x...x...x.x."}, {"....x.......x...", "....x.......x...", "....x..x....x..."}, {"x.xxx.xxx.xxx.xx", "xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x.", "x..xx..xx..xx..x"}, {"..x...x...x...x.", "..x...x...x...x.", "..x...x...x...x."}, {"x.xxx.xxx.xxx.xx", "xxxxxxxxxxxxxxxx", "x.x.x.x.x.x.x.x."}, .24, .1, .02},
    {"tek",    {"x...x...x...x...", "x...x...x...x...", "x...x...x...x...", "x...x...x..xx..."}, {"................", "....x.......x...", "............x..."}, {".xxx.xxx.xxx.xxx", "xxxxxxxxxxxxxxxx", "..x...x...x...x.", "x.xxx.xxx.xxx.xx"}, {"..x...x...x...x.", "..x...x...x...x.", "......x.....x..."}, {"..x...x...x...x.", "x.x.x.x.x.x.x.x.", "x...x...x...x..."}, .34, .05, .02},
    {"hardtek",{"x...x...x...x...", "x...x...x...x...", "x...x..xx...x...", "x...x...x...x.xx"}, {"....x.......x...", "................", "....x.......x.x."}, {"..x...x...x...x.", "xxxxxxxxxxxxxxxx", ".xxx.xxx.xxx.xxx", "x.x.x.x.x.x.x.x."}, {"..x...x...x...x.", "..x...x...x...x.", "..x...x...x..xx."}, {"x.x.x.x.x.x.x.x.", "x...x...x...x...", "xxxxxxxxxxxxxxxx"}, .22, .06, .04},
    {"mini",   {"x...x...x...x...", "x...x...x...x...", "x...x...x...x...", "x...x...x......."}, {"....x.......x...", "............x...", "................"}, {"..x...x...x...x.", "...x..x....x..x.", "..x..xx...x..x..", ".x.x.x.x.x.x.x.x"}, {"......x.........", "..............x.", "..x...x...x...x."}, {"..x..x..x..x..x.", "xxxxxxxxxxxxxxxx", "................"}, .30, .14, .02},
    {"exp",    {"x..x....x.....x.", "x.....x....x....", "x....x....x..x..", "x.x......x..x..."}, {"....x.......x...", ".......x....x...", "...x......x....."}, {"x..x.x..x.x..x.x", "xx..x.xx..x..xx.", "...x.xx....x.x..", "xxxxxxxxxxxxxxxx"}, {"......x....x....", "..x.........x...", ".........x......"}, {"x....x....x....x", "..x...x...x...x.", "................"}, .38, .22, .1}};
static uint32_t msk(const char *a, const char *b) { uint32_t m = 0; int i; for (i = 0; i < 16; i++) { if (a[i] == 'x') m |= 1u << i; if (b[i] == 'x') m |= 65536u << i; } return m; }
static uint32_t noisy(uint32_t m, double p, double pe) { int i; for (i = 0; i < 32; i++) if (P((i & 15) > 12 ? pe : p)) m ^= 1u << i; return m; }
static uint32_t euclid(int k, int n, int rot) { uint32_t m = 0; int i; for (i = 0; i < 32; i++) if (((i + rot) * k) % n < k) m |= 1u << i; return m; }
static int pc32(uint32_t x) { return __builtin_popcount(x); }
static void dr_make(uint32_t *l, const DC *c)
{
    const char *a, *b; uint32_t busy; static const int EN[] = {16, 16, 8, 12, 32, 16};
    a = PICK(c->k); b = P(.6) ? a : PICK(c->k); l[0] = noisy(msk(a, b), c->kv * .4, c->kv * 2) | 1u;
    a = PICK(c->s); b = P(.7) ? a : PICK(c->s); l[1] = msk(a, b);
    l[2] = 0; { int i; for (i = 0; i < 32; i++) if (!(l[1] >> i & 1) && met(i) < 2 && P(c->gd)) l[2] |= 1u << i; }
    a = PICK(c->c); b = P(.8) ? a : PICK(c->c); l[3] = noisy(msk(a, b), .01, .1);
    a = PICK(c->o); b = P(.75) ? a : PICK(c->o); l[4] = noisy(msk(a, b), .005, .04); l[3] &= ~l[4];
    a = PICK(c->r); l[5] = msk(a, a);
    busy = l[0] | l[1];
    { int n = EN[R(6)]; l[6] = euclid(1 + R(n < 13 ? 4 : 6), n, R(n)) & ~l[1]; n = EN[R(6)]; l[7] = euclid(1 + R(n < 13 ? 3 : 5), n, R(n)) & ~l[6] & ~(P(.8) ? busy : 0); }
    if (P(.4)) l[6] = (l[6] & 0xFFFFu) | noisy(l[6] >> 16, .05, .2) << 16;
    { int i; l[8] = 0; for (i = 0; i < 32; i++) if (P(met(i) == 1 ? .5 : met(i) == 0 ? .15 : .35)) l[8] |= 1u << i; if (P(.5)) l[8] = (l[8] & 0xFFFFu) * 65537u; }
}
static double dr_score(const uint32_t *l, const DC *c, int *key)
{
    double f = 0; int n6 = pc32(l[6]), n7 = pc32(l[7]), gaps, tot = 0, i; uint32_t any = l[0] | l[1] | l[3] | l[4] | l[6] | l[7]; uint8_t on[32]; double sy;
    for (i = 0; i < 9; i++) tot += pc32(l[i]);
    for (i = 0; i < 32; i++) on[i] = (l[6] | l[7]) >> i & 1; sy = synco(on, 32);
    f += 1.5 * bell((n6 + n7) / 32., c->pd, .1) + 1.2 * bell(sy, .9, .5);
    f -= .25 * pc32(l[6] & l[7]) + .1 * pc32((l[6] | l[7]) & l[0]);
    gaps = 32 - pc32(any); f += bell(gaps, 10, 8);
    f += .7 * ((l[0] ^ l[0] >> 16) & 0xFFFFu ? .8 : 1) + .8 * ((l[6] ^ l[6] >> 16) & 0xFFFFu ? 1 : .6) + bell(pc32(l[2]), c->gd * 24, 2);
    f += .5 * bell(pc32(l[8]), 11, 5) + 1.2 * (pc32(l[0]) < 12);
    *key = ((n6 * 7 + n7) * 6 + pc32(l[3]) / 5) * 4 + pc32(l[2]) % 4; *key = *key * 3 + pc32(l[0]) % 3;
    return f;
}
static void u36(FILE *o, const uint8_t *d) { uint32_t l[9]; int i; memcpy(l, d, 36); fputc('{', o); for (i = 0; i < 9; i++) fprintf(o, "0x%Xu,", l[i]); fputs("},\n", o); }
/* ---- fills: sixteen steps of kick, snare, two toms ---- */
static double fl_make(uint16_t *d, int *key)
{
    int i, st = R(4) * 4, n[4] = {0}, tot = 0; double f; uint16_t any; static const char *const T[] = {"x.x.x.x.x.x.x.x.", "xxxxxxxxxxxxxxxx", "x..x..x..x..x.xx", "x.xx.xx.x.xx.xxx", "....x..x..x.x.xx", "x..x..x...x.xxxx", "..x..x..x..x..xx"}; const char *t = PICK(T); int sh = R(4);
    memset(d, 0, 8);
    for (i = 0; i < 16; i++) if (i < st) { if (i % 4 == 0) d[0] |= (uint16_t)(1u << i); } else if (t[i] == 'x' && P(.88)) d[(i / 2 + sh + (P(.2) ? R(3) : 0)) / 2 % 3 + 1] |= (uint16_t)(1u << i);
    if (P(.4)) d[0] |= (uint16_t)(r32() & 0x1111u); if (P(.3)) for (i = 1; i < 4; i++) d[i] &= 0x3FFF;
    for (i = 0; i < 4; i++) { n[i] = __builtin_popcount(d[i]); tot += n[i]; } any = d[0] | d[1] | d[2] | d[3];
    f = 1.5 * bell(tot, 9, 4) + bell(n[1], 4, 3) + bell(__builtin_popcount(any >> 8), 6, 2) + bell(n[2] + n[3], 4, 3);
    *key = ((n[1] * 6 + n[2]) * 6 + n[3]) * 4 + st / 4; *key = *key * 3 + (d[1] >> 15) + (d[2] >> 14 & 1);
    return f;
}
static void u16x4(FILE *o, const uint8_t *d) { uint16_t v[4]; memcpy(v, d, 8); fprintf(o, "{%u,%u,%u,%u},\n", v[0], v[1], v[2], v[3]); }
/* ---- chord sequences, eight places: bits 0-2 degree, 3-5 colour (0 plain 1 seventh 2 ninth 3 sus2 4 sus4 5 fifths only), 6 third in
 * the bass, 7 comes half a bar early. Two kinds: minor-ish and major-ish modes ---- */
static const char *const PG[2][30] = {
    {"0526", "0564", "0263", "0326", "5604", "5602", "0562", "0364", "0623", "0635", "3526", "0504", "0066", "0055", "0506", "0605", "5063", "0243", "2653", "0456", "0063", "0033", "0205", "5264", "0265", "0406", "3056", "5046", "0653", "0326"},
    {"5304", "0453", "0543", "3045", "0354", "5340", "3450", "0534", "3543", "0324", "0235", "1453", "3504", "0215", "5341", "1504", "0434", "3042", "0312", "4530", "0033", "3344", "0153", "2534", "5342", "1435", "0423", "3415", "0514", "5034"}};
static double pg_make(uint8_t *d, int minor, int *key)
{
    const char *t = PG[!minor][R(30)]; int a[8], i, k = 0, dis = 0, cn[7] = {0}; double f = 0;
    static const double RM[7] = {-.9, .55, .7, 1., .9, .7, .55};
    for (i = 0; i < 8; i++) a[i] = t[i & 3] - '0';
    if (P(.7)) a[7] = R(7); if (P(.4)) a[6] = R(7); if (P(.15)) a[5] = R(7); if (P(.12)) a[3] = R(7); if (P(.1)) { a[1] = a[0]; a[3] = a[2]; }
    for (i = 0; i < 8; i++) { int c = P(.45) ? 0 : R(6); if (c == 5 && P(.6)) c = 1; d[i] = (uint8_t)(a[i] | c << 3 | (P(.1) && i ? 64 : 0) | (P(.12) && i ? 128 : 0)); if (i > 3 && P(.8)) d[i] = (uint8_t)(a[i] | (d[i - 4] & 0xF8)); }
    for (i = 0; i < 8; i++) { int m = (a[(i + 1) & 7] - a[i] + 7) % 7; f += RM[m] * .45; cn[a[i]]++; if (d[i] >> 6) k++; }
    for (i = 0; i < 7; i++) dis += cn[i] > 0;
    if (cn[minor ? 1 : 6]) f -= 2.5;                 /* the diminished one */
    f += 1.5 * bell(dis, 4, 1.3) + .8 * (a[0] == 0 || a[0] == (minor ? 5 : 5) || a[0] == 3);
    f += (a[7] == 4 || a[7] == 6 || a[7] == 3) * .8 + (cn[0] > 0) * .8 - .3 * k;
    for (i = 0; i < 4; i++) f += a[i] == a[i + 4] ? .2 : 0;
    *key = a[0]; for (i = 1; i < 4; i++) *key = *key * 5 + a[i] % 5; *key = *key * 5 + a[7] % 5; *key = *key * 2 + (d[1] >> 3 & 1);
    return f;
}
static void raw8(FILE *o, const uint8_t *d) { int i; fputc('{', o); for (i = 0; i < 8; i++) fprintf(o, "%d,", d[i]); fputs("},\n", o); }
/* ---- forms: up to twenty sections, each type | length in 4 bars << 4, and energy 0..15 | twist << 4 ----
 * types: 1 intro 2 groove 3 break 4 build 5 drop 6 bridge 7 outro; twists: 1 new lead 2 half time 3 stripped 4 key up 5 new bass 6 false drop 7 melody alone */
static const char *const FO[8][8] = {
    {"IGGBUDGBUDGO", "IGBUDGBUDDO", "IGBUDGXUDGO", "IGGDGBUDDGO", "IGBUDDXBUDGO", "IGDGBUDGO", "IGBDGBUDGO", "IGGBUDDGO"},          /* club */
    {"IBUDGBUDO", "IGBUDBUDDO", "IBUDGBUDXUDO", "IGUDBUDDO", "BUDGBUDDO", "IBUDDGBUDDO", "IBUDXBUDDO", "IGBUDGBUDO"},                 /* festival */
    {"IGGBBUDDGBUDGO", "IGGBUDDGO", "IGBBUDGBUDDO", "IGGBBUDDO", "IGGXBUDDGO", "IGBUDXBBUDDO", "IGGBUDGBBUDDO", "IGXBBUDDGO"},         /* trance */
    {"IBUDGBUDO", "IBUDDBUDDO", "IGUDXBUDDO", "IBUDGXBUDDO", "BUDDGBUDDO", "IGBUDDBUDO", "IBUDXUDBUDO", "IBUDDXBUDDO"},                /* bass music */
    {"IGBUDDGBUDDO", "IGUDDBUDDO", "IBUDDGBUDDGO", "IGBUDDXBUDDO", "IGGUDDBBUDDO", "IBUDDXUDDO", "IGUDDGBUDDO", "IGBUDDBUDDGO"},       /* drum and bass */
    {"IGGDGGDGXDGO", "IGDDXGDDGO", "IGGDXUDDGO", "IGGGDXGDDGO", "IGDGXDDGDO", "IGGUDGXUDDO", "IGDXGDGDGO", "IGGDDXBDDGO"},             /* techno: hardly a break */
    {"IGGGGXGGGO", "IGGDGGDXGDO", "IGGGXDGGDGO", "IGGDXGGDDO", "IGGGDGGXDGO", "IGDGGXGDGGO", "IGGGGDXDGGO", "IGGXGDGGDGO"},                     /* minimal: one long change */
    {"IXGXDBXDXO", "XGBXDXGDXO", "BGXDXBUDXO", "IXDGXBXDGO", "XBGDXGXUDO", "IBXGDXXDBO", "GXBXDGXDO", "XIGXBDXDXO"}};                         /* experimental */
static double fo_make(uint8_t *d, int c, int *key)
{
    const char *t = FO[c][R(8)]; int n = (int)strlen(t), i, tot = 0, drops = 0, seen = 0, tw = 0; double f = 0; static const char TY[] = "?IGBUDXO";
    memset(d, 0, 40);
    for (i = 0; i < n; i++) if (t[i] == 'D') drops++;
    for (i = 0; i < n; i++) {
        int ty = (int)(strchr(TY, t[i]) - TY), b, e, x = 0; static const int L[8][4] = {{4, 4, 4, 4}, {2, 4, 4, 8}, {4, 4, 8, 8}, {4, 4, 4, 8}, {2, 2, 4, 4}, {4, 4, 8, 8}, {2, 4, 4, 4}, {2, 4, 4, 8}};
        b = L[ty][R(4)]; if (c == 6 && ty == 2) b = 4 + 4 * R(2); if (c == 7) b = 2 + R(5); if (c == 1 || c == 3) { if (ty == 1 || ty == 7) b = 2 + 2 * R(2); if (ty == 3) b = 2 + 2 * R(3); }
        e = ty == 1 ? 3 + R(3) : ty == 2 ? 7 + R(3) : ty == 3 ? 2 + R(4) : ty == 4 ? 8 + R(3) : ty == 5 ? 12 + R(2) + (seen == drops - 1 ? 2 : 0) : ty == 6 ? 5 + R(5) : 4 + R(3);
        if (ty == 5) { static const int XT[] = {1, 5, 2, 4, 1, 3, 1, 5}; if (seen && P(.7)) x = XT[R(8)]; if (!seen && P(.08)) x = 6; seen++; }
        if (ty == 3 && P(.3)) x = 7; if (ty == 6) x = 1 + R(3); if (ty == 2 && i > 3 && P(.4)) x = "\1\3\5\0"[R(4)]; tw += x > 0; if (x == 6) b = 2;
        d[i * 2] = (uint8_t)(ty | b << 4); d[i * 2 + 1] = (uint8_t)((e > 15 ? 15 : e) | x << 4); tot += b * 4;
    }
    for (i = 0; i + 1 < n; i++) { int a = d[2 * i] >> 4, b = d[2 * i + 2] >> 4; f += a != b ? .1 : 0; if ((d[2 * i] & 15) == 4 && a > (d[2 * i - 2] >> 4)) f -= .5; }
    f += bell(tw, 3, 1.5) + .8 * bell((double)seen, 3, 1.5);
    { int at = 0, first = 0; for (i = 0; i < n; i++) { if ((d[2 * i] & 15) == 5 && !first) first = at; at += (d[2 * i] >> 4) * 4; } f += 1.5 * bell((double)first / tot, c == 1 || c == 3 ? .2 : .3, .1); }
    if (tot < 96 || tot > 304) return -1;
    *key = tot / 8 * 90 + (int)(t - FO[c][0]) % 8 * 11 + tw * 3 + seen;
    return f;
}
static void raw40(FILE *o, const uint8_t *d) { int i; fputc('{', o); for (i = 0; i < 40; i++) fprintf(o, "%d,", d[i]); fputs("},\n", o); }

int main(int ac, char **av)
{
    FILE *o = fopen(ac > 1 ? av[1] : "/dev/null", "w"); int c, i, k; uint8_t d[64]; double f;
    fputs("/* made by tools/forge.c: do not edit */\n#pragma once\n#include <stdint.h>\n#define N_HOOK 320\n#define N_BASS 112\n#define N_ARP 208\n#define N_CR 96\n#define N_DRUM 96\n#define N_FILL 512\n#define N_PROG 512\n#define N_FORM 72\n", o);
    fputs("static const uint8_t LHOOK[10 * N_HOOK][32] = {\n", o);
    for (c = 0; c < 10; c++) { clear_(); for (i = 0; i < 1500000; i++) { hook_make(d, &HK[c]); f = hook_score(d, &HK[c], &k); if (f > 0) offer(k, f, d, 32); } fprintf(stderr, "hook %s", HK[c].nm); fflush(stderr); { char *b = 0; size_t z = 0; FILE *m = open_memstream(&b, &z); harvest(m, 320, 32, 6, raw32); fclose(m); fputs(b, o); free(b); } }
    fputs("};\nstatic const uint8_t LBASS[15 * N_BASS][32] = {\n", o);
    for (c = 0; c < 15; c++) { clear_(); for (i = 0; i < 800000; i++) { bass_make(d, &BS[c]); f = bass_score(d, &BS[c], &k); if (f > 0) offer(k, f, d, 32); } fprintf(stderr, "bass %s", BS[c].nm); harvest(o, 112, 32, 4, raw32); }
    fputs("};\nstatic const uint8_t LARP[8 * N_ARP][16] = {\n", o);
    for (c = 0; c < 8; c++) { clear_(); for (i = 0; i < 800000; i++) { arp_make(d, c); f = arp_score(d, c, &k); if (f > 0) offer(k, f, d, 32); } fprintf(stderr, "arp %d", c); harvest(o, 208, 32, 5, nib32); }
    fputs("};\nstatic const uint8_t LCR[8 * N_CR][8] = {\n", o);
    for (c = 0; c < 8; c++) { clear_(); for (i = 0; i < 500000; i++) { cr_make(d, c); f = cr_score(d, c, &k); if (f > 0) offer(k, f, d, 32); } fprintf(stderr, "chord rhythm %d", c); harvest(o, 96, 32, 3, two32); }
    fputs("};\nstatic const uint32_t LDRUM[16 * N_DRUM][9] = {\n", o);
    for (c = 0; c < 16; c++) { uint32_t l[9]; clear_(); for (i = 0; i < 500000; i++) { dr_make(l, &DR[c]); f = dr_score(l, &DR[c], &k); if (f > 0) offer(k, f, (uint8_t *)l, 36); } fprintf(stderr, "drums %s", DR[c].nm); harvest(o, 96, 36, 3, u36); }
    fputs("};\nstatic const uint16_t LFILL[N_FILL][4] = {\n", o);
    clear_(); for (i = 0; i < 800000; i++) { uint16_t q[4]; f = fl_make(q, &k); offer(k, f, (uint8_t *)q, 8); } fprintf(stderr, "fills"); harvest(o, 512, 8, 2, u16x4);
    fputs("};\nstatic const uint8_t LPROG[2 * N_PROG][8] = {\n", o);
    for (c = 0; c < 2; c++) { clear_(); for (i = 0; i < 800000; i++) { f = pg_make(d, !c, &k); if (f > 0) offer(k, f, d, 8); } fprintf(stderr, "chords %d", c); harvest(o, 512, 8, 1, raw8); }
    fputs("};\nstatic const uint8_t LFORM[8 * N_FORM][40] = {\n", o);
    for (c = 0; c < 8; c++) { clear_(); for (i = 0; i < 400000; i++) { f = fo_make(d, c, &k); if (f > 0) offer(k, f, d, 40); } fprintf(stderr, "forms %d", c); harvest(o, 72, 40, 2, raw40); }
    fputs("};\n", o); fclose(o); return 0;
}
