/* the way through the pages (v0.09): each button's pages end at HOME, nothing is lost by a tap. cc -std=gnu99 -O1 -fsanitize=address,undefined core/[all].c tests/nav.c -lm */
#include <stdio.h>
#include <string.h>
#include "../core/song.h"
static int32_t lr[512]; static uint32_t ms = 1000; static int a, b, bad;
static void go(int n) { int i; while (n--) { for (i = 0; i < 6; i++) em_render(lr, 256); em_frame(ms += 33, &a, &b); } }
#define OK(x) do { if (!(x)) { bad++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static void tap(int k) { em_button(k, 1); go(1); em_button(k, 0); go(1); }
static void hold(int k) { em_button(k, 1); go(30); em_button(k, 0); go(1); }
static const int WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static void key(int i) { em_key(WK[i], 1, 90); go(1); em_key(WK[i], 0, 0); go(1); }
static void turn(int e, int n) { int i; for (i = 0; i < (n < 0 ? -n : n); i++) em_encoder(e, n < 0 ? -1 : 1); go(1); }
#define LED(x) (em_button_leds() >> (x) & 1u)
static int len(int i) { int n; em_slot(i, &n); return n; }
static int tempo(int i) { int n; return (int8_t)em_slot(i, &n)[5]; }
static uint32_t snum(int i) { int n; const uint8_t *q = em_slot(i, &n); return q[1] | q[2] << 8 | q[3] << 16 | (uint32_t)q[4] << 24; }
static int full(void) { int i, n = 0; for (i = 0; i < 16; i++) n += len(i) > 0; return n; }
static void other(int d) { tap(B_HOME_); turn(E_SELECT, d); tap(B_REC_); go(110); }
int main(void)
{
    static const int BT[8] = {B_LFO_, B_SEQ_, B_GLO_, B_SEL_, B_ENV_, B_EDIT_, B_ARP_, B_FX_}, N[8] = {3, 3, 5, 2, 2, 2, 2, 4}; int i, k, bpm; uint32_t n;
    em_init(); go(90);
    for (i = 0; i < 8; i++) { tap(B_HOME_); for (k = 1; k < N[i]; k++) { tap(BT[i]); OK(LED(BT[i]) && !LED(B_HOME_)); } tap(BT[i]); OK(LED(B_HOME_)); }
    /* 1, 2: STORE and ERASE once; SAVE closes the slots and stores nothing */
    hold(B_SAVE_); for (i = 0; i < 3; i++) { turn(E_K1, 1); key(i); OK(len(i) == 45); } turn(E_K1, 2); key(2); OK(!len(2)); key(1); go(5); OK(len(1) == 45); key(0); go(5);
    tap(B_HOME_); tap(B_EDIT_); bpm = eng_bpm(); turn(E_K1, 10); tap(B_HOME_); hold(B_SAVE_); tap(B_SAVE_); OK(LED(B_HOME_)); OK(tempo(0) == 0 && full() == 2);
    /* 4: the same number once more: only held */
    OK(eng_bpm() == bpm + 10); tap(B_REC_); go(110); OK(eng_bpm() == bpm + 10); hold(B_REC_); go(110); OK(eng_bpm() == bpm && full() == 2);
    /* 5: what was turned goes into a free slot when another song comes, a loaded one stays; nothing turned: nothing kept */
    n = em_number(); other(1); OK(full() == 2); OK(em_number() == n + 1); tap(B_EDIT_); turn(E_K1, 5); other(1); OK(full() == 3 && snum(2) == n + 1 && tempo(2) == 5);
    hold(B_SAVE_); key(2); go(110); OK(em_number() == n + 1 && eng_bpm() != 0); tap(B_HOME_); tap(B_EDIT_); turn(E_K1, 2); other(1); OK(full() == 4 && tempo(2) == 5 && tempo(3) == 7);
    tap(B_FX_); tap(B_FX_); turn(E_K1, 8); other(1); OK(full() == 5); tap(B_ENV_); turn(E_K2, 1); other(1); OK(full() == 6); other(1); OK(full() == 6);
    for (i = 0; i < 12; i++) { tap(B_EDIT_); turn(E_K1, 1); other(1); } OK(full() == 16); hold(B_SAVE_); turn(E_K1, 2); key(15); tap(B_HOME_); OK(full() == 15);
    /* 3: REC writes on both pages of SEQ; the song stays */
    em_init(); go(90); turn(E_SELECT, 3); n = em_number(); tap(B_SEQ_); tap(B_SEQ_); tap(B_REC_); go(100); OK(em_number() == n && LED(B_REC_)); key(3); key(5); OK(roll_.n == 2); tap(B_REC_); OK(!LED(B_REC_)); key(4); OK(roll_.n == 2);
    tap(B_REC_); hold(B_REC_); OK(roll_.n == 2);     /* where the notes are not seen they are not cleared */
    tap(B_REC_); turn(E_K4, 8); tap(B_PLAY_); go(20); key(7); go(20); OK(roll_.n == 3); tap(B_PLAY_); go(60);
    tap(B_HOME_); tap(B_SEQ_); em_button(B_REC_, 1); go(40); em_button(B_REC_, 0); OK(!roll_.n);
    /* 7: the sound in the roll */
    { int ch, in, c2, i2; em_roll_note(20, &ch, &in); turn(E_PRESET, 1); em_roll_note(20, &c2, &i2); OK(c2 == (ch + 1) % 8); in = i2; turn(E_ALGO, 1); em_roll_note(20, &c2, &i2); OK(i2 == (in + 1) % 16); }
    /* 8: the tracks: KNOB 1 which, 2 on, 3 how loud */
    tap(B_HOME_); tap(B_FX_); key(4); OK(eng_muted() == 16u); key(4); OK(!eng_muted()); turn(E_K1, 1); turn(E_K2, -1); OK(eng_muted() == 32u); turn(E_K2, 1); OK(!eng_muted()); turn(E_K3, -10); hold(B_SAVE_); turn(E_K1, 1); key(0); { int m; const uint8_t *q = em_slot(0, &m); OK(q[8 + 5 * 3 + 1] == 60 && q[8 + 4 * 3 + 1] == 80); }
    tap(B_HOME_); em_button(B_FX_, 1); go(1); key(12); em_button(B_FX_, 0); go(1); OK(LED(B_HOME_) && !eng_fx_on());
    /* 9: EDIT and ENV held on their own page: that page alone as composed; held to open it: nothing */
    tap(B_EDIT_); bpm = eng_bpm(); turn(E_K1, 9); tap(B_ENV_); turn(E_K2, 1); OK(eng_swapped(0) >= 0 || eng_swapped(5) >= 0); tap(B_HOME_); hold(B_EDIT_); OK(LED(B_EDIT_) && eng_bpm() == bpm + 9); hold(B_EDIT_); OK(LED(B_EDIT_) && eng_bpm() == bpm); tap(B_EDIT_); OK(LED(B_HOME_));
    tap(B_ENV_); hold(B_ENV_); for (i = 0; i < 8; i++) OK(eng_swapped(i) < 0); OK(LED(B_ENV_)); em_button(B_ENV_, 1); turn(E_K1, 1); em_button(B_ENV_, 0); OK(LED(B_ENV_)); em_button(B_ENV_, 1); tap(B_EDIT_); em_button(B_ENV_, 0); OK(LED(B_EDIT_));
    printf(bad ? "%d BAD\n" : "nav fine\n", bad); return bad != 0;
}
