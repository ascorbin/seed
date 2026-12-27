/* two cores must sound as one, and a song must sound the same twice. cc -std=gnu99 -O2 core/[all].c tests/cores.c -lm */
#include <stdio.h>
#include "../core/song.h"
static int32_t lr[512]; static int jobs;
static int run(void (*f)(uint32_t), uint32_t x) { f(x); jobs++; return 1; }
static int done(void) { return 0; }
static uint32_t play(uint32_t n, int two, int blocks, int *hot, int64_t *dc)
{
    uint32_t h = 2166136261u; int k, i;
    em_two_cores(two ? run : 0, two ? done : 0); em_init(); cp_begin(n); while (cp_step() < 100) ; eng_play(1);
    for (k = 0; k < blocks; k++) { em_render(lr, 256); for (i = 0; i < 512; i++) { h = (h ^ (uint32_t)lr[i]) * 16777619u; if (lr[i] > 8388607 || lr[i] < -8388608) ++*hot; *dc += lr[i]; } }
    return h;
}
int main(void)
{
    int n, bad = 0, hot = 0; int64_t dc = 0;
    for (n = 0; n < 24; n++) { uint32_t s = (uint32_t)n * 41666667u, a = play(s, 0, 20000, &hot, &dc), b = play(s, 1, 20000, &hot, &dc), c = play(s, 0, 20000, &hot, &dc); if (a != b || a != c) { bad++; printf("FAIL %u: %08X %08X %08X\n", s, a, b, c); } }
    printf("24 songs, %d jobs, %d differ, %d samples too loud\n", jobs, bad, hot);
    return bad || hot;
}
