/* any input at any time: nothing breaks, REC makes what the number says, PLAY plays it. cc -std=gnu99 -O1 -fsanitize=address,undefined core/[all].c tests/ui.c -lm */
#include <stdio.h>
#include <stdlib.h>
#include "../core/song.h"
static int32_t lr[512]; static uint32_t ms = 1000; static int a, b, bad;
static void go(int n) { int i; while (n--) { for (i = 0; i < 6; i++) em_render(lr, 256); em_frame(ms += 33, &a, &b); } }
#define OK(x) do { if (!(x)) { bad++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static int iabs_(int x) { return x < 0 ? -x : x; }
static void tap(int k) { em_button(k, 1); em_button(k, 0); }
int main(void)
{
    int i; uint32_t h, q;
    em_init(); go(60); OK(!em_composing()); OK(em_number() == 909); OK(!em_playing());
    em_encoder(E_SELECT, 1); go(12); em_encoder(E_ALGO, 2); go(12); em_encoder(E_PRESET, -1); go(12); OK(em_number() == 909);
    tap(B_REC_); go(80); OK(em_number() == 999002910u); OK(!em_playing());
    tap(B_PLAY_); go(5); OK(em_playing()); h = song.nev; tap(B_REC_); go(100); OK(em_playing()); OK(song.nev == h); tap(B_PLAY_); go(5); OK(!em_playing()); go(60); OK(eng_idle());
    /* KNOB 4: through the song, playing or not; the place in the bar stays */
    em_encoder(E_K4, 10); go(3); OK(eng_tick() / TPBAR >= 10); q = eng_tick() / TPBAR; tap(B_PLAY_); go(8); OK(em_playing() && eng_tick() / TPBAR == q); em_encoder(E_K4, 3); go(2); OK(eng_tick() / TPBAR == q + 3 && em_playing()); em_encoder(E_K4, -900); go(2); OK(eng_tick() / TPBAR < 2); em_encoder(E_K4, 9000); go(2); OK(eng_tick() / TPBAR <= song.bars); go(300); OK(!em_playing() && eng_tick() == 0);
    /* every instrument on top, alone; tapped or held, it is heard and it ends */
    for (i = 0; i < 128; i++) { int k, n; double e = 0; static const int KW[3] = {0, 9, 16}; go(60); em_encoder(E_K1, i % 16 ? 0 : 1); em_encoder(E_K2, 1); em_key(KW[i % 3], 1, 100); for (k = 0; k < 200; k++) { if (k == 170) em_key(KW[i % 3], 0, 0); em_render(lr, 256); for (n = 0; n < 512; n++) e += (double)lr[n] * lr[n]; } e = e / 200 / 512; if (e < 1e8) { bad++; printf("FAIL instrument %d is silent on top: %g\n", i, e); } go(1); }
    /* ENV: every sound on every layer while the song plays, and the song's own again with REC. LFO: numbers of a kind */
    em_encoder(E_K4, -900); go(10); em_encoder(E_K4, 10); go(3); tap(B_PLAY_); go(20); tap(B_ENV_);
    for (i = 0; i < 7; i++) { int k; em_encoder(E_K1, 1); for (k = 0; k < 16; k++) { em_encoder(E_K2, 1); go(2); } } for (i = 0; i < 7; i++) OK(eng_swapped(i) >= 0);
    q = em_number(); tap(B_SEL_); for (i = 0; i < NSTYLE; i++) { em_encoder(i & 1 ? E_K1 : E_K2, 1); go(1); } em_encoder(E_K2, 3); em_encoder(E_K3, 5); em_encoder(E_K3, -3); go(30); OK(em_number() == q && em_playing()); tap(B_REC_); go(90); OK(em_playing() && em_number() != q); for (i = 0; i < 7; i++) OK(eng_swapped(i) < 0); tap(B_PLAY_); go(60); tap(B_HOME_);
    /* the effects: each changes the song while it is held, and leaves nothing behind */
    em_encoder(E_K4, -900); go(10); em_encoder(E_K4, 10); go(3); tap(B_PLAY_); go(20); tap(B_FX_); go(1);
    { static const int WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, X[7] = {X_LOW, X_HIGH, X_REV, X_GATE, X_L8, X_L16, X_STOP};
      for (i = 0; i < 7; i++) { em_key(WK[9 + i], 1, 90); go(1); OK(eng_fx_on() == 1u << X[i]); go(40); em_key(WK[9 + i], 0, 0); go(1); OK(!eng_fx_on()); go(20); } for (i = 9; i < 16; i++) em_key(WK[i], 1, 90); go(30); tap(B_HOME_); go(2); OK(!eng_fx_on()); for (i = 9; i < 16; i++) em_key(WK[i], 0, 0);
      /* nine tracks: off, and on again; what is played on top switches itself on; they stay as they are from song to song */
      tap(B_FX_); for (i = 0; i < 9; i++) { em_key(WK[i], 1, 90); em_key(WK[i], 0, 0); go(1); OK(eng_muted() == (2u << i) - 1u); OK(!(em_key_leds() >> WK[i] & 1)); } em_key(1, 1, 90); em_key(1, 0, 0); OK(eng_muted() == 511u); em_key(WK[3], 1, 90); em_key(WK[3], 0, 0); OK(eng_muted() == (511u & ~8u)); OK(em_key_leds() == 1u << WK[3]);
      tap(B_HOME_); OK(eng_muted() >> 8 & 1); em_key(4, 1, 90); go(1); OK(eng_muted() == (255u & ~8u)); em_key(4, 0, 0); tap(B_REC_); go(100); OK(eng_muted() == (255u & ~8u)); em_encoder(E_SELECT, 1); tap(B_REC_); go(100); OK(eng_muted() == (255u & ~8u)); eng_mute(0); em_encoder(E_SELECT, -1); tap(B_REC_); go(100); }
    OK(em_playing()); tap(B_PLAY_); go(60);
    /* a song plays to its end and stops by itself */
    em_set_number(5); go(80); tap(B_PLAY_); go(5); for (i = 0; i < (int)(song_seconds() + 8) * 172 && em_playing(); i++) em_render(lr, 256); em_frame(ms += 33, &a, &b); OK(!em_playing()); OK(i > (int)song_seconds() * 172);
    /* GLOBAL: again, or on to the next, in the same genre or kind; SAVE and the lists behind LFO */
    /* SEL: KNOB 1 the genre, KNOB 2 the kind, KNOB 3 another number of that kind each time; it waits for REC */
    { uint32_t was[40]; int j, st, k; em_init(); go(80); tap(B_SEL_); st = cp_style(909); em_encoder(E_K1, 1); st = (st + 8) % 64; em_encoder(E_K2, 1); st = (st & ~7) + (st + 1) % 8;
      for (i = 0; i < 40; i++) { em_encoder(E_K3, i & 1 ? 1 : -1); go(i % 3); tap(B_SAVE_); was[i] = em_rec(em_recs() - 1) & 0x3FFFFFFF; tap(B_SAVE_); OK(cp_style(was[i]) == st); for (j = 0; j < i; j++) OK(was[i] != was[j]); }
      OK(em_number() == 909); tap(B_REC_); go(90); OK(em_number() == was[39]);
      for (k = 0; k < 9; k++) { em_encoder(E_K1, 1); em_encoder(E_K2, -1); st = (st + 8) % 64; st = (st & ~7) + (st + 7) % 8; } tap(B_SAVE_); OK(cp_style(em_rec(em_recs() - 1) & 0x3FFFFFFF) == st); OK(em_button_leds() >> B_SEL_ & 1); tap(B_SEL_); OK(!(em_button_leds() >> B_SEL_ & 1)); }
    /* SEQ: from part to part, and bars again and again; EDIT: faster, higher, back when the next song is composed; ARP: in time */
    { int k, n0, n1, hits; uint32_t t0; em_init(); go(80); tap(B_PLAY_); go(5); tap(B_SEQ_); tap(B_SEQ_); em_encoder(E_K1, 1); go(3); em_encoder(E_K1, 1); go(3); OK(eng_tick() / TPBAR == (uint32_t)SEC_AT(&song.sec[2])); em_encoder(E_K2, 1); em_encoder(E_K2, 1); go(2);
      n0 = SEC_AT(&song.sec[2]); for (k = hits = 0, t0 = eng_tick(); k < 700; k++) { go(1); n1 = (int)(eng_tick() / TPBAR); OK(n1 >= n0 && n1 < n0 + 2); hits += eng_tick() < t0; t0 = eng_tick(); } OK(hits >= 5 && hits <= 8);
      em_encoder(E_K4, 20); go(5); n1 = (int)(eng_tick() / TPBAR); for (k = 0; k < 300; k++) { go(1); OK(iabs_((int)(eng_tick() / TPBAR) - n1) < 2); } for (k = 0; k < 4; k++) em_encoder(E_K2, 1); go(2); em_encoder(E_K4, 200); go(6); for (k = 0; k < 900; k++) go(1); OK(em_playing());
      em_encoder(E_K2, -1); for (k = 0; k < 5; k++) em_encoder(E_K2, -1); for (k = 0; k < 900 && em_playing(); k++) go(1); OK(!em_playing()); go(40);
      tap(B_EDIT_); OK(eng_bpm() == 125); em_encoder(E_K1, 15); em_encoder(E_K2, 3); em_encoder(E_K3, 9); OK(eng_bpm() == 140); tap(B_PLAY_); go(3); t0 = eng_tick(); go(300); t0 = eng_tick() - t0; OK(iabs_((int)t0 - (int)(300 * 6 * 256 / 44100. * 140 / 60 * 48)) < 9); em_encoder(E_K1, 900); OK(eng_bpm() == 200); em_encoder(E_K1, -900); OK(eng_bpm() == 60); go(50); tap(B_REC_); go(90); OK(eng_bpm() == 60); em_button(B_REC_, 1); go(25); em_button(B_REC_, 0); go(90); OK(eng_bpm() == 125 && em_playing()); tap(B_PLAY_); go(60);
      for (k = 0; k < 5; k++) { int j; double e[2] = {0, 0}; tap(B_HOME_); tap(B_ARP_); if (k < 4) em_encoder(E_K1, 1); else for (j = 0; j < 4; j++) em_encoder(E_K1, -1); em_encoder(E_K3, k ? 1 : 0); em_key(4, 1, 100); em_key(9, 1, 100); em_key(14, 1, 100); go(1); for (j = 0; j < 300; j++) { em_render(lr, 256); for (i = 0; i < 512; i++) e[0] += (double)lr[i] * lr[i]; } em_key(9, 0, 0); em_key(4, 0, 0); em_key(14, 0, 0); go(100); em_render(lr, 256); for (i = 0; i < 512; i++) e[1] += (double)lr[i] * lr[i]; OK(e[0] / 300 / 512 > 1e8); OK(e[1] / 512 < 1e6); } tap(B_HOME_); }
    { uint32_t r, one[6], x; int k, st, g; static const int Q = 3;
      em_init(); go(80); while (em_take(&r)) ; OK(em_recs() == 2 && em_rec(1) == 909);
      #define END_ do { em_encoder(E_K4, 9000); go(8); em_encoder(E_K4, -4); go(4); for (k = 0; k < 900 && eng_tick() > TPBAR; k++) go(1); go(60); } while (0)
      tap(B_GLO_); em_encoder(E_K1, 1); go(2); tap(B_PLAY_); go(5); END_; OK(em_playing() && em_number() == 909 && eng_tick() < 40 * TPBAR);
      em_encoder(E_K2, 1); OK(em_take(&r) && r == (3u << 30 | 2u) && !em_take(&r));       /* KNOB 2 on puts KNOB 1 off */
      em_encoder(E_K3, 1); st = cp_style(909); for (i = 0; i < Q; i++) { x = em_number(); END_; OK(em_playing() && em_number() != x); OK(cp_style(em_number()) >> 3 == st >> 3); one[i] = em_number(); }
      em_encoder(E_K3, 1); st = cp_style(em_number()); for (; i < 2 * Q; i++) { END_; OK(em_playing() && cp_style(em_number()) == st); one[i] = em_number(); }
      em_encoder(E_SELECT, 1); x = one[5] / 1000 * 1000 + (one[5] % 1000 + 1) % 1000; END_; OK(em_number() == x);      /* a number dialled in the meantime comes next */
      OK(em_recs() == 9); for (i = 0; i < 6; i++) OK(em_rec(2 + i) == one[i]);
      em_encoder(E_K2, -1); END_; OK(!em_playing()); tap(B_HOME_);
      for (i = g = 0; i < 6; i++) g += one[i] == x; OK(!g);
      /* SAVE likes the big number, composed or not, and SAVE again no longer */
      while (em_take(&r)) ; tap(B_SAVE_); OK(em_button_leds() >> B_SAVE_ & 1); OK(em_take(&r) && r == (1u << 30 | x)); em_encoder(E_PRESET, 1); OK(!(em_button_leds() >> B_SAVE_ & 1)); tap(B_SAVE_); tap(B_SAVE_); OK(em_recs() == 10); tap(B_SAVE_); OK(em_recs() == 11); em_encoder(E_PRESET, -1);
      tap(B_LFO_); tap(B_LFO_); go(2); em_encoder(E_K1, 1); go(2); tap(B_REC_); go(100); OK(em_number() == one[5]);                 /* history: one back */
      OK(em_recs() == 11 && em_rec(8) == one[5]);
      tap(B_LFO_); tap(B_LFO_); go(2); em_encoder(E_K1, 1); em_encoder(E_K1, 1); go(2); tap(B_REC_); go(100); OK(em_number() == x); tap(B_SAVE_); OK(em_recs() == 10); tap(B_SAVE_);
      /* the same after a restart */
      { uint32_t keep[200]; int n = em_recs(); for (i = 0; i < n; i++) keep[i] = em_rec(i); em_init(); for (i = 0; i < n; i++) em_restore(keep[i]); em_set_number(em_last()); go(80); OK(em_recs() == n); for (i = 0; i < n; i++) OK(em_rec(i) == keep[i]); OK(em_number() == x); }
      /* full lists */
      for (i = 0; i < 130; i++) { em_encoder(E_SELECT, 1); go(6); tap(B_SAVE_); } OK(em_recs() <= 151 && em_recs() > 100); em_init(); for (i = 0; i < 70; i++) em_restore((uint32_t)i); OK(em_recs() == 51 && em_rec(1) == 20 && em_rec(50) == 69); em_restore(0xBFFFFFFFu); em_restore(0x7FFFFFFFu); OK(em_recs() == 51); em_set_number(69); go(60); }
    em_init(); go(80); { static const uint8_t PG[9] = {B_FX_, B_SEL_, B_ENV_, B_LFO_, B_EDIT_, B_GLO_, B_SAVE_, B_ARP_, B_SEQ_}; uint32_t PM = 1u << B_HOME_; for (i = 0; i < 9; i++) if (PG[i] != B_SAVE_) PM |= 1u << PG[i]; OK((em_button_leds() & PM) == 1u << B_HOME_); for (i = 0; i < 9; i++) { if (PG[i] == B_SAVE_) continue; tap(PG[i]); if (i) { em_encoder(E_K1, 3); em_encoder(E_K2, 2); } go(2); OK((em_button_leds() & PM) == 1u << PG[i]); tap(B_HOME_); go(1); OK((em_button_leds() & PM) == 1u << B_HOME_); } em_init(); go(80); }
    /* the start: it ends by itself in the scene as it is without it, and at once when anything is touched */
    { static uint16_t p0[240 * 240], p1[240 * 240]; int k, same; em_init(); go(200); em_rows(p0, 0, 240); em_init(); em_intro(); go(30); em_rows(p1, 0, 240); for (k = same = 0; k < 57600; k++) same += p0[k] == p1[k]; OK(same < 30000); OK(em_button_leds() == 0); go(170); em_rows(p1, 0, 240); for (k = same = 0; k < 57600; k++) same += p0[k] == p1[k]; OK(same == 57600); OK(em_number() == 909);
      em_init(); em_intro(); go(20); tap(B_PLAY_); go(100); OK(em_playing()); em_init(); em_intro(); go(20); em_encoder(E_SELECT, 1); go(100); tap(B_REC_); go(100); OK(em_number() == 910); em_init(); em_intro(); go(3); em_key(5, 1, 90); go(100); em_key(5, 0, 0); em_rows(p1, 0, 240); em_init(); go(80); }
    srand(7); for (i = 0; i < 30000; i++) { int r = rand() % 40; if (r < 14) em_button(r, rand() & 1); else if (r < 24) em_encoder(rand() % 7, rand() % 9 - 4); else if (r < 36) em_key(rand() % 27, rand() & 1, rand() % 128); go(rand() % 3); }
    go(200); q = em_number(); OK(q < 1000000000u); printf("%d failed\n", bad); return bad != 0;
}
