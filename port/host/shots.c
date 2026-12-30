/* the screen in its states, one after the other, as raw pictures: the twenty of the manual (web/site/build.py says which) */
#include <stdio.h>
#include "../../core/song.h"
static int32_t lr[512]; static uint32_t ms = 1000; static uint16_t px[57600]; static FILE *f;
static void go(int n) { int a, b, i; while (n--) { for (i = 0; i < 6; i++) em_render(lr, 256); em_frame(ms += 33, &a, &b); } }
static void tap(int b) { em_button(b, 1); em_button(b, 0); go(3); }
static void turn(int e, int n) { int i; for (i = 0; i < (n < 0 ? -n : n); i++) em_encoder(e, n < 0 ? -1 : 1); go(2); }
static void shot(void) { go(30); em_rows(px, 0, 240); fwrite(px, 2, 57600, f); }
static void next(void) { tap(B_HOME_); tap(B_SEL_); turn(E_K1, 1); turn(E_K2, 3); go(20); tap(B_REC_); go(110); tap(B_HOME_); }      /* another genre, another colour */
static void key(int k) { em_key(k, 1, 90); go(1); em_key(k, 0, 0); }
int main(int c, char **v)
{
    static const int M[16] = {0, 7, 4, 12, 0, 9, 7, 14, 0, 7, 4, 16, 12, 9, 7, 4}; int i;
    (void)c; f = fopen(v[1], "wb"); em_init(); go(60);
    tap(B_SEL_); for (i = 0; i < 9; i++) { turn(E_K1, 3); turn(E_K2, 1 + i); turn(E_K3, 1); go(12); if (i % 3 != 1) tap(B_SAVE_); tap(B_REC_); go(80); }
    tap(B_HOME_); tap(B_PLAY_); go(900); shot();                                                     /* home */
    tap(B_SEL_); turn(E_K1, 2); go(20); tap(B_REC_); go(110); shot();                                /* genres */
    tap(B_LFO_); turn(E_K1, 3); go(20); tap(B_REC_); go(110); shot(); tap(B_LFO_); turn(E_K1, 2); go(20); tap(B_REC_); go(110); shot();      /* history, favorites */
    next(); turn(E_K4, 40); em_key(4, 1, 90); turn(E_K1, 1); shot(); em_key(4, 0, 0);                /* on top */
    next(); tap(B_ENV_); turn(E_K1, 2); shot();                                                      /* swap */
    next(); turn(E_K4, 30); tap(B_SEQ_); turn(E_K2, 3); shot(); turn(E_K2, -3);                      /* parts */
    next(); tap(B_SEQ_); tap(B_SEQ_); tap(B_PLAY_); turn(E_SELECT, 2); tap(B_REC_); for (i = 0; i < 16; i++) { em_key(M[i], 1, 40 + i * 5); go(1); em_key(M[i], 0, 0); turn(E_K1, i % 3 == 0); } turn(E_K1, -7); shot(); tap(B_REC_); tap(B_PLAY_);      /* piano roll */
    next(); tap(B_ARP_); turn(E_K1, 3); shot(); turn(E_K1, -3); next(); tap(B_EDIT_); turn(E_K1, 4); turn(E_K2, 1); shot();      /* arpeggio, the song */
    next(); tap(B_GLO_); turn(E_K2, 1); turn(E_K3, 1); shot(); turn(E_K2, -1);                       /* after the song */
    next(); tap(B_GLO_); tap(B_GLO_); turn(E_K1, 2); turn(E_K2, 1); shot(); next(); tap(B_GLO_); tap(B_GLO_); tap(B_GLO_); turn(E_K1, 8); shot(); tap(B_GLO_); shot(); tap(B_HOME_); tap(B_SEQ_); tap(B_SEQ_); tap(B_PLAY_); tap(B_REC_); for (i = 0; i < 12; i++) key(M[i]); tap(B_REC_); tap(B_PLAY_); next(); tap(B_SEQ_); tap(B_SEQ_); tap(B_PLAY_); tap(B_REC_); for (i = 0; i < 12; i++) key(M[i]); tap(B_REC_); tap(B_PLAY_); for (i = 0; i < 4; i++) tap(B_GLO_); shot(); tap(B_HOME_); tap(B_GLO_); tap(B_GLO_); turn(E_K1, -2); turn(E_K2, -1);      /* MIDI, channels, stems */
    next(); turn(E_K4, 30); tap(B_FX_); em_key(3, 1, 90); em_key(16, 1, 90); shot(); em_key(3, 0, 0); em_key(16, 0, 0);      /* punch in */
    next(); tap(B_FX_); turn(E_K1, 15); turn(E_K2, -20); turn(E_K3, 12); shot(); next(); tap(B_FX_); tap(B_FX_); tap(B_FX_); turn(E_K1, 3); turn(E_K2, 20); shot();      /* the rack */
    next(); for (i = 0; i < 6; i++) { static const int K[6] = {0, 2, 4, 6, 9, 12}; em_button(B_SAVE_, 1); go(15); key(K[i]); em_button(B_SAVE_, 0); } go(60); shot();      /* places */
    em_init(); em_intro(); go(42); shot(); fclose(f); return 0;
}
