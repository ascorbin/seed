/* a song into a WAV: wav NUMBER OUT.wav [seconds]; without OUT only its make-up is printed */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../core/song.h"
const char *ins_name(int ch, int i);
static int32_t lr[512];
int main(int c, char **v)
{
    uint32_t n = (uint32_t)atoi(v[1]); int i, k; static const char TY[] = "?IGBUDXO"; uint32_t cnt[NCH] = {0};
    em_init(); cp_begin(n); while (cp_step() < 100) ;
    for (k = 0; k < (int)song.nev; k++) cnt[song.ev[k].ci & 7]++;
    printf("%09u %-18s %3d bpm key %2d mode %d  %3d bars %u:%02u  %u events  swing %d\n  ", n, style_name(song.style), song.bpm, song.key, song.mode, song.bars, song_seconds() / 60, song_seconds() % 60, song.nev, song.swing);
    for (i = 0; i < song.nsec; i++) printf("%c%d.%d%s ", TY[song.sec[i].type], song.sec[i].bars, song.sec[i].energy, song.sec[i].twist ? "*" : "");
    printf("\n  "); for (i = 0; i < NCH - 1; i++) printf("%s/%s:%u ", ins_name(i, song.inst[0][i]), ins_name(i, song.inst[1][i]), cnt[i]); printf("FX:%u\n", cnt[7]);
    if (c > 2) {
        FILE *f = fopen(v[2], "wb"); double sec = c > 3 ? atof(v[3]) : song_seconds() + 6, q = 0, pk = 0; uint32_t N = (uint32_t)(sec * 44100 / 256), b = N * 1024, h[11] = {0x46464952, 36 + b, 0x45564157, 0x20746D66, 16, 0x20001, 44100, 176400, 0x100004, 0x61746164, b};
        fwrite(h, 4, 11, f); eng_play(1);
        for (k = 0; k < (int)N; k++) { int16_t o[512]; em_render(lr, 256); for (i = 0; i < 512; i++) { double x = lr[i] / 8388608.0; o[i] = (int16_t)(x * 32767); q += x * x; if (fabs(x) > pk) pk = fabs(x); } fwrite(o, 2, 512, f); }
        fclose(f); printf("  rms %.1f peak %.1f\n", 10 * log10(q / N / 512), 20 * log10(pk));
    }
    return 0;
}
