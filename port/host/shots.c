/* the screen in its states, one after the other, as raw pictures */
#include <stdio.h>
#include <string.h>
#include "../../core/em.h"
static int32_t lr[512]; static uint32_t ms = 1000;
static void go(int n) { int a, b, i; while (n--) { for (i = 0; i < 6; i++) em_render(lr, 256); em_frame(ms += 33, &a, &b); } }
int main(int c, char **v)
{
    FILE *f = fopen(v[1], "wb"); int i;
    static uint16_t px[57600];
#define SHOT (em_rows(px, 0, 240), fwrite(px, 2, 57600, f))
    /* the twelve of the manual: home, genres, history, favorites, play on top, swap, parts, arpeggio, the song, after the song, punch in, start */
    (void)c; em_init(); go(60);
    em_button(B_SEL_, 1); for (i = 0; i < 9; i++) { em_encoder(E_K1, 3); em_encoder(E_K2, 1 + i); em_encoder(E_K3, 1); go(12); if (i % 3 != 1) em_button(B_SAVE_, 1); em_button(B_REC_, 1); go(60); }
#define NEXT do { em_button(B_SEL_, 1); em_encoder(E_K1, 1); em_encoder(E_K2, 3); go(20); em_button(B_REC_, 1); go(80); em_button(B_HOME_, 1); go(3); } while (0)
    em_button(B_HOME_, 1); em_button(B_PLAY_, 1); go(900); SHOT; em_button(B_SEL_, 1); em_encoder(E_K1, 2); go(20); em_button(B_REC_, 1); go(90); SHOT;
    em_button(B_LFO_, 1); em_encoder(E_K1, 3); go(20); em_button(B_REC_, 1); go(90); SHOT; em_button(B_LFO_, 1); em_encoder(E_K1, 2); go(20); em_button(B_REC_, 1); go(90); SHOT;
    NEXT; em_encoder(E_K4, 40); em_key(4, 1, 90); em_encoder(E_K1, 1); go(8); SHOT; em_key(4, 0, 0); em_button(B_HOME_, 1); NEXT; em_button(B_ENV_, 1); em_encoder(E_K1, 2); go(8); SHOT; em_button(B_HOME_, 1); NEXT; em_encoder(E_K4, 30); go(5); em_button(B_SEQ_, 1); for (i = 0; i < 3; i++) em_encoder(E_K2, 1); go(8); SHOT; em_button(B_HOME_, 1);
    NEXT; em_button(B_ARP_, 1); em_encoder(E_K1, 1); em_encoder(E_K1, 1); em_encoder(E_K1, 1); go(8); SHOT; em_encoder(E_K1, -1); em_button(B_HOME_, 1); NEXT; em_button(B_EDIT_, 1); em_encoder(E_K1, 4); em_encoder(E_K2, 1); go(8); SHOT; em_button(B_HOME_, 1); NEXT; em_button(B_GLO_, 1); em_encoder(E_K2, 1); em_encoder(E_K3, 1); go(8); SHOT; em_button(B_HOME_, 1);
    NEXT; em_button(B_FX_, 1); em_button(B_FX_, 0); em_key(0, 1, 90); em_key(7, 1, 90); go(5); SHOT; em_init(); em_intro(); go(72); SHOT; fclose(f); return 0;
}
