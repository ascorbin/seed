/* SEED's picture and panel. A number in the middle, the song under it. Black ink; every number has a colour of its own, and so
 * long as a number has not been composed the paper is white: REC lets the colour run in from the left, bar by bar. */
#include "song.h"
#include "type.h"
#define W 240
#define H 240
#define SPLIT 169
static uint8_t fb[W * H] __attribute__((aligned(4))) EM_POOL;     /* a place in the ramps: 0..15 white paper to ink, 16..31 the song's colour to ink */
static uint16_t ramp[32];
static const uint8_t ink[2][16] = {{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, {16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31}};              /* paper to ink in sixteen steps, bytes turned: 0 white paper, 1 the song's colour */
static uint32_t dial = 909, now, last_ms, hot_ms, enc_ms;
static int hot = -1, streak, composing, prog, dirty, resume, want_rec, stop_ms, shown = -1, sec_shown = -1;
static f32 roll[9];
enum { HOME, PLAYP, FXP, ENVP, LFOP, GLOP, SELP, EDITP, SEQP, ARPP };
static int page, grp = C_LEAD, snd[NCH], lev = 80, oct, fx_down, fx_used, back;
static uint32_t fx_ms, held; static int layer = C_LEAD, lay_lev[NCH], seen_in[NCH]; static uint8_t how[27];         /* what each key began: 1 a note, 2 + n an effect */
const char *ins_name(int ch, int i);
static int iabs_(int x) { return x < 0 ? -x : x; }
/* ---- what is remembered: the last songs, the favorites, and what comes after a song ---- */
#define NHIST 50
#define NFAV 100
static uint32_t list_[2][NFAV], version_, queue_[24]; static int nl[2], qn, lfo_pg, sel[2];      /* 0 history, 1 favorites; the newest last */
static int loop_at, loop_len, tmp_, key_, sw_, lp_, arm, arr = 4, aro = 1; static uint32_t seq_ms; static int seq_i;      /* EDIT: beats more or less, semitones, swing more or less; SEQ: which loop; ARP: how, how fast, octaves */
static int rep, nxt, stay;                           /* repeat the song; else compose the next one; which: 0 any, 1 of the same genre, 2 of the same kind */
static int find_(int l, uint32_t n) { int i; for (i = nl[l] - 1; i >= 0; i--) if (list_[l][i] == n) return i; return -1; }
static void drop_(int l, int i) { for (; i + 1 < nl[l]; i++) list_[l][i] = list_[l][i + 1]; nl[l]--; }
static void put_(int l, uint32_t n, int max) { int i = find_(l, n); if (i >= 0) drop_(l, i); if (nl[l] >= max) drop_(l, 0); list_[l][nl[l]++] = n; }
void em_restore(uint32_t rec)
{
    uint32_t k = rec >> 30, n = rec & 0x3FFFFFFFu; int i;
    if (k == 3) { rep = (int)(n & 1u); nxt = (int)(n >> 1 & 1u) && !rep; stay = (int)(n >> 2 & 3u) % 3; return; }
    if (n >= 1000000000u) return;
    if (k == 0) put_(0, n, NHIST); else if (k == 1) put_(1, n, NFAV); else if ((i = find_(1, n)) >= 0) drop_(1, i);
    version_++;
}
static uint32_t opts(void) { return 3u << 30 | (uint32_t)(rep | nxt << 1 | stay << 2); }
static void note_(uint32_t rec)                      /* it has happened: into the lists, and on its way to the flash */
{
    int i; em_restore(rec); version_++;
    if (rec >> 30 == 3) for (i = 0; i < qn; i++) if (queue_[i] >> 30 == 3) { queue_[i] = rec; return; }
    if (qn == 24) { int k = 0; while (k < 23 && queue_[k] >> 30) k++; for (i = k; i < 23; i++) queue_[i] = queue_[i + 1]; qn--; }     /* full: an old song goes first */
    queue_[qn++] = rec;
}
int em_take(uint32_t *rec) { int i; if (!qn) return 0; *rec = queue_[0]; for (i = 1; i < qn; i++) queue_[i - 1] = queue_[i]; qn--; return 1; }
int em_recs(void) { return 1 + nl[0] + nl[1]; }
uint32_t em_rec(int i) { return i <= 0 ? opts() : i <= nl[0] ? list_[0][i - 1] : i - nl[0] <= nl[1] ? 1u << 30 | list_[1][i - 1 - nl[0]] : 0; }
uint32_t em_version(void) { return version_; }
uint32_t em_last(void) { return nl[0] ? list_[0][nl[0] - 1] : 0xFFFFFFFFu; }
static uint32_t following(void)                      /* the song after this one: always the same one after the same one, but none of the last fifty */
{
    uint32_t x = hash32(song.number * 2654435761u + 77u) % 1000000000u; int k = song.style, k2;
    for (;; x = (x + 1u) % 1000000000u) { k2 = cp_style(x); if ((stay == 0 || (stay == 1 ? k2 >> 3 == k >> 3 : k2 == k)) && find_(0, x) < 0) return x; }
}
static uint32_t luck = 2463534242u;                  /* the randomizer: stirred by when it is turned */
static uint32_t random_(int kind)                    /* any number of that kind */
{
    uint32_t x; luck = hash32(luck ^ now * 2654435761u) + 0x9E3779B9u; x = hash32(luck) % 1000000000u;
    while (cp_style(x) != kind || x == dial) x = (x + 1u) % 1000000000u;
    return x;
}
static uint8_t dens[MAXBAR]; static int dens_max; static uint32_t dens_at;
static const uint32_t PAPER[16] = {0xFFD800, 0xFF6F42, 0xFF5C97, 0xFF84D0, 0xCB86FF, 0xA398FF, 0x72B0FF, 0x46D4FF, 0x22E2CB, 0x34E982, 0xAAF230, 0xCDFF2E, 0xFFA922, 0xFF8585, 0xB9AEFF, 0x55EFB0};
static uint16_t rgb(uint32_t c, int k)               /* k 0 paper .. 15 ink */
{
    uint32_t r = (c >> 16 & 255u) * (uint32_t)(15 - k) / 15u, g = (c >> 8 & 255u) * (uint32_t)(15 - k) / 15u, b = (c & 255u) * (uint32_t)(15 - k) / 15u, v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3;
    return (uint16_t)(v >> 8 | v << 8);
}
static uint32_t colour(uint32_t n) { return PAPER[hash32(n * 2654435761u + 5u) >> 9 & 15u]; }
static void inks(uint32_t n) { int k; for (k = 0; k < 16; k++) { ramp[k] = rgb(0xF4F4F0, k); ramp[16 + k] = rgb(colour(n), k); } }
static void fill(int x, int y, int w, int h, uint8_t c) { int i, j, x1 = imin(W, x + w), y1 = imin(H, y + h); x = imax(x, 0); for (j = imax(y, 0); j < y1; j++) { uint8_t *d = fb + j * W; for (i = x; i < x1; i++) d[i] = c; } }
typedef struct { const uint8_t *a, *b; int edge, neg; } Pen;     /* left of edge one ramp, right of it the other; neg: paper on ink; a 0: nothing there */
static void glyph(const uint8_t *b, int gw, int gh, int x, int y, int y0, int y1, const Pen *p)
{
    int i, j;
    for (j = imax(0, y0 - y); j < gh && y + j < y1; j++) for (i = 0; i < gw; i++) { int k = j * gw + i, v = b[k >> 1] >> ((k & 1) * 4) & 15; if (v && x + i >= 0 && x + i < W && (p->a || x + i >= p->edge)) fb[(y + j) * W + x + i] = (x + i < p->edge ? p->a : p->b)[p->neg ? 15 - v : v]; }
}
static int at_(char c) { int k = 0; while (LCH[k] && LCH[k] != c) k++; return LCH[k] ? k : 0; }
static int wide(const Font *f, const char *s) { int w = 0; for (; *s; s++) w += f->w[at_(*s)]; return w; }
static void text(const Font *f, const char *s, int x, int y, int al, const Pen *p)     /* al 0 left, 1 middle, 2 right */
{
    if (al) x -= al == 1 ? wide(f, s) / 2 : wide(f, s);
    for (; *s; s++) { int k = at_(*s); glyph(f->b + f->at[k], f->w[k], f->h, x, y, 0, H, p); x += f->w[k]; }
}
static char *cat(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *num(char *d, uint32_t v, int digits) { char b[12]; int n = 0; do b[n++] = (char)('0' + v % 10u); while ((v /= 10u) || n < digits); while (n) *d++ = b[--n]; *d = 0; return d; }
static void mmss(char *d, uint32_t s) { d = num(d, s / 60u, 1); *d++ = ':'; num(d, s % 60u, 2); }
/* ---- the picture: what the hands do on top (0..TOP), the number (..SPLIT), the song: only the first ever shows something else ---- */
#define TOP 94
#define NX(i) (8 + (i) * 23 + (i) / 3 * 10)
#define NY 97
static int front(void) { return composing ? prog * W / 100 : W; }        /* how far the colour has run in */
static void draw_number(void)
{
    static const char *const KN[3] = {"PRESETS", "ALGORITHM", "SELECT"};
    int i, e = dial == song.number ? front() : 0; uint32_t q = dial; Pen p = {ink[1], ink[0], 0, 0};
    p.edge = e;
    fill(0, TOP, e, SPLIT - TOP, ink[1][0]); fill(e, TOP, W - e, SPLIT - TOP, ink[0][0]);
    for (i = 8; i >= 0; i--) {
        f32 to = (f32)(int32_t)(q % 10u), d = to - roll[i]; int a, off; q /= 10u;
        if (d > 5) d -= 10; if (d < -5) d += 10;
        if (absf(d) < 0.03f) roll[i] = to; else { roll[i] = fmodp(roll[i] + d * 0.42f, 10); dirty |= 1; }
        a = (int)roll[i]; off = (int)((roll[i] - (f32)a) * (f32)(DH + 8));
        glyph(DIG[a % 10], DW, DH, NX(i), NY - off, TOP, NY + DH + 2, &p);
        if (off) glyph(DIG[(a + 1) % 10], DW, DH, NX(i), NY - off + DH + 8, TOP, NY + DH + 2, &p);
    }
    for (i = 0; i < 3; i++) { Pen z = p; if (hot == i) { fill(NX(i * 3), 154, 67, 12, ink[NX(i * 3) < e][15]); z.neg = 1; } text(&SMALL, KN[i], NX(i * 3) + 33, 155, 1, &z); }
}
static const char *const GRP[NCH] = {"KICK", "SNARE", "TOPS", "BASS", "CHORD", "LEAD", "PLUCK", "FX"};
static const char *const XN[16] = {"LOW", "HIGH", "TEL", "RISE", "1/8", "1/16", "1/32", "TRIP", "REV", "STOP", "GATE", "BITS", "ECHO", "HALL", "MELO", "DRUM"};
static const char *const KEYN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const MODN[7] = {"MINOR", "DORIAN", "PHRYGIAN", "MINOR", "MAJOR", "MIXOLYDIAN", "LYDIAN"};
static const char *const SECN[8] = {"", "INTRO", "GROOVE", "BREAK", "BUILD", "DROP", "BRIDGE", "OUTRO"};
static int sec_now(void) { int i, b = (int)(eng_tick() / TPBAR), k = 0; for (i = 0; i < song.nsec; i++) if (SEC_AT(&song.sec[i]) <= b) k = i; return k; }
static void blocks(int x, int y, int n, int pitch, int w, int at) { int i; for (i = 0; i < n; i++) { fill(x + i * pitch, y, w, 9, ink[1][i == at ? 0 : 9]); } }
#define LX 10
#define LWD 220
#define LY 173
#define LHT 31
static int bar_x(int b) { return LX + b * LWD / imax(1, song.bars); }
EM_SLOW static void draw_top(void)
{
    char s[40], *d; int i; Pen p = {ink[1], ink[0], 0, 0};
    if (page == HOME) {
        p.edge = front(); fill(0, 0, p.edge, TOP, ink[1][0]); fill(p.edge, 0, W - p.edge, TOP, ink[0][0]);
        if (song.bpm && prog > 1) {
            text(&BIG, style_name(song.style), 8, 8, 0, &p); num(s, (uint32_t)eng_bpm(), 1); text(&BIG, s, W - 8, 8, 2, &p);
            cat(cat(cat(s, KEYN[(song.key + key_ + 12) % 12]), " "), MODN[song.mode % 7]);
            if (!composing) { text(&SMALL, SECN[song.sec[sec_now()].type & 7], 8, 27, 0, &p); }
            text(&SMALL, s, W - 8, 27, 2, &p);
        }
        fill(8, 40, W - 16, 1, ink[8 < p.edge][15]);
        { static const char *const F[4][4] = {{"KNOB 1 GROUP", "2 SOUND", "3 LEVEL", "KEYS PLAY"}, {"SEL GENRE", "LFO HISTORY LIKES", "ENV SWAP", 0}, {"SEQ LOOP", "ARP KEYS", "EDIT TEMPO KEY", 0}, {"GLOBAL REPEAT NEXT", "FX PUNCH IN", 0, 0}};
          int k, n, sum, x, gap; for (k = 0; k < 4; k++) { for (n = sum = 0; n < 4 && F[k][n]; n++) sum += wide(&SMALL, F[k][n]); gap = (W - 16 - sum) / (n - 1); for (x = 8, i = 0; i < n; i++) { text(&SMALL, F[k][i], i == n - 1 ? W - 8 : x, 43 + 12 * k + (k > 0), i == n - 1 ? 2 : 0, &p); x += wide(&SMALL, F[k][i]) + gap; } } }
        return;
    }
    p.edge = W; p.neg = 1; fill(0, 0, W, TOP, ink[1][15]);
    if (page == EDITP) {
        text(&SMALL, "THE SONG", 8, 6, 0, &p); text(&SMALL, tmp_ || key_ || sw_ ? "YOURS" : "AS COMPOSED", 124, 6, 1, &p); text(&SMALL, "HOME", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); num(s, (uint32_t)eng_bpm(), 1); text(&BIG, s, 8, 44, 0, &p); text(&SMALL, "TEMPO", 8, 71, 0, &p);
        text(&SMALL, "KNOB 2", 96, 29, 0, &p); d = s; if (key_) { *d++ = key_ < 0 ? '-' : '+'; } num(d, (uint32_t)iabs_(key_), 1); text(&BIG, s, 96, 44, 0, &p); d = cat(cat(s, "KEY "), KEYN[(song.key + key_ + 12) % 12]); text(&SMALL, s, 96, 71, 0, &p);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); num(s, (uint32_t)(song.swing + sw_), 1); text(&BIG, s, W - 8, 44, 2, &p); text(&SMALL, "SWING", W - 8, 71, 2, &p);
        return;
    }
    if (page == SEQP) {
        int k = sec_now(), x, x1; static const char *const LN[6] = {"OFF", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "PART"};
        text(&SMALL, "PARTS", 8, 6, 0, &p); text(&SMALL, "HOME", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, SECN[song.sec[k].type & 7], 8, 44, 0, &p); text(&SMALL, "KNOB 2 LOOP", W - 8, 29, 2, &p); text(&BIG, LN[lp_], W - 8, 44, 2, &p);
        for (i = 0; i < song.nsec; i++) { x = bar_x(SEC_AT(&song.sec[i])); x1 = bar_x(SEC_AT(&song.sec[i]) + song.sec[i].bars); fill(x, 71, x1 - x - 2, 10, ink[1][i == k ? 0 : 9]); }
        return;
    }
    if (page == ARPP) {
        static const char *const AN[5] = {"OFF", "UP", "DOWN", "UP DOWN", "RANDOM"}, *const RN[6] = {"1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/32"};
        text(&SMALL, "HELD KEYS IN A ROW", 8, 6, 0, &p); text(&SMALL, "HOME", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, AN[arm], 8, 44, 0, &p); blocks(8, 71, 5, 12, 10, arm);
        text(&SMALL, "KNOB 2", 112, 29, 0, &p); text(&BIG, RN[arr], 112, 44, 0, &p); blocks(112, 71, 6, 10, 8, arr);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); num(s, (uint32_t)aro, 1); text(&BIG, s, W - 8, 44, 2, &p); text(&SMALL, "OCTAVES", W - 8, 71, 2, &p);
        return;
    }
    if (page == PLAYP) {
        text(&SMALL, arm ? "ARP ON TOP" : "PLAY ON TOP", 8, 6, 0, &p); d = cat(s, "OCT "); if (oct >= 0) *d++ = '+'; else { *d++ = '-'; } num(d, (uint32_t)iabs_(oct), 1); text(&SMALL, s, 170, 6, 1, &p); text(&SMALL, "HOME", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, GRP[grp], 8, 44, 0, &p); blocks(8, 71, 8, 7, 5, grp);
        text(&SMALL, "KNOB 2", 78, 29, 0, &p); text(&BIG, ins_name(grp, snd[grp]), 78, 44, 0, &p); blocks(78, 71, 16, 6, 4, snd[grp]);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); num(s, (uint32_t)lev, 1); text(&BIG, s, W - 8, 44, 2, &p); fill(192, 71, 40, 9, ink[1][9]); fill(192, 71, 40 * lev / 100, 9, ink[1][0]);
        return;
    }
    if (page == ENVP) {
        int in = eng_swapped(layer) >= 0 ? eng_swapped(layer) : eng_sounds(layer);
        text(&SMALL, "SWAP LAYERS", 8, 6, 0, &p); text(&SMALL, eng_swapped(layer) >= 0 ? "YOURS" : "AS COMPOSED", 140, 6, 1, &p); text(&SMALL, "HOME", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, GRP[layer], 8, 44, 0, &p); blocks(8, 71, 7, 8, 6, layer);
        text(&SMALL, "KNOB 2", 78, 29, 0, &p); text(&BIG, ins_name(layer, in), 78, 44, 0, &p); blocks(78, 71, 16, 6, 4, in);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); num(s, (uint32_t)lay_lev[layer], 1); text(&BIG, s, W - 8, 44, 2, &p); fill(192, 71, 40, 9, ink[1][9]); fill(192, 71, 40 * lay_lev[layer] / 100, 9, ink[1][0]);
        return;
    }
    if (page == GLOP) {
        static const char *const ST_[3] = {"ANY", "GENRE", "KIND"};
        text(&SMALL, "AFTER THE SONG", 8, 6, 0, &p); text(&SMALL, "HOME", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, rep ? "ON" : "OFF", 8, 44, 0, &p); text(&SMALL, "REPEAT SONG", 8, 71, 0, &p);
        text(&SMALL, "KNOB 2", 96, 29, 0, &p); text(&BIG, nxt ? "ON" : "OFF", 96, 44, 0, &p); text(&SMALL, "AUTO NEXT", 96, 71, 0, &p);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); text(&BIG, ST_[stay], W - 8, 44, 2, &p); text(&SMALL, stay ? "STAY IN" : "STAY OFF", W - 8, 71, 2, &p);
        return;
    }
    if (page == LFOP) {                              /* the lists, the newest on top; the one that is turned to becomes the big number */
        int l = lfo_pg - 1, n = nl[l], top = iclamp(sel[l] - 2, 0, imax(0, n - 5));
        d = cat(s, l ? "FAVORITES " : "HISTORY "); if (n) { d = num(d, (uint32_t)(sel[l] + 1), 1); *d++ = '/'; num(d, (uint32_t)n, 1); }
        text(&SMALL, s, 8, 5, 0, &p); text(&SMALL, "KNOB 1", 126, 5, 1, &p); text(&SMALL, l ? "LFO HISTORY" : "LFO FAVORITES", W - 8, 5, 2, &p);
        if (!n) { text(&SMALL, l ? "NO FAVORITES YET" : "NOTHING COMPOSED YET", 120, 36, 1, &p); if (l) text(&SMALL, "SAVE LIKES THE BIG NUMBER", 120, 52, 1, &p); return; }
        for (i = 0; i < 5 && top + i < n; i++) {
            uint32_t v = list_[l][n - 1 - top - i]; int y = 19 + 15 * i; Pen z = p;
            if (v == dial) { fill(4, y, W - 8, 15, ink[1][0]); z.neg = 0; }
            d = num(s, v / 1000000u, 3); *d++ = ' '; d = num(d, v / 1000u % 1000u, 3); *d++ = ' '; num(d, v % 1000u, 3);
            text(&SMALL, s, 8, y + 3, 0, &z); text(&SMALL, style_name(cp_style(v)), 82, y + 3, 0, &z); if (find_(1, v) >= 0) text(&SMALL, "*", W - 8, y + 4, 2, &z);
        }
        return;
    }
    if (page == SELP) {
        text(&SMALL, "GENRES", 8, 6, 0, &p); text(&SMALL, "HOME", W - 8, 6, 2, &p);
        i = cp_style(dial); text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&SMALL, GENRE[i >> 3], 52, 29, 0, &p); blocks(150, 29, 8, 10, 8, i >> 3); text(&SMALL, "KNOB 2", 8, 49, 0, &p); text(&BIG, style_name(i), 52, 46, 0, &p); blocks(52, 65, 8, 22, 19, i & 7); text(&SMALL, "KNOB 3", 8, 79, 0, &p); text(&SMALL, "RANDOM NUMBER", 52, 79, 0, &p);
        return;
    }
    text(&SMALL, "PUNCH IN", 8, 5, 0, &p); text(&SMALL, "HOLD WHITE KEYS", 120, 5, 1, &p); text(&SMALL, "HOME", W - 8, 5, 2, &p);
    for (i = 0; i < 16; i++) {
        int x = 4 + (i & 7) * 29, y = 24 + (i >> 3) * 34, on = (int)(eng_fx_on() >> i & 1u); Pen z = p;
        if (on) { fill(x, y, 28, 32, ink[1][0]); z.neg = 0; } else fill(x, y, 28, 1, ink[1][9]);
        text(&SMALL, XN[i], x + 14, y + 12, 1, &z);
    }
}
static void count_bars(void)                         /* how much goes on in each bar: the outline of the song */
{
    for (; dens_at < song.nev; dens_at++) { const Ev *e = &song.ev[dens_at]; static const uint8_t WT[NCH] = {5, 4, 1, 3, 4, 3, 2, 3}; int b = e->t / TPBAR, v; if (b >= MAXBAR) continue; v = dens[b] + WT[e->ci & 7]; dens[b] = (uint8_t)imin(255, v); if (dens[b] > dens_max) dens_max = dens[b]; }
}
EM_SLOW static void draw_line(void)
{
    int i, x, e = front(), playing = eng_playing(), px = bar_x(0) + (song.bars ? (int)(eng_tick() * (uint32_t)LWD / (song.bars * (uint32_t)TPBAR)) : 0); char s[12]; Pen p = {ink[1], ink[0], 0, 0};
    p.edge = e; fill(0, SPLIT, e, H - SPLIT, ink[1][0]); fill(e, SPLIT, W - e, H - SPLIT, ink[0][0]);
    if (!song.bars) return;
    count_bars();
    for (i = 0; i < song.nsec; i++) {
        const Sec *q = &song.sec[i]; int b0 = SEC_AT(q), x0 = bar_x(b0), x1 = bar_x(b0 + q->bars) - 1;
        for (x = x0; x < x1; x++) {
            int b = (x - LX) * song.bars / LWD, h; uint8_t c; b = iclamp(b, b0, b0 + q->bars - 1);
            h = 3 + dens[b] * (LHT - 14) / imax(120, dens_max) + (q->type == T_DROP ? 11 : q->type == T_BUILD ? (b - b0) * 8 / q->bars : 0);
            c = composing || x < px || (!playing && !eng_tick()) ? ink[1][15] : ink[0][0];      /* what is still to come is white, like a number not yet composed */
            if (dens[b] || !composing) fill(x, LY + LHT - imin(LHT, h), 1, imin(LHT, h), c);
        }
    }
    if (composing) return;
    if (playing || eng_tick()) { fill(px - 1, LY - 2, 3, LHT + 4, ink[1][15]); fill(px - 2, LY - 2, 1, LHT + 4, ink[1][0]); fill(px + 2, LY - 2, 1, LHT + 4, ink[1][0]); }
    if (lp_) { x = bar_x(loop_at); fill(x, LY + LHT + 1, imax(3, bar_x(loop_at + loop_len) - x), 3, ink[1][15]); }
    mmss(s, eng_tick() * 60u / ((uint32_t)eng_bpm() * (uint32_t)TPQ)); text(&BIG, s, 8, 209, 0, &p); mmss(s, song.bars * 240u / (uint32_t)eng_bpm()); text(&BIG, s, W - 8, 209, 2, &p);
    text(&SMALL, "KNOB 4 SCROLL", 120, 211, 1, &p);
    text(&SMALL, playing ? "PLAY STOPS" : "PLAY STARTS", 8, 227, 0, &p); { Pen z = p; int w = wide(&SMALL, "REC COMPOSES"); if (dial != song.number) { fill(W - 10 - w, 225, w + 4, 13, ink[1][15]); z.neg = 1; } text(&SMALL, "REC COMPOSES", W - 8, 227, 2, &z); }
    { Pen z = p; int f = find_(1, dial) >= 0, w = wide(&SMALL, "FAVORITE"); if (f) { fill(114 - w / 2, 225, w + 4, 13, ink[1][15]); z.neg = 1; } text(&SMALL, f ? "FAVORITE" : nl[1] >= NFAV ? "LIST FULL" : "SAVE LIKES", 116, 227, 1, &z); }
}

