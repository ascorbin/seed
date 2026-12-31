/* the arpeggio into the roll. cc -std=gnu99 -O1 -fsanitize=address,undefined core/[all].c tests/arp.c -lm */
#include <stdio.h>
#include <string.h>
#include "../core/song.h"
static int32_t lr[512]; static uint32_t ms = 1000; static int a, b, bad;
#define OK(x) do { if (!(x)) { bad++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static void go(int n) { int i; while (n--) { for (i = 0; i < 6; i++) em_render(lr, 256); em_frame(ms += 33, &a, &b); } }
static void tap(int k) { em_button(k, 1); em_button(k, 0); }
static void turn(int e, int d) { int s = d < 0 ? -1 : 1; while (d) { em_encoder(e, s); d -= s; } }
#define N(i) RV(roll_.v[i])
static int at(int st) { int i, n = 0; for (i = 0; i < roll_.n; i++) n += (int)(N(i) & 63u) == st; return n; }
static int key(int st) { int i; for (i = 0; i < roll_.n; i++) if ((int)(N(i) & 63u) == st) return (int)(N(i) >> 6 & 127u); return -1; }
static void chord(int x, int y, int z, int on) { em_key(x, on, 90); em_key(y, on, 90); em_key(z, on, 90); }
static void dump(const char *t) { int i; printf("%s:", t); for (i = 0; i < roll_.bars * 16; i++) printf(" %d", key(i)); printf("\n"); }
int main(void)
{
    int i, k, c1[64], n;
    em_init(); go(80); em_set_number(5); go(100);
    tap(B_SEQ_); turn(E_SELECT, 2); OK(roll_.bars == 2);                      /* the roll is the first sheet */
    tap(B_ARP_); turn(E_K1, 1); tap(B_SEQ_); tap(B_REC_);                    /* up, sixteenths, one octave */
    chord(0, 4, 7, 1); go(4); chord(0, 4, 7, 0); go(3); dump("up, stands"); OK(roll_.n == 32);
    for (i = 0; i < 32; i++) { OK(at(i) == 1); OK(key(i) == key(i % 3)); } OK(key(0) < key(1) && key(1) < key(2)); OK(em_roll_note(key(0), &a, &b) > 0);
    k = key(0); chord(2, 5, 9, 1); go(2); chord(2, 5, 9, 0); go(2); dump("second bar"); OK(roll_.n == 32); OK(key(0) == k && key(15) == key(0)); OK(key(16) == k + 1 && key(17) > key(16));
    /* a tune of the keys' own is left alone, the arpeggio takes its own place again */
    tap(B_ARP_); turn(E_K1, -1); tap(B_SEQ_); tap(B_REC_); turn(E_K1, -64); for (i = 0; i < 3; i++) { em_key(24, 1, 100); go(1); em_key(24, 0, 0); go(1); } OK(roll_.n == 35);
    tap(B_ARP_); turn(E_K1, 2); tap(B_SEQ_); tap(B_REC_); turn(E_K1, -29); go(1);
    for (n = i = 0; i < roll_.n; i++) n += (int)(N(i) >> 6 & 127u) == 28; printf("own notes %d of 3\n", n);  tap(B_REC_); tap(B_REC_); { int m0 = roll_.n; chord(0, 4, 7, 1); go(2); chord(0, 4, 7, 0); go(2); n = 0; for (i = 0; i < roll_.n; i++) n += (int)(N(i) >> 6 & 127u) == key(0) ; printf("all %d, before %d\n", roll_.n, m0); OK(roll_.n == m0); }
    /* live, over the song: what is heard is written, once a step, however long it is held */
    em_button(B_REC_, 1); go(40); em_button(B_REC_, 0); OK(roll_.n == 0); turn(E_K4, 30); tap(B_PLAY_); go(5); chord(0, 4, 7, 1); go(150); dump("down, live"); OK(roll_.n == 32); for (i = 0; i < 32; i++) OK(at(i) == 1);
    chord(0, 4, 7, 0); go(3); for (i = 0; i < 32; i++) c1[i] = key(i); go(200); for (i = 0; i < 32; i++) OK(key(i) == c1[i]);
    /* eighths over it: the sixteenths of before go */
    tap(B_ARP_); turn(E_K2, -2); turn(E_K3, 1); tap(B_SEQ_); tap(B_REC_); chord(0, 4, 7, 1); go(150); chord(0, 4, 7, 0); go(3); dump("eighths, two octaves"); OK(roll_.n == 16); for (i = 0; i < 32; i++) OK(at(i) == !(i & 1));
    /* triplets are not written */
    tap(B_ARP_); turn(E_K2, 1); tap(B_SEQ_); tap(B_REC_); em_button(B_REC_, 1); go(40); em_button(B_REC_, 0); chord(0, 4, 7, 1); go(60); chord(0, 4, 7, 0); go(3); OK(roll_.n == 0); tap(B_PLAY_); go(3); chord(0, 4, 7, 1); go(3); chord(0, 4, 7, 0); go(3); OK(roll_.n == 0);
    /* full: 64 notes, and the letters of the square still hold them */
    tap(B_ARP_); turn(E_K1, 1); turn(E_K2, 1); turn(E_K3, 1); tap(B_SEQ_); turn(E_SELECT, 2); tap(B_REC_); for (k = 0; k < 4; k++) { chord(k * 2, k * 2 + 5, k * 2 + 9, 1); go(2); chord(k * 2, k * 2 + 5, k * 2 + 9, 0); go(2); } dump("four bars, three octaves"); printf("notes %d\n", roll_.n); OK(roll_.n >= 48);
    go(100); { int m; em_slot(0, &m); printf("place %d bytes\n", m); OK(m > 45 + 3 * 48); }
    /* anything at any time */
    { unsigned r = 9; for (i = 0; i < 6000; i++) { r = r * 1664525u + 1013904223u; k = (int)(r >> 16 & 1023); if (k < 500) em_key(k % 27, k >> 5 & 1, 40 + k % 80); else if (k < 700) turn(k % 8, k & 32 ? 1 : -1); else if (k < 760) tap(k & 1 ? B_REC_ : B_PLAY_); else if (k < 800) tap(k & 1 ? B_ARP_ : B_SEQ_); go(1); OK(roll_.n <= NROLL); for (k = 0; k < roll_.n; k++) OK((N(k) >> 6 & 63u) <= 43); } }
    printf(bad ? "BAD\n" : "fine\n"); return bad;
}
