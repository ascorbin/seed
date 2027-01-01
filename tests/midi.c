/* the clock in and out, the notes out, the roll and the places. cc -std=gnu99 -O1 -fsanitize=address,undefined core/[all].c tests/midi.c -lm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/song.h"
static int32_t lr[512]; static uint32_t ms = 1000; static int a, b, bad; static double T;      /* s */
#define OK(x) do { if (!(x)) { bad++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static int cnt[256], on[16][128], first = -1; static uint32_t lastp; static double t_on[16];
static void out(uint32_t p) { int st = p >> 8 & 255, ch = st & 15, n = p >> 16 & 127; OK((p & 0x80800000u) == 0); cnt[st]++; if (st < 0xF0) { if ((st & 0xF0) == 0x90) { OK((p >> 24) > 0); on[ch][n]++; OK(on[ch][n] == 1); t_on[ch] = T; } else { on[ch][n]--; OK(on[ch][n] == 0); } } else if (first < 0) first = st; lastp = p; }
static int hanging(void) { int i, j, k = 0; for (i = 0; i < 16; i++) for (j = 0; j < 128; j++) k += on[i][j]; return k; }
static double cbpm = 0, cnext, jit; static int started;
static void block(void) { while (cbpm > 0 && cnext <= T) { double j = ((rand() % 1000) / 1000. - .5) * jit; em_midi(0x0F | 0xF8 << 8, (uint32_t)(uint64_t)((cnext + j + 1) * 24e6)); cnext += 60 / cbpm / 24; } eng_time((uint32_t)(uint64_t)((T + 1) * 24e6)); em_render(lr, 256); T += 256 / 44100.; }
static void go(int n) { int i; while (n--) { for (i = 0; i < 6; i++) block(); em_frame(ms += 33, &a, &b); } }
static void tap(int k) { em_button(k, 1); em_button(k, 0); }
static double loudness(int n) { double e = 0; int i; while (n--) { block(); for (i = 0; i < 512; i++) e += (double)lr[i] * lr[i]; } return e; }
int main(void)
{
    int i, k, n; uint32_t t0;
    eng_midi_out = out; em_init(); go(80); em_set_number(5); go(100);
    /* nothing goes out unless it is asked for */
    tap(B_PLAY_); go(100); tap(B_PLAY_); go(30); for (i = n = 0; i < 256; i++) n += cnt[i]; OK(n == 0);
    /* OUT: clock all the time at the song's speed, START, STOP, CONTINUE with its place */
    tap(B_GLO_); tap(B_GLO_); em_encoder(E_K1, 1); em_encoder(E_K1, 1); OK(eng_sync == 2);
    n = cnt[0xF8]; { double t = T; go(300); k = cnt[0xF8] - n; OK(abs(k - (int)((T - t) * eng_bpm() / 60 * 24)) < 2); }
    em_encoder(E_K4, -900); go(3); tap(B_PLAY_); go(100); OK(cnt[0xFA] == 1 && cnt[0xFB] == 0); tap(B_PLAY_); go(5); OK(cnt[0xFC] == 1);
    em_encoder(E_K4, 8); go(3); tap(B_PLAY_); go(3); OK(cnt[0xFB] == 1 && cnt[0xF2] == 1); tap(B_PLAY_); go(5);
    /* notes, nine channels, none left hanging at the stop */
    em_encoder(E_K2, 1); OK(eng_notes); em_encoder(E_K4, -900); go(10); em_encoder(E_K4, 24); go(5); tap(B_PLAY_); go(400); for (i = k = 0; i < 9; i++) { k += cnt[0x90 | i] > 0; } printf("channels %d:", k); for (i = 0; i < 9; i++) printf(" %d", cnt[0x90 | i]); printf("\n"); OK(k >= 6);
    em_key(4, 1, 100); go(3); OK(cnt[0x98] == 1); em_key(4, 0, 0); go(3); OK(cnt[0x88] == 1); tap(B_PLAY_); go(3); OK(hanging() == 0);
    tap(B_GLO_); for (i = 0; i < 3; i++) em_encoder(E_K1, 1); em_encoder(E_K2, 5); OK(eng_chan[3] == 9); em_encoder(E_K2, -20); OK(eng_chan[3] == 0); tap(B_HOME_);
    n = cnt[0x93]; tap(B_PLAY_); go(300); OK(cnt[0x93] == n); tap(B_PLAY_); go(3); OK(hanging() == 0); em_key(4, 1, 100); go(1); em_key(4, 0, 0); go(3); OK(hanging() == 0);
    /* the sound off: silence, the notes go on */
    em_encoder(E_K4, -900); go(10); em_encoder(E_K4, 24); go(5); tap(B_GLO_); tap(B_GLO_); em_encoder(E_K3, -1); tap(B_PLAY_); go(20); n = cnt[0x90]; OK(loudness(400) == 0); go(60); OK(cnt[0x90] > n); em_encoder(E_K3, 1); go(3); OK(loudness(100) > 0); tap(B_PLAY_); go(40);
    /* IN: a clock with two ms of tremble; the song begins with START, keeps in time over minutes, follows another speed, stops */
    em_encoder(E_K2, -1); em_encoder(E_K1, -1); OK(eng_sync == 1); for (k = 0; k < 3; k++) {
        static const double B[3] = {131.0, 97.5, 174.0}; double t, e, mx = 0; jit = 0.002; cbpm = B[k]; cnext = T; go(60); OK(abs(eng_bpm() - (int)(B[k] + .5)) <= 1);
        em_midi(0x0F | 0xFA << 8, 0); { double z = cnext; go(40); OK(em_playing()); t = z; }
        for (i = 0; i < 600; i++) { go(1); e = eng_tick() - (T - t) * B[k] / 60 * 48; if (getenv("V") && i % 30 == 0) printf("%.1f ", e); if (i > 20 && fabs(e) > mx) mx = fabs(e); }
        printf("clock %.1f: off by %.1f ms at most\n", B[k], mx / 48 * 60 / B[k] * 1000); OK(mx / 48 * 60 / B[k] < 0.015);
        if (k == 1) { double g = cbpm; for (i = 0; i < 40; i++) { cbpm = g + i * .5; go(5); } go(100); OK(abs(eng_bpm() - (int)(cbpm + .5)) <= 1); }
        em_midi(0x0F | 0xFC << 8, 0); go(4); OK(!em_playing()); }
    em_midi(0x03 | 0xF2u << 8 | (64u & 127) << 16 | 0u << 24, 0); em_midi(0x0F | 0xFB << 8, 0); go(3); OK(em_playing() && eng_tick() / 192 == 4); em_midi(0x0F | 0xFC << 8, 0); go(3);
    cbpm = 0; go(60); OK(eng_bpm() == song.bpm); tap(B_PLAY_); go(20); OK(em_playing()); tap(B_PLAY_); go(20); em_encoder(E_K1, -1); OK(!eng_sync);
    /* the rack: every knob at both ends, nothing breaks; the middle is the song */
    tap(B_HOME_); tap(B_PLAY_); em_encoder(E_K4, 30); go(10); tap(B_FX_); tap(B_FX_); for (k = 0; k < 2; k++) { for (i = 0; i < 3; i++) { double e; em_encoder(E_K1 + i, 300); go(60); e = loudness(300); OK(e > 0 && e < 1e19); em_encoder(E_K1 + i, -300); go(60); e = loudness(300); OK(e > 0); } tap(B_FX_); }
    tap(B_PLAY_); go(100); tap(B_REC_); go(40); OK(eng_hand[0] == 0); em_button(B_REC_, 1); go(30); em_button(B_REC_, 0); go(100); for (i = 0; i < NHAND; i++) OK(eng_hand[i] == (i == H_TIME ? 0 : 50));
    /* the tracks: off, neither heard nor sent, no note left hanging; on again */
    { static const int WK[9] = {0, 2, 4, 6, 7, 9, 11, 12, 14}; double all, e; int before[9]; tap(B_HOME_); eng_notes = 1; em_encoder(E_K4, -900); go(3); em_encoder(E_K4, 24); go(5); tap(B_PLAY_); go(20); tap(B_FX_); all = loudness(700); for (k = 0; k < 9; k++) before[k] = cnt[0x90 | (eng_chan[k] ? eng_chan[k] - 1 : 15)]; (void)before;
      for (k = 0; k < 9; k++) { em_key(WK[k], 1, 90); em_key(WK[k], 0, 0); } go(1); OK(hanging() == 0); for (i = n = 0; i < 16; i++) n += cnt[0x90 | i]; go(150); e = loudness(700); printf("all tracks off: %.8f of all\n", e / all); OK(e < all * 1e-6); for (i = 0; i < 16; i++) n -= cnt[0x90 | i]; OK(n == 0);
      for (k = 0; k < 9; k++) { em_key(WK[k], 1, 90); em_key(WK[k], 0, 0); } go(60); OK(loudness(700) > all * .5);
      /* a place keeps them */
      em_key(WK[0], 1, 90); em_key(WK[0], 0, 0); em_key(WK[8], 1, 90); em_key(WK[8], 0, 0); tap(B_HOME_); em_button(B_SAVE_, 1); go(15); em_key(26, 1, 90); em_key(26, 0, 0); em_button(B_SAVE_, 0); eng_mute(6); em_button(B_SAVE_, 1); go(15); em_button(B_SAVE_, 0); em_key(26, 1, 90); em_key(26, 0, 0); go(5); OK(eng_muted() == 257u); eng_mute(0); tap(B_HOME_); tap(B_FX_);
      /* STOP: silent after a beat; let go, and in less than half a second it is where the song is */
      em_key(26, 1, 90); go(60); OK(loudness(50) == 0 || loudness(50) < all * 1e-6); em_key(26, 0, 0); go(30); OK(loudness(300) > 0); tap(B_PLAY_); go(40); em_encoder(E_K4, -900); go(5); tap(B_HOME_); eng_notes = 0; }
    /* the roll: written step by step, heard with the song, live too */
    eng_notes = 1; tap(B_HOME_); tap(B_SEQ_); em_encoder(E_SELECT, 1); em_encoder(E_SELECT, 1); OK(roll_.bars == 2); tap(B_REC_);
    for (i = 0; i < 8; i++) { em_key(i * 2, 1, 80 + i); em_key(i * 2 + 7, 1, 80); go(2); em_key(i * 2, 0, 0); em_key(i * 2 + 7, 0, 0); go(1); } OK(roll_.n == 16); for (i = 0; i < 16; i++) OK((RV(roll_.v[i]) & 63) == (uint32_t)i / 2);
    tap(B_REC_); em_key(3, 1, 90); em_key(3, 0, 0); go(3); OK(roll_.n == 16); n = cnt[0x98]; tap(B_PLAY_); t0 = eng_tick(); while (eng_tick() < 4 * 192 - 20) go(1); tap(B_PLAY_); go(4); printf("roll notes %d\n", cnt[0x98] - n); OK(cnt[0x98] - n >= 32 && cnt[0x98] - n <= 34); OK(hanging() == 0);
    em_encoder(E_K4, -900); go(3); tap(B_REC_); tap(B_PLAY_); while (eng_tick() < 192 + 40) go(1); em_key(9, 1, 100); go(6); em_key(9, 0, 0); OK(roll_.n == 16); go(20); OK(roll_.n == 17); tap(B_PLAY_); go(3);
    em_encoder(E_K1, 3); em_encoder(E_K3, 1); em_encoder(E_K3, 1); em_encoder(E_K2, 3); n = roll_.n; em_encoder(E_K3, -1); em_encoder(E_K3, -1); em_encoder(E_K3, -1); OK(roll_.n <= n);
    for (i = 0; i < 6000; i++) { int r = rand(); switch (r % 7) { case 0: em_encoder(E_K1, r / 7 % 9 - 4); break; case 1: em_encoder(E_K2, r / 7 % 9 - 4); break; case 2: em_encoder(E_K3, r / 7 % 5 - 2); break; case 3: em_key(r / 7 % 27, r / 700 & 1, 1 + r / 1400 % 127); break; case 4: if (r / 7 % 40 == 0) tap(B_PLAY_); break; case 5: em_encoder(E_SELECT, r / 7 % 3 - 1); break; default: if (r / 7 % 30 == 0) tap(B_REC_); else if (r / 7 % 5 == 0) go(1); } OK(roll_.n <= NROLL); }
    for (i = 0; i < 27; i++) em_key(i, 0, 0); if (em_playing()) tap(B_PLAY_); go(50); OK(hanging() == 0);
    em_button(B_REC_, 1); go(40); em_button(B_REC_, 0); OK(roll_.n == 0);
    /* the places: everything comes back, with another song in between, and through the host's bytes */
    { Roll was; uint8_t keep[17][EM_SLOTMAX]; int len[17], g, num; const uint8_t *q;
      eng_notes = 0; if (!roll_.bars) em_encoder(E_SELECT, 1); if (!(em_button_leds() >> B_REC_ & 1)) tap(B_REC_); for (i = 0; i < 40; i++) { em_key(i % 20, 1, 30 + i); go(1); em_key(i % 20, 0, 0); } was = roll_; num = (int)em_number(); OK(was.n > 10);
      tap(B_EDIT_); em_encoder(E_K1, 7); em_encoder(E_K2, -2); tap(B_ENV_); em_encoder(E_K2, 3); g = eng_bpm(); tap(B_FX_); tap(B_FX_); em_encoder(E_K1, 20); em_encoder(E_K2, -20); tap(B_HOME_);
      while (em_slot_take() >= 0) ; em_button(B_SAVE_, 1); go(15); em_key(4, 1, 90); em_key(4, 0, 0); em_button(B_SAVE_, 0); OK(em_slot_take() == 2 && em_slot_take() == -1); q = em_slot(2, &n); printf("place %d bytes\n", n); OK(n > 46);
      tap(B_HOME_); em_encoder(E_SELECT, 5); tap(B_REC_); go(120); OK((int)em_number() != num); OK(eng_hand[0] == 50); tap(B_SEQ_); em_button(B_REC_, 1); go(40); em_button(B_REC_, 0); OK(!roll_.n); tap(B_PLAY_); go(10);
      em_button(B_SAVE_, 1); go(15); em_button(B_SAVE_, 0); em_key(5, 1, 90); em_key(5, 0, 0); em_key(6, 1, 9); em_key(6, 0, 0); go(5); em_key(4, 1, 90); em_key(4, 0, 0); go(120);
      OK((int)em_number() == num && em_playing()); OK(eng_bpm() == g && eng_hand[0] == 70 && eng_hand[1] == 30 && !memcmp(&was.v, &roll_.v, was.n * 3) && was.n == roll_.n && was.bars == roll_.bars); OK(eng_swapped(C_LEAD) >= 0);
      tap(B_GLO_); tap(B_GLO_); em_encoder(E_K1, 1); go(60); OK(em_slot_take() == 16);
      for (i = 0; i < 17; i++) { q = em_slot(i, &len[i]); memcpy(keep[i], q, len[i]); } em_init(); OK(!eng_sync); for (i = 0; i < 17; i++) em_slot_put(i, keep[i], len[i]); OK(eng_sync == 1); go(80); em_button(B_SAVE_, 1); go(15); em_button(B_SAVE_, 0); em_key(4, 1, 90); em_key(4, 0, 0); go(100); OK((int)em_number() == num && eng_bpm() == g && roll_.n == was.n);
      /* without a roll too */
      tap(B_SEQ_); em_button(B_REC_, 1); go(40); em_button(B_REC_, 0); while (roll_.bars) em_encoder(E_SELECT, -1); tap(B_EDIT_); em_encoder(E_K1, 5); g = eng_bpm(); em_button(B_SAVE_, 1); go(15); em_key(0, 1, 90); em_key(0, 0, 0); em_button(B_SAVE_, 0); q = em_slot(0, &n); OK(n == 45); memcpy(keep[0], q, n); em_init(); em_slot_put(0, keep[0], n); go(80); em_button(B_SAVE_, 1); go(15); em_button(B_SAVE_, 0); em_key(0, 1, 90); em_key(0, 0, 0); go(100); OK((int)em_number() == num && eng_bpm() == g);
      n = em_recs(); tap(B_HOME_); tap(B_SAVE_); OK(em_recs() == n + 1);      /* a tap still likes */
      for (i = 0; i < 4000; i++) { uint8_t z[EM_SLOTMAX]; for (k = 0; k < EM_SLOTMAX; k++) z[k] = (uint8_t)rand(); z[0] = 1; em_slot_put(i % 16, z, 1 + rand() % EM_SLOTMAX); if (i % 400 == 0) { em_key(4, 1, 90); em_key(4, 0, 0); go(100); tap(B_PLAY_); go(20); tap(B_SEQ_); go(3); tap(B_SAVE_); em_button(B_SAVE_, 1); go(14); em_button(B_SAVE_, 0); } }
    }
    /* every new song starts on a free place with an empty roll; what was written is kept by itself, and what was loaded stays as it was */
    { int n1, k0, j; uint8_t z[EM_SLOTMAX]; const uint8_t *q;
      #define WRITE(m) do { tap(B_HOME_); tap(B_SEQ_); tap(B_REC_); for (j = 0; j < (m); j++) { em_key(j * 2 % 24, 1, 90); go(1); em_key(j * 2 % 24, 0, 0); go(1); } tap(B_REC_); } while (0)
      #define NEW do { tap(B_HOME_); em_encoder(E_SELECT, 1); tap(B_REC_); go(120); } while (0)
      #define LEN(i) (em_slot(i, &n1), n1)
      em_init(); go(90); WRITE(4); OK(LEN(0) == 0); go(80); OK(LEN(0) == 45 + 12); NEW; OK(roll_.n == 0); WRITE(5); NEW; OK(LEN(1) == 45 + 15 && LEN(0) == 57 && roll_.n == 0);
      WRITE(3); go(80); OK(LEN(2) == 54); tap(B_SEQ_); tap(B_SEQ_); tap(B_SEQ_); em_button(B_REC_, 1); go(40); em_button(B_REC_, 0); go(3); OK(roll_.n == 0 && LEN(2) == 0);      /* cleared: its place is free again */
      em_button(B_SAVE_, 1); go(15); em_button(B_SAVE_, 0); em_key(0, 1, 90); em_key(0, 0, 0); go(120); OK(roll_.n == 4); q = em_slot(0, &k0); memcpy(z, q, k0);
      tap(B_HOME_); tap(B_SEQ_); tap(B_REC_); em_key(1, 1, 90); go(1); em_key(1, 0, 0); go(90); tap(B_REC_); NEW; OK(LEN(0) == k0 && !memcmp(z, em_slot(0, &n1), k0)); OK(LEN(2) > 45);      /* a loaded one is written on: into a free place */
      WRITE(2); tap(B_SAVE_); OK(LEN(3) == 51); while (em_slot_take() >= 0) ; em_button(B_SAVE_, 1); go(15); em_button(B_SAVE_, 0); em_encoder(E_K1, 1); em_encoder(E_K1, 1); em_key(2, 1, 90); em_key(2, 0, 0); OK(LEN(1) == 0 && em_slot_take() == 1); em_slot_put(3, z, 0); OK(LEN(3) == 0);
      for (i = 0; i < 20; i++) { NEW; WRITE(2); } for (i = k = 0; i < 16; i++) k += LEN(i) > 0; OK(k == 16); NEW; OK(roll_.n == 2); }
    printf(bad ? "%d BAD\n" : "all good\n", bad); return !!bad;
}