/* ---- the panel ---- */
static int sec_seen = -1, fast; static uint32_t seen_dial = 0xFFFFFFFFu;
static void tune(void) { eng_tune(song.bpm + tmp_, key_, song.swing + sw_); }
static void cast_(void) { tmp_ = key_ = sw_ = lp_ = 0; eng_tune(0, 0, -1); eng_loop(0, 0); int k; for (k = 0; k < NCH; k++) { eng_swap(k, -1); eng_layer(k, lay_lev[k] = 80); } for (k = 0; k < C_FX; k++) snd[k] = song.inst[0][k]; }      /* the song's own instruments lie ready under KNOB 1 */
static void compose(uint32_t n)
{
    int i;
    eng_seek(0); cp_begin(n); inks(n); composing = 1; prog = 0; hot = -1; dens_at = 0; dens_max = 0;
    for (i = 0; i < MAXBAR; i++) dens[i] = 0;
    dirty = 7;
}
/* ---- the start: black, the name rolls in as numbers do, and while the song's colour runs in from the left its letters part and roll on into the number ---- */
static int in_, in_r; static uint32_t in_t, in_u;    /* 1 asked for, 2 the name stands, 3 on the way into the scene */
void em_intro(void) { in_ = 1; fast = 1; }
static void in_end(void) { if (in_) { in_ = 0; dirty = 7; } }
static f32 ease(f32 u) { u = sat(u); return u * u * (3 - 2 * u); }
static void reel(int x, f32 at, const int8_t *q, int n, const Pen *p)      /* what stands at place at of a wheel with n + 1 things on it */
{
    int a = imin((int)at, n), off = (int)((at - (f32)a) * (f32)(DH + 8));
    if (q[a] >= 0) glyph(DIG[q[a]], DW, DH, x, NY - off, TOP, NY + DH + 2, p);
    if (off && a < n && q[a + 1] >= 0) glyph(DIG[q[a + 1]], DW, DH, x, NY - off + DH + 8, TOP, NY + DH + 2, p);
}
#define NAME_X(i) (75 + (i) * 23)
EM_SLOW static int intro(void)                       /* 1: a new picture, all of it */
{
    static const uint8_t WH[16] = {15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
    static const int8_t IN[4][8] = {{-1, 3, 8, 10}, {-1, 7, 0, 6, 11}, {-1, 1, 9, 4, 8, 11}, {-1, 5, 2, 7, 3, 0, 12}}, SLOT[9] = {-1, -1, 0, 1, -1, 2, 3, -1, -1};
    int i, t, e = 0; Pen p = {0, WH, 0, 0};
    if (in_ == 1) { in_ = 2; in_t = now; in_r = 0; }
    t = (int)(now - in_t);
    if (in_ == 2 && t >= 2500 && !composing) { in_ = 3; in_u = now; }
    if (in_ == 3 && now - in_u >= 1000u) { in_end(); return 0; }
    if (in_ == 2 && in_r && t > 2100 && !(dirty & 8)) { return 0; }
    in_r = t > 2100; dirty &= ~8;
    if (in_ == 3) {
        e = (int)(ease((f32)(int)(now - in_u) * (1.0f / 950.0f)) * (f32)W);
        draw_top(); draw_number(); draw_line(); fill(0, TOP, W, NY + DH + 2 - TOP, ink[1][0]);
    }
    fill(e, 0, W - e, H, 15); p.edge = e;
    if (t > 1200) { text(&BIG, "1 Milliarde Tracks", W / 2, 172, 1, &p); text(&SMALL, "VERSION " EM_VERSION, W / 2, 222, 1, &p); if (in_ == 2) { int x = (t - 1200) * W / 500; fill(x, 170, W - x, H - 170, 15); } }
    p.a = ink[1];
    if (in_ == 2) for (i = 0; i < 4; i++) { f32 u = 1 - sat((f32)(t - 250 - i * 130) * (1.0f / 900.0f)); reel(NAME_X(i), (f32)(3 + i) * (1 - u * u * u), IN[i], 3 + i, &p); }
    else {
        uint32_t q = dial; f32 u = (f32)(int)(now - in_u) * (1.0f / 950.0f);
        for (i = 8; i >= 0; i--, q /= 10u) {
            int d = (int)(q % 10u), k = SLOT[i]; int8_t w[4]; w[0] = (int8_t)(k < 0 ? -1 : IN[k][3 + k]); w[1] = (int8_t)((d + 7) % 10); w[2] = (int8_t)((d + 9) % 10); w[3] = (int8_t)d;
            if (k < 0) reel(NX(i), 3 * ease((u - 0.35f) * (1.0f / 0.65f)), w, 3, &p); else reel(NAME_X(k) + (int)((f32)(NX(i) - NAME_X(k)) * ease(u * 1.15f)), 3 * ease(u), w, 3, &p);
        }
    }
    return 1;
}
void em_set_number(uint32_t n) { int i; dial = n % 1000000000u; for (i = 8, n = dial; i >= 0; i--, n /= 10u) roll[i] = (f32)(int32_t)(n % 10u); compose(dial); }
uint32_t em_number(void) { return song.ok ? song.number : 0xFFFFFFFFu; }
int em_playing(void) { return eng_playing(); }
int em_composing(void) { return composing || want_rec; }
static int goal; static uint32_t goal_ms;
static void fx_off(void) { int k; for (k = 0; k < 27; k++) if (how[k] > 1) { eng_fx(how[k] - 2, 0); how[k] = 0; } }
static const uint8_t WHITE[27] = {0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 7, 7, 8, 8, 9, 9, 10, 11, 11, 12, 12, 13, 14, 14, 15};
static int black(int k) { static const uint32_t B = 1u << 1 | 1u << 3 | 1u << 5 | 1u << 8 | 1u << 10 | 1u << 13 | 1u << 15 | 1u << 17 | 1u << 20 | 1u << 22 | 1u << 25; return (int)(B >> k & 1u); }
static int key_note(int k)                           /* the white keys are the song's own scale from its tonic on, a black one lies a semitone over the white one before it */
{
    static const uint8_t SC[7][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}};
    static const uint8_t LO[NCH] = {28, 0, 0, 29, 53, 60, 60, 53}; int w = WHITE[k], n, tonic = song.key + key_ + (song.ok ? song.sec[sec_now()].up : 0);
    if (grp == C_SNARE) return iclamp(60 + w - 7 + 12 * oct, 36, 84);
    if (grp == C_TOPS) return w < 5 ? w : 8 + (w - 5) % 8;               /* closed, open, ride, shaker, tambourine; eight drums */
    n = LO[grp] + (int)imod(tonic - LO[grp], 12) + SC[song.mode % 7][w % 7] + 12 * (w / 7) + black(k) + 12 * oct;
    return iclamp(n, 20, 108);
}
void em_key(int k, int down, int vel)
{ if (down) in_end();
    if (k < 0 || k > 26) return;
    if (how[k]) { if (how[k] == 1) eng_live(k, 0, 0, 0, 0, 0); else eng_fx(how[k] - 2, 0); how[k] = 0; held &= ~(1u << k); dirty |= 4; }
    if (!down) return;
    held |= 1u << k; dirty |= 4;
    if (page == FXP) { fx_used = 1; if (black(k)) { held &= ~(1u << k); return; } how[k] = (uint8_t)(2 + WHITE[k]); eng_fx(WHITE[k], 1); return; }
    if (page == HOME) page = PLAYP;
    how[k] = 1; eng_live(k, 1, grp, snd[grp], key_note(k), iclamp(vel, 1, 127));
}
uint32_t em_key_leds(void)                           /* what is held; else where the tonic lies, or the sixteen effects' keys */
{
    uint32_t m = held; int k;
    if (!held && page != FXP && page != HOME && grp != C_SNARE && grp != C_TOPS) for (k = 0; k < 27; k++) if (!black(k) && WHITE[k] % 7 == 0) m |= 1u << k;
    if (!held && page == FXP) for (k = 0; k < 27; k++) if (!black(k)) m |= 1u << k;
    return m;
}
static void loop_here(int bar)                       /* the loop that is chosen, around this bar and in step with its part */
{
    static const uint8_t LB[5] = {0, 1, 2, 4, 8}; int k = 0, i, a, n;
    if (!lp_ || !song.ok) { lp_ = 0; eng_loop(0, 0); return; }
    bar = iclamp(bar, 0, song.bars - 1); for (i = 0; i < song.nsec; i++) if (SEC_AT(&song.sec[i]) <= bar) k = i;
    a = SEC_AT(&song.sec[k]); n = lp_ == 5 ? song.sec[k].bars : LB[lp_]; loop_at = a + (bar - a) / n * n; loop_len = imin(n, song.bars - loop_at);
    eng_loop(loop_at, loop_len);
}
EM_SLOW static void top_knob(int e, int d)
{
    if (e == E_K4) {                                 /* through the song, a bar a click, further when turned without a rest */
        int b, n; static int s4; static uint32_t m4;
        if (composing || want_rec || !song.ok) return;
        if (now - m4 > 140u) s4 = 0; s4 += iabs_(d); m4 = now; n = s4 > 24 ? 4 : s4 > 10 ? 2 : 1;
        b = (now - goal_ms < 120u ? goal : (int)(eng_tick() / TPBAR)) + d * n; goal = iclamp(b, 0, song.bars - 1); goal_ms = now; if (lp_ && (goal < loop_at || goal >= loop_at + loop_len)) loop_here(goal); eng_seek((uint32_t)goal); dirty |= 6; return;
    }
    dirty |= 4;
    if (page == EDITP) {
        if (!song.ok) return;
        if (e == E_K1) tmp_ = iclamp(song.bpm + tmp_ + d, 60, 200) - song.bpm; else if (e == E_K2) key_ = iclamp(key_ + (d > 0 ? 1 : -1), -7, 7); else sw_ = iclamp(song.swing + sw_ + d, 0, 40) - song.swing;
        tune(); dirty |= 2; return;
    }
    if (page == SEQP) {
        if (!song.ok || composing || want_rec) return;
        if (e == E_K1) { seq_i = iclamp((now - seq_ms < 300u ? seq_i : sec_now()) + (d > 0 ? 1 : -1), 0, song.nsec - 1); seq_ms = now; goal = SEC_AT(&song.sec[seq_i]); goal_ms = now; if (lp_) loop_here(goal); eng_seek((uint32_t)goal); }
        else if (e == E_K2) { lp_ = iclamp(lp_ + (d > 0 ? 1 : -1), 0, 5); loop_here((int)(eng_tick() / TPBAR)); }
        dirty |= 2; return;
    }
    if (page == ARPP) {
        if (e == E_K1) arm = iclamp(arm + (d > 0 ? 1 : -1), 0, 4); else if (e == E_K2) arr = iclamp(arr + (d > 0 ? 1 : -1), 0, 5); else aro = iclamp(aro + (d > 0 ? 1 : -1), 1, 3);
        eng_arp(arm, arr, aro); return;
    }
    if (page == GLOP) {
        uint32_t was = opts();
        if (e == E_K1) { rep = d > 0; if (rep) nxt = 0; } else if (e == E_K2) { nxt = d > 0; if (nxt) rep = 0; } else stay = iclamp(stay + (d > 0 ? 1 : -1), 0, 2);
        if (opts() != was) note_(opts());
        return;
    }
    if (page == LFOP) {
        int l = lfo_pg - 1, n = nl[l];
        if (!n || e != E_K1) return;
        sel[l] = iclamp(sel[l], 0, n - 1); if (list_[l][n - 1 - sel[l]] == dial) sel[l] = iclamp(sel[l] + d, 0, n - 1);
        dial = list_[l][n - 1 - sel[l]]; hot = -1; dirty |= 1; return;
    }
    if (page == SELP) {                              /* KNOB 1 the genre, KNOB 2 the kind within it, KNOB 3 rolls another number of that kind */
        int to = cp_style(dial);
        if (e == E_K1) to = (int)imod((to >> 3) + d, 8) * 8 + (to & 7);
        else if (e == E_K2) to = (to & ~7) + (int)imod((to & 7) + d, 8);
        dial = random_(to); hot = -1; dirty |= 1; return;
    }
    if (page == ENVP) {
        if (e == E_K1) layer = (int)imod(layer + d, 7);
        else if (e == E_K2) eng_swap(layer, (int)imod((eng_swapped(layer) >= 0 ? eng_swapped(layer) : eng_sounds(layer)) + d, 16));
        else { lay_lev[layer] = iclamp(lay_lev[layer] + d * 2, 0, 100); eng_layer(layer, lay_lev[layer]); }
        return;
    }
    if (page == FXP) fx_off();
    page = PLAYP;
    if (e == E_K1) grp = (int)imod(grp + d, 8);
    else if (e == E_K2) snd[grp] = (int)imod(snd[grp] + d, 16);
    else { lev = iclamp(lev + d * 2, 0, 100); eng_live_level(lev); }
}
EM_SLOW void em_button(int b, int down)
{
    if (down) in_end();
    if (b == B_FX_) {                                /* tapped: the page stays until the next tap; held while keys are played: only so long */
        if (down) { fx_down = page == FXP ? 2 : 1; if (fx_down == 1) { back = page; page = FXP; } fx_used = 0; fx_ms = now; }
        else if (fx_down) { if (fx_down == 2 || fx_used || now - fx_ms > 400u) { fx_off(); page = fx_down == 2 ? HOME : back; } fx_down = 0; }
        dirty |= 4; return;
    }
    if (!down) return;
    if (b == B_REC_ && !composing && !want_rec) { want_rec = 1; resume = eng_playing(); eng_play(0); stop_ms = 0; }
    if (b == B_ENV_ || b == B_GLO_ || b == B_SEL_ || b == B_EDIT_ || b == B_SEQ_ || b == B_ARP_) { int to = b == B_ENV_ ? ENVP : b == B_GLO_ ? GLOP : b == B_SEL_ ? SELP : b == B_EDIT_ ? EDITP : b == B_SEQ_ ? SEQP : ARPP; fx_off(); page = page == to ? HOME : to; dirty |= 4; }
    if (b == B_LFO_) {                               /* history, favorites, and round again */
        int i; fx_off(); lfo_pg = page == LFOP ? 3 - lfo_pg : 1; page = LFOP; dirty |= 4;
        i = find_(lfo_pg - 1, dial); sel[lfo_pg - 1] = i >= 0 ? nl[lfo_pg - 1] - 1 - i : 0;
    }
    if (b == B_SAVE_) { int f = find_(1, dial) >= 0; if (f || nl[1] < NFAV) note_((f ? 2u : 1u) << 30 | dial); sel[1] = iclamp(sel[1], 0, imax(0, nl[1] - 1)); dirty |= 6; }
    if (b == B_HOME_ && page != HOME) { fx_off(); page = HOME; dirty |= 4; }
    if (b == B_OCTDN_ || b == B_OCTUP_) { if (page == FXP) return; if (page == HOME) page = PLAYP; oct = iclamp(oct + (b == B_OCTUP_ ? 1 : -1), -2, 2); dirty |= 4; }
    if (b == B_PLAY_) { if (composing || want_rec) resume = !resume; else if (song.ok) eng_play(!eng_playing()); dirty |= 2; }
}
void em_encoder(int e, int d)                        /* SELECT the last three digits, ALGORITHM the thousands, PRESETS the millions */
{
    if (d) in_end();
    static const uint32_t U[3] = {1, 1000, 1000000}; uint32_t v; int k;
    if (!d) return;
    if (e > E_PRESET) { if (e < NENC) top_knob(e, d); return; }
    if (e != 2 - hot || now - enc_ms > 140u) streak = 0;          /* the longer it is turned without a rest, the bigger the steps */
    streak += d < 0 ? -d : d; enc_ms = now;
    d *= streak > 60 ? 37 : streak > 30 ? 11 : streak > 14 ? 3 : 1;
    v = dial / U[e] % 1000u; k = imod((int)v + d, 1000);
    dial = dial - v * U[e] + (uint32_t)k * U[e];
    hot = 2 - e; hot_ms = now; dirty |= 1;
}
static const uint8_t PB[] = {B_HOME_, B_HOME_, B_FX_, B_ENV_, B_LFO_, B_GLO_, B_SEL_, B_EDIT_, B_SEQ_, B_ARP_};      /* one light says which page it is; those of HOME, PLAYP .. */
uint32_t em_button_leds(void) { return in_ ? 0 : (eng_playing() ? 1u << B_PLAY_ : 0) | 1u << PB[page] | (find_(1, dial) >= 0 ? 1u << B_SAVE_ : 0) | (composing || want_rec || dial != song.number ? (now / 260u & 1u || composing ? 1u << B_REC_ : 0) : 0); }
void em_rows(uint16_t *d, int y, int n) { const uint8_t *q = fb + y * W; int i; for (i = 0; i < n * W; i++) d[i] = ramp[q[i] & 31]; }
void *em_scratch(void) { return fb; }
void em_all_new(void) { dirty = 15; }
void em_init(void)
{
    in_ = 0; eng_init(); composing = want_rec = resume = fast = 0; nl[0] = nl[1] = qn = sel[0] = sel[1] = rep = nxt = stay = 0; lfo_pg = 1; tmp_ = key_ = sw_ = lp_ = arm = 0; arr = 4; aro = 1; song.ok = 0; song.bars = 0; song.nsec = 0; song.nev = 0; song.bpm = 0; now = last_ms = 0; shown = sec_shown = -1; prog = 0; page = HOME; grp = C_LEAD; lev = 80; oct = 0; held = 0; layer = C_LEAD; { int k; for (k = 0; k < NCH; k++) lay_lev[k] = 80; } fx_down = 0; goal_ms = 0; { int k; for (k = 0; k < 27; k++) how[k] = 0; }
    em_set_number(909);
}
int em_frame(uint32_t ms, int *y0, int *y1)
{
    int t, s;
    now = ms; (void)last_ms; last_ms = ms;
    if (want_rec && eng_idle()) { want_rec = 0; compose(dial); }
    if (composing) {
        for (t = 0; t < (fast ? 4 : 1) && (prog = cp_step()) < 100; t++) ;
        dirty = 7;
        if (prog >= 100) { composing = 0; fast = 0; cast_(); if (!nl[0] || list_[0][nl[0] - 1] != song.number) note_(song.number); if (sel[0]) sel[0] = 0; if (resume) { eng_play(1); resume = 0; } }
    }
    if (eng_ended()) {                               /* again, or on to the next: the number that is dialled already, or one that is found */
        dirty |= 6;
        if (rep) eng_play(1); else if (nxt && !want_rec && !composing) { if (dial == song.number) dial = following(); want_rec = resume = fast = 1; }
    }
    if (dial != seen_dial) { seen_dial = dial; dirty |= page == LFOP || page == SELP ? 7 : 3; }
    if (hot >= 0 && ms - hot_ms > 900u) { hot = -1; dirty |= 1; }
    t = (int)(eng_tick() * 2u / 192u); if ((page == HOME || page == SEQP) && song.ok && !composing && sec_now() != sec_seen) { sec_seen = sec_now(); dirty |= 4; } s = eng_playing(); if (t != shown || s != sec_shown) { shown = t; sec_shown = s; dirty |= 2; }
    if (page == ENVP && seen_in[layer] != eng_sounds(layer)) { seen_in[layer] = eng_sounds(layer); dirty |= 4; }
    if (in_) { if (intro()) { *y0 = 0; *y1 = H; return 1; } if (in_) return 0; }
    dirty &= 7; if (!dirty) return 0;
    *y0 = dirty & 4 ? 0 : dirty & 1 ? TOP : SPLIT; *y1 = dirty & 2 ? H : dirty & 1 ? SPLIT : TOP;
    t = dirty; dirty = 0;
    if (t & 4) draw_top();
    if (t & 1) draw_number();
    if (t & 2) draw_line();
    return 1;
}
