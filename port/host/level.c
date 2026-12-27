/* every instrument on its own, 1.2 s each, as floats to stdout (tests/calibrate.py weighs them) */
#include <stdio.h>
#include <string.h>
#include "../../core/song.h"
static int32_t lr[512];
int main(void)
{
    int ch, in, k, b, i; static const int8_t V[6] = {5, 50, 62, 65, 69, 74};
    static const uint8_t N[NCH] = {32, 60, K_CLOSED, 36, 0, 76, 72, 60}, G[NCH] = {24, 24, 6, 46, 90, 46, 10, 210};
    for (ch = 0; ch < NCH; ch++) for (in = 0; in < 16; in++) {
        eng_init(); memset(&song, 0, sizeof song); song.ok = 1; song.bpm = 125; song.bars = 40; song.nev = 1; song.nvox = 1; memcpy(song.vox[0], V, 6);
        song.npart = 1; song.part[0].bars = 40; { static const uint8_t D[NPAR] = {128, 128, 200, 0, 128, 0, 128, 0}; for (b = 0; b < NCH; b++) for (i = 0; i < NPAR; i++) song.part[0].c[b][i].a = song.part[0].c[b][i].b = D[i]; } song.part[0].g[G_LP].a = song.part[0].g[G_LP].b = 255;
        song.ev[0].t = 1; song.ev[0].ci = (uint8_t)(ch | in << 3); song.ev[0].note = N[ch]; song.ev[0].vel = 100; song.ev[0].gate = ch == C_FX && (in == 0 || in == 1 || in == 3) ? 100 : G[ch];
        eng_play(1);
        for (k = 0; k < 207; k++) { float o[512]; em_render(lr, 256); for (i = 0; i < 512; i++) o[i] = (float)lr[i] / 8300000.0f; fwrite(o, 4, 512, stdout); }
    }
    return 0;
}
