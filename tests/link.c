/* the square on the STEMS page: each state as letters, as a square, and opened again. cc -DEM_EXPORT core/[synth compose].c tests/link.c -lm; its lines go to tools/qr.py */
#include "../core/ui.c"
#include <stdio.h>
#include <stdlib.h>
static int32_t lr[512]; static uint32_t ms = 1000; static int bad;
static void go(int n) { int a, b, i; while (n--) { for (i = 0; i < 6; i++) em_render(lr, 256); em_frame(ms += 33, &a, &b); } }
#define OK(x) do { if (!(x)) { bad++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); } } while (0)
int main(int c, char **v)
{
    int t, i, k, N = c > 1 ? atoi(v[1]) : 60, full = 0, novel = 0, most = 0;
    em_init(); go(90);
    for (t = 0; t < N; t++) {
        uint8_t q[LINKMAX]; char s[LINKMAX + 1]; int lost, n, z, bpm, key, sw, g, ins, l; Roll was; uint8_t h[NHAND]; uint32_t num; static const char L[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
        em_set_number((uint32_t)rand() % 1000000000u); go(60); for (i = 0; i < 200 && em_composing(); i++) go(1);
        for (k = 0; k < NHAND; k++) eng_hand[k] = (uint8_t)(k == H_TIME ? rand() % 7 : rand() % 51 * 2);
        tmp_ = iclamp(song.bpm + rand() % 40 - 20, 60, 200) - song.bpm; key_ = rand() % 15 - 7; sw_ = iclamp(rand() % 41, 0, 40) - song.swing; tune(); grp = rand() % 8; snd[grp] = rand() % 16; lev = rand() % 26 * 4;
        roll_.n = 0; roll_.bars = (uint8_t)(rand() % 5); { int R = roll_.bars, m = t % 7 == 0 ? 0 : t % 5 == 0 ? 64 : rand() % 40, wide_ = 1 + rand() % (t % 3 ? 14 : 44), lo = rand() % (45 - wide_); for (i = 0; i < m; i++) r_put(rand() % imax(16, R * 16), (lo + rand() % wide_) | (rand() % 4 == 0) << 6, rand() % 3 ? 1 : 1 + rand() % 16, 1 + rand() % 127); roll_.bars = (uint8_t)R; }
        if (t % 11 == 0) dial = (uint32_t)rand() % 1000000000u;
        n = link_(q, &lost); for (i = 0; i < n; i++) s[i] = L[q[i]]; s[n] = 0; z = square(q, n); OK(z == (n > 17 ? 41 : 25)); most = imax(most, n); full += lost;
        printf("%s %d", s, z); for (i = 0; i < z; i++) printf(" %llx", (unsigned long long)qm[i][1] << 32 | qm[i][0]); puts("");
        was = roll_; for (k = 0; k < NHAND; k++) h[k] = eng_hand[k]; bpm = tmp_ + song.bpm; key = key_; sw = sw_ + song.swing; g = grp; ins = snd[grp]; l = lev; num = dial;
        if (num != song.number) { OK(n == 7); OK(em_open(s) == num); go(100); OK(em_number() == num); continue; }
        em_set_number(5); go(80); OK(em_open(s) == num); for (i = 0; i < 250 && (i < 30 || em_composing()); i++) go(1); OK(em_number() == num);
        for (k = 0; k < NHAND; k++) OK(eng_hand[k] == h[k]); OK(song.bpm + tmp_ == bpm && key_ == key && song.swing + sw_ == sw);
        { int m = 0, vel = 1, j; for (i = 0; i < was.n; i++) m += (int)(RV(was.v[i]) & 63) < was.bars * 16; if (lost || !m) { OK(!roll_.n); continue; } OK(roll_.n == m && roll_.bars == was.bars && grp == g && snd[grp] == ins && lev == l);
          for (i = 0; i < roll_.n; i++) { uint32_t a = RV(roll_.v[i]), b = 0; for (j = 0; j < was.n; j++) if ((RV(was.v[j]) & 0x1FFF) == (a & 0x1FFF)) b = RV(was.v[j]); OK((b & 0x1FFFF) == (a & 0x1FFFF)); if (iabs_((int)(b >> 17) - (int)(a >> 17)) > 8) vel = 0; } novel += !vel; }
    }
    OK(em_open("hello-world") == 0xFFFFFFFFu); OK(em_open("") == 0xFFFFFFFFu); for (t = 0; t < 300; t++) { char s[180]; static const char L[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV"; int n = rand() % 170; for (i = 0; i < n; i++) s[i] = L[rand() % 32]; if (n) s[0] = L[16 + rand() % 8]; s[n] = 0; if (em_open(s) != 0xFFFFFFFFu) go(45); OK(roll_.n <= NROLL); }
    fprintf(stderr, "%d states, longest %d letters, %d without velocities, %d rolls too full, %d bad\n", N, most, novel, full, bad); return !!bad;
}
