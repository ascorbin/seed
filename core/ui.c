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
enum { HOME, PLAYP, FXP, ENVP, LFOP, GLOP, SELP, EDITP, SEQP, ARPP, SLOTP };
static int sub;                                      /* which sheet of FX, GLOBAL, SEQ */
#define ROLLING (page == SEQP && !sub)
#define SEQING (page == SEQP)                        /* on both sheets of SEQ, REC writes and SAVE stores */
static int page, grp = C_LEAD, snd[NCH], lev = 80, oct, fx_down, fx_used, back;
static uint32_t fx_ms, held; static int layer = C_LEAD, lay_lev[NCH], seen_in[NCH]; static uint8_t how[27];         /* what each key began: 1 a note, 2 + n an effect */
const char *ins_name(int ch, int i);
static int iabs_(int x) { return x < 0 ? -x : x; }
/* ---- what is remembered: the last songs, the favorites, and what comes after a song ---- */
#define NHIST 50
#define NFAV 100
static uint32_t list_[2][NFAV], version_, queue_[24]; static int nl[2], qn, lfo_pg, sel[2];      /* 0 history, 1 favorites; the newest last */
static int loop_at, loop_len, tmp_, key_, sw_, lp_, arm, arr = 4, aro = 1; static uint32_t seq_ms; static int seq_i;      /* EDIT: beats more or less, semitones, swing more or less; SEQ: which loop; ARP: how, how fast, octaves */
static int fx_tr;                                    /* the track the knobs of the page FX turn: the last one that was pressed */
static int ch_new, rec_dn, hold_b = -1; static uint32_t rec_ms, rec_say, hold_ms;      /* something was turned that no slot has; REC, and the button of an open page, held */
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
    if (ROLLING) return;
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
static const char *const XN[16] = {"KICK", "SNR", "TOPS", "BASS", "CHRD", "LEAD", "PLCK", "FX", "YOU", "LPF", "HPF", "REV", "GATE", "1/8", "1/16", "STOP"}; static const uint8_t XK[7] = {X_LOW, X_HIGH, X_REV, X_GATE, X_L8, X_L16, X_STOP};      /* the white keys of the page FX: nine tracks, seven effects */
static const char *const KEYN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const MODN[7] = {"MINOR", "DORIAN", "PHRYGIAN", "MINOR", "MAJOR", "MIXOLYDIAN", "LYDIAN"};
static const char *const SECN[8] = {"", "INTRO", "GROOVE", "BREAK", "BUILD", "DROP", "BRIDGE", "OUTRO"};
static int r_at = -1;
void em_roll_at(int tick) { r_at = tick; }         /* (the notes of the roll as they are there, for a file; -1 where the song is) */
static int sec_now(void) { int i, b = (r_at >= 0 ? r_at : (int)eng_tick()) / TPBAR, k = 0; for (i = 0; i < song.nsec; i++) if (SEC_AT(&song.sec[i]) <= b) k = i; return k; }
static void blocks(int x, int y, int n, int pitch, int w, int at) { int i; for (i = 0; i < n; i++) { fill(x + i * pitch, y, w, 9, ink[1][i == at ? 0 : 9]); } }
#define LX 10
#define LWD 220
#define LY 173
#define LHT 31
static int bar_x(int b) { return LX + b * LWD / imax(1, song.bars); }
/* ---- the piano roll: 32 steps of up to 64, 15 white keys, the black ones between ---- */
static int ro_new; static uint32_t ro_ms;            /* notes that are not kept yet, and since when */
static int rs, rk = 21, rn = 1, rrec, rview; static uint32_t rrec_ms; static int rrec_dn;      /* the cursor: step, key (as in Roll), length; writing */
static struct { int step, key, vel, len, on; } rp_[27];
static int degree(int w, int blk, int o); static void go_(int to); static void tune(void); static int sl_at_(void); static int sl_said(void);
#define RSTEPS (imax(1, roll_.bars) * 16)
static int r_find(int st, int key) { int i; for (i = 0; i < roll_.n; i++) if ((RV(roll_.v[i]) & 0x1FFFu) == (uint32_t)(st | key << 6)) return i; return -1; }
static void r_del(int i) { int j; if (i < 0) return; ro_new = 1; ro_ms = now; for (j = i; j + 1 < roll_.n; j++) { roll_.v[j][0] = roll_.v[j + 1][0]; roll_.v[j][1] = roll_.v[j + 1][1]; roll_.v[j][2] = roll_.v[j + 1][2]; } roll_.n--; }
static void roll0(void) { int i; roll_.n = 0; for (i = 0; i < NROLL; i++) roll_arp[i] = 0; }
static void r_put(int st, int key, int len, int vel)
{
    uint32_t v = (uint32_t)(st | key << 6 | (iclamp(len, 1, 16) - 1) << 13) | (uint32_t)iclamp(vel, 1, 127) << 17; int i;
    r_del(r_find(st, key)); if (roll_arp[st] == key + 1) roll_arp[st] = 0; if (roll_.n >= NROLL) return; ro_new = 1; ro_ms = now;
    i = roll_.n; roll_.v[i][0] = (uint8_t)v; roll_.v[i][1] = (uint8_t)(v >> 8); roll_.v[i][2] = (uint8_t)(v >> 16); roll_.n = (uint8_t)(i + 1);
    if (!roll_.bars) roll_.bars = 1;
}
/* the arpeggio into the roll: a note of its own takes the place of those it wrote there before; what the keys wrote stays */
#define ARPING (arm && grp != C_FX)
#define ARPFITS (arr == 0 || arr == 2 || arr == 4)   /* quarters, eighths, sixteenths: the others are not on its steps */
static uint8_t ak[27], av[27];                       /* the keys that are held: as in Roll, and how hard */
static void a_put(int st, int key, int span, int vel)
{
    int i, q = r_find(st, key), l = span > 2 ? 3 : 1;
    if ((key & 63) > 43) key = -1;
    if (q >= 0 && key >= 0 && roll_arp[st] == key + 1 && (int)(RV(roll_.v[q]) >> 13 & 15u) == l - 1) st++, span--;      /* there already */
    else q = -1;
    for (i = st; i < st + span && i < RSTEPS; i++) if (roll_arp[i]) { r_del(r_find(i, roll_arp[i] - 1)); roll_arp[i] = 0; }
    if (q >= 0 || key < 0 || r_find(st, key) >= 0) return;
    r_put(st, key, l, vel); if (r_find(st, key) >= 0) roll_arp[st] = (uint8_t)(key + 1);
}
static void a_fill(void)                             /* the song stands: from the cursor's bar to the end at once, the cursor on to the next bar */
{
    static uint32_t seed = 77; int k, n = 0, ks[8], s, i = 0, j, span = arr == 0 ? 4 : arr == 2 ? 2 : 1;
    for (k = 0; k < 27; k++) if (rp_[k].on == 4) { rp_[k].on = 0; if (n < 8) ks[n++] = k; }
    if (!n) return;
    rs = rs / 16 * 16;                               /* (whole bars) */
    for (s = rs; s < RSTEPS; s += span, i++) { j = eng_arp_at(arm, i, n * aro, &seed); k = ks[j % n]; a_put(s, ak[k] + (grp > C_TOPS ? 7 * (j / n) : 0), span, av[k]); }
    rs = (rs / 16 + 1) * 16 % RSTEPS; rview = rs / 32; dirty |= 4;
}
static void a_live(void)
{
    uint32_t x; eng_arpw = SEQING && rrec && ARPING && ARPFITS;
    while (eng_arp_told(&x)) if (eng_arpw) { int k = (int)(x >> 6 & 31u); if (k < 27) { rs = (int)(x & 63u) % RSTEPS; a_put(rs, ak[k] + (grp > C_TOPS ? 7 * (int)(x >> 11 & 3u) : 0), (int)(x >> 13 & 7u), av[k]); dirty |= 4; } }
}
static void head(const char *t, int n, int at, const Pen *p)      /* a thin line for each sheet the page has, the one that is on brighter; its name */
{
    int i; for (i = 0; i < n; i++) fill(8 + i * 5, 6, i == at ? 2 : 1, 9, ink[1][i == at ? 0 : 7]);
    text(&SMALL, t, 12 + n * 5, 6, 0, p);
}
static void writes(const Pen *p)                     /* at the top right of both sheets of SEQ: do the keys write */
{
    char s[24], *d; Pen z = *p; const char *t = s; int w;
    if (!rrec) t = sub ? "REC WRITES" : "HOLD REC CLEARS"; else if (ARPING) t = ARPFITS ? "WRITES ARP" : arr == 5 ? "NO ARP IN 1/32" : "NO ARP IN TRIPLETS"; else if (eng_playing()) t = "WRITES LIVE"; else if (!sub) t = "WRITES";
    else { d = cat(s, "WRITES "); d = num(d, (uint32_t)rs + 1, 1); *d++ = '/'; num(d, (uint32_t)RSTEPS, 1); }
    w = wide(&SMALL, t); if (rrec) { fill(W - 10 - w, 4, w + 4, 13, ink[1][0]); z.neg = 0; } text(&SMALL, t, W - 8, 6, 2, &z);
}
EM_SLOW static void draw_roll(void)
{
    char s[24], *d; int i, x, y, lo = iclamp((rk & 63) - 7, 0, 29), n, now_ = eng_playing() && roll_.bars ? (int)(eng_tick() / 12u) % RSTEPS : -1, v0 = rview * 32; Pen p = {ink[1], ink[1], 0, 1};
    fill(0, 0, W, SPLIT, ink[1][15]);
    if (sl_at_() < 0) cat(s, "NO SLOT FREE"); else { d = cat(s, "SLOT "); num(d, (uint32_t)sl_at_() + 1, 1); } head(s, 2, 0, &p);
    writes(&p);
    for (i = 0; i <= 32; i++) if (!(i & 3)) fill(8 + i * 7, 20, 1, 105, ink[1][i & 15 ? 12 : 8]);
    for (i = 0; i < 15; i++) if ((lo + i) % 7 == 0) fill(8, 20 + (14 - i) * 7, 224, 7, ink[1][13]);
    if (now_ >= v0 && now_ < v0 + 32) fill(8 + (now_ - v0) * 7, 20, 7, 105, ink[1][10]);
    if (RSTEPS < v0 + 32) fill(9 + (RSTEPS - v0) * 7, 20, 32 * 7 - (RSTEPS - v0) * 7, 105, ink[1][15]);
    for (i = 0; i < roll_.n; i++) {
        uint32_t v = RV(roll_.v[i]); int st = (int)(v & 63u), k = (int)(v >> 6 & 63u) - lo, l = (int)(v >> 13 & 15u) + 1;
        if (st >= RSTEPS || k < 0 || k > 14 || st + l <= v0 || st >= v0 + 32) continue;
        x = imax(st, v0); l = imin(st + l, v0 + 32) - x; y = 21 + (14 - k) * 7 - (v >> 12 & 1u ? 3 : 0);
        fill(8 + (x - v0) * 7, y, l * 7 - 1, 5, ink[1][(v >> 17) < 50 ? 6 : (v >> 17) < 90 ? 3 : 0]);
    }
    if (rs >= v0 && rs < v0 + 32) { x = 8 + (rs - v0) * 7; y = 20 + (14 - ((rk & 63) - lo)) * 7 - (rk & 64 ? 3 : 0); i = imin(rn, v0 + 32 - rs) * 7; fill(x - 1, y - 1, i + 1, 1, ink[0][0]); fill(x - 1, y + 7, i + 1, 1, ink[0][0]); fill(x - 1, y - 1, 1, 9, ink[0][0]); fill(x + i - 1, y - 1, 1, 9, ink[0][0]); }
    n = degree(rk & 63, rk >> 6, -2);
    text(&SMALL, "KNOB 1 STEP", 8, 127, 0, &p); d = num(s, (uint32_t)rs + 1, 1); *d++ = '/'; num(d, (uint32_t)RSTEPS, 1); text(&BIG, s, 8, 138, 0, &p);
    text(&SMALL, "2 NOTE", 77, 127, 0, &p); if (grp == C_TOPS || grp == C_SNARE) num(s, (uint32_t)(rk & 63), 1); else { d = cat(s, KEYN[imod(n, 12)]); num(d, (uint32_t)(n / 12 - 1), 1); } text(&BIG, s, 77, 138, 0, &p);
    text(&SMALL, "3 LEN", 115, 127, 0, &p); i = r_find(rs, rk); num(s, i < 0 ? 0 : (uint32_t)rn, 1); text(&BIG, s, 115, 138, 0, &p);
    text(&SMALL, "SELECT STEPS", W - 8, 127, 2, &p); if (roll_.bars) num(s, (uint32_t)RSTEPS, 1); else cat(s, "OFF"); text(&BIG, s, W - 8, 138, 2, &p);
    { const char *t = rrec_dn && now - rrec_ms > 300u ? "HOLD ON: ALL NOTES GO" : rrec && roll_.n >= NROLL ? "64 NOTES: FULL" : sl_said() ? "SAVED" : 0; if (t) text(&SMALL, t, 8, 155, 0, &p); else { cat(cat(s, "PRESETS "), GRP[grp]); text(&SMALL, s, 8, 155, 0, &p); cat(cat(s, "ALGORITHM "), ins_name(grp, snd[grp])); text(&SMALL, s, W - 8, 155, 2, &p); } }
}
/* ---- the song as letters: its number, what was turned, the roll and who plays it, five bits a letter (0-9 A-V) ----------------------------
 * 2 bits: 0 the number alone, 1 with the rack and EDIT, 2 with the roll too; 30 the number; then the rack in steps of two (five times 6, the
 * echo's time 3), speed - 60 (8), key + 7 (4), swing (6). The roll: bars - 1 (2), group (3), sound (4), level / 4 (5), 1 with velocities, the
 * lowest key (6), bits a key takes above it (3); then step by step: 1 and a note as often as there is one, 0. A note: black, key, 1 or 0 and
 * its length - 1 (4), velocity / 16 (3) */
#define LINKMAX 165
typedef struct { uint8_t *c; int n; } Bits;
static void put_bits(Bits *b, uint32_t v, int k) { while (k--) { if (b->n < LINKMAX * 5) b->c[b->n / 5] = (uint8_t)((b->n % 5 ? b->c[b->n / 5] : 0) | (v >> k & 1u) << (4 - b->n % 5)); b->n++; } }
EM_SLOW static int link_(uint8_t *c, int *lost)      /* how many letters; lost: the roll did not go in */
{
    Bits b = {c, 0}; int k, i, st, vel, lo = 63, hi = 0, m = 0, w = 0, base; int own = dial == song.number && song.ok && !composing;
    *lost = 0;
    for (i = 0; i < roll_.n; i++) { uint32_t v = RV(roll_.v[i]); if ((int)(v & 63u) < roll_.bars * 16) { m++; lo = imin(lo, (int)(v >> 6 & 63u)); hi = imax(hi, (int)(v >> 6 & 63u)); } }
    if (m) while ((hi - lo) >> w) w++;
    put_bits(&b, !own ? 0 : m ? 2 : 1, 2); put_bits(&b, dial, 30);
    if (own) {
        for (k = 0; k < NHAND; k++) if (k == H_TIME) put_bits(&b, eng_hand[k], 3); else put_bits(&b, (uint32_t)(eng_hand[k] + 1) / 2u, 6);
        put_bits(&b, (uint32_t)(song.bpm + tmp_ - 60), 8); put_bits(&b, (uint32_t)(key_ + 7), 4); put_bits(&b, (uint32_t)(song.swing + sw_), 6);
        base = b.n;
        for (vel = 1; m && vel >= 0; vel--) {
            b.n = base; put_bits(&b, (uint32_t)roll_.bars - 1u, 2); put_bits(&b, (uint32_t)grp, 3); put_bits(&b, (uint32_t)snd[grp], 4); put_bits(&b, (uint32_t)(lev + 2) / 4u, 5); put_bits(&b, (uint32_t)vel, 1); put_bits(&b, (uint32_t)lo, 6); put_bits(&b, (uint32_t)w, 3);
            for (st = 0; st < roll_.bars * 16; st++) {
                for (i = 0; i < roll_.n; i++) { uint32_t v = RV(roll_.v[i]), l = v >> 13 & 15u; if ((int)(v & 63u) != st) continue; put_bits(&b, 1, 1); put_bits(&b, v >> 12, 1); put_bits(&b, (v >> 6 & 63u) - (uint32_t)lo, w); if (l) { put_bits(&b, 0, 1); put_bits(&b, l, 4); } else put_bits(&b, 1, 1); if (vel) put_bits(&b, v >> 21, 3); }
                put_bits(&b, 0, 1);
            }
            if (b.n <= LINKMAX * 5) break;
        }
        if (vel < 0) { b.n = base; c[0] = (uint8_t)((c[0] & 7) | 1 << 3); *lost = 1; for (k = base; k % 5; k++) c[k / 5] &= (uint8_t)~(16 >> k % 5); }
    }
    return (b.n + 4) / 5;
}
#ifdef EM_EXPORT                                     /* the other way: the browser version opens such a link */
static uint8_t ln_[LINKMAX + 1]; static int ln_n, ln_want, ln_at;
static uint32_t get_bits(int k) { uint32_t v = 0; while (k--) { v = v << 1 | (ln_at < ln_n * 5 ? ln_[ln_at / 5] >> (4 - ln_at % 5) & 1u : 0u); ln_at++; } return v; }
uint32_t em_open(const char *q)                      /* the number; 0xFFFFFFFF: it is none of ours */
{
    uint32_t n, k; ln_want = 0;
    for (ln_n = 0; ln_n < LINKMAX && q[ln_n]; ln_n++) { char c = q[ln_n]; int v = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'V' ? c - 'A' + 10 : c >= 'a' && c <= 'v' ? c - 'a' + 10 : -1; if (v < 0) return 0xFFFFFFFFu; ln_[ln_n] = (uint8_t)v; }
    ln_at = 0; k = get_bits(2); n = get_bits(30); if (k > 2 || n >= 1000000000u || (k ? ln_n < 17 : ln_n != 7)) return 0xFFFFFFFFu;
    em_set_number(n); ln_want = 1; return n;
}
static void link_turn(void)
{
    uint32_t kind; int k, v, st, w, lo, vel; ln_want = 0; ln_at = 0;
    roll0(); ro_new = 0; kind = get_bits(2); if (get_bits(30) != song.number || !kind) return;
    for (k = 0; k < NHAND; k++) eng_hand[k] = (uint8_t)(k == H_TIME ? imin((int)get_bits(3), 6) : imin((int)get_bits(6) * 2, 100));
    tmp_ = iclamp((int)get_bits(8) + 60, 60, 200) - song.bpm; key_ = iclamp((int)get_bits(4) - 7, -7, 7); sw_ = iclamp((int)get_bits(6), 0, 40) - song.swing; if (tmp_ || key_ || sw_) tune();
    if (kind != 2) return;
    roll0(); roll_.bars = (uint8_t)(get_bits(2) + 1); grp = (int)get_bits(3); snd[grp] = (int)get_bits(4); lev = imin((int)get_bits(5) * 4, 100); eng_live_level(lev); vel = (int)get_bits(1); lo = (int)get_bits(6); w = (int)get_bits(3);
    for (st = 0; st < roll_.bars * 16; st++) while (get_bits(1) && roll_.n < NROLL) { int b = (int)get_bits(1), key = imin(lo + (int)get_bits(w), 43), l = get_bits(1) ? 1 : (int)get_bits(4) + 1; v = vel ? (int)get_bits(3) * 16 + 8 : 100; r_put(st, key | b << 6, l, v); }
    if (roll_.n) rk = (int)(RV(roll_.v[0]) >> 6 & 127u);
    ro_new = 0; rs = rview = 0;
}
#endif
/* ---- and the letters behind the address as a square to scan: 25 dots wide, or 41 when there is a roll (QR version 2 and 6, level L, mask 4) ---- */
static uint8_t gmul(uint32_t x, uint32_t y) { uint32_t z = 0; for (; y; y >>= 1, x = x << 1 ^ (x & 128u ? 0x11Du : 0u)) if (y & 1u) z ^= x; return (uint8_t)z; }
static uint8_t cw_[172]; static int cwn;             /* the code words, by bits */
static void qbits(uint32_t v, int k, int max) { while (k-- && cwn < max * 8) { if (v >> k & 1u) cw_[cwn >> 3] |= (uint8_t)(128 >> (cwn & 7)); cwn++; } }
static void qalnum(const uint8_t *c, int n, int max) { int i; qbits(2, 4, max); qbits((uint32_t)n, 9, max); for (i = 0; i + 1 < n; i += 2) qbits(c[i] * 45u + c[i + 1], 11, max); if (n & 1) qbits(c[n - 1], 6, max); }
static uint32_t qm[41][2], qf[41][2];                /* dark; and what is not free for the bits */
static void qset(int x, int y, int d) { if (x < 0 || y < 0 || x > 40 || y > 40) return; qf[y][x >> 5] |= 1u << (x & 31); if (d) qm[y][x >> 5] |= 1u << (x & 31); else qm[y][x >> 5] &= ~(1u << (x & 31)); }
EM_SLOW static int square(const uint8_t *c, int n)   /* how many dots wide */
{
    static const uint8_t AD[24] = {17, 29, 29, 25, 28, 44, 43, 43, 24, 32, 18, 22, 10, 17, 23, 42, 13, 14, 43, 28, 14, 14, 13, 43};      /* HTTPS://OWIMAHN.DE/SEED/ */
    int big = n > 17, z = big ? 41 : 25, nd = big ? 68 : 34, ne = big ? 18 : 10, nb = big ? 2 : 1, D = nd * nb, i, j, k, x, y, up, b; uint8_t ge[18]; uint32_t f;
    for (i = 0; i < 172; i++) cw_[i] = 0;
    cwn = 0; qalnum(AD, 24, D); qbits(4, 4, D); qbits(1, 8, D); qbits('?', 8, D); qalnum(c, n, D); qbits(0, 4, D); cwn = (cwn + 7) & ~7; for (i = 0; cwn < D * 8; i++) qbits(i & 1 ? 0x11 : 0xEC, 8, D);
    for (i = 0; i < ne; i++) ge[i] = i == ne - 1;
    for (k = 1, i = 0; i < ne; i++) { for (j = 0; j < ne; j++) ge[j] = (uint8_t)(gmul(ge[j], (uint32_t)k) ^ (j + 1 < ne ? ge[j + 1] : 0)); k = gmul((uint32_t)k, 2); }
    for (b = 0; b < nb; b++) { uint8_t *e = cw_ + D + b * ne; for (i = 0; i < nd; i++) { f = cw_[b * nd + i] ^ e[0]; for (k = 0; k < ne; k++) e[k] = (uint8_t)((k + 1 < ne ? e[k + 1] : 0) ^ gmul(ge[k], f)); } }
    for (i = 0; i < 41; i++) qm[i][0] = qm[i][1] = qf[i][0] = qf[i][1] = 0;
    for (i = 0; i < z; i++) { qset(6, i, !(i & 1)); qset(i, 6, !(i & 1)); }
    for (k = 0; k < 3; k++) for (y = -4; y <= 4; y++) for (x = -4; x <= 4; x++) { int cx = k == 1 ? z - 4 : 3, cy = k == 2 ? z - 4 : 3, d = imax(iabs_(x), iabs_(y)); if (cx + x < z && cy + y < z) qset(cx + x, cy + y, d != 2 && d != 4); }
    for (y = -2; y <= 2; y++) for (x = -2; x <= 2; x++) qset(z - 7 + x, z - 7 + y, imax(iabs_(x), iabs_(y)) != 1);
    f = 0x662F;                                      /* level L, mask 4, with their check */
    for (i = 0; i < 15; i++) { int d = (int)(f >> i & 1u); if (i < 6) qset(8, i, d); else if (i < 8) qset(8, i + 1, d); else if (i == 8) qset(7, 8, d); else qset(14 - i, 8, d); if (i < 8) qset(z - 1 - i, 8, d); else qset(8, z - 15 + i, d); }
    qset(8, z - 8, 1);
    for (b = 0, up = 1, x = z - 1; x > 0; x -= 2, up = !up) {
        if (x == 6) x--;
        for (k = 0; k < 2 * z; k++) {
            int u = x - (k & 1), d = 0, q = b >> 3; y = up ? z - 1 - k / 2 : k / 2;
            if (qf[y][u >> 5] >> (u & 31) & 1u) continue;
            if (q < (nd + ne) * nb) { q = q < D ? q / nb + q % nb * nd : D + (q - D) / nb + (q - D) % nb * ne; d = cw_[q] >> (7 - (b & 7)) & 1; }      /* the blocks take turns */
            b++; if (!((y / 2 + u / 3) & 1)) d ^= 1;
            if (d) qm[y][u >> 5] |= 1u << (u & 31);
        }
    }
    return z;
}
/* ---- sixteen places ---- */
static uint8_t slot_[17][EM_SLOTMAX] EM_POOL, slen[17]; static uint32_t sl_new, sl_ms; static int sl_store, sl_at = -1, sl_other, sl_go, sl_down, sl_used, sl_want = -1, mc_at;
static int sl_auto; static uint32_t sl_told;         /* the place is one that was free when the song came: what is written goes there by itself; when it was last said that it is kept */
static int empty_(void) { int i; for (i = 0; i < 16; i++) if (!slen[i]) return i; return -1; }
static int sl_at_(void) { return sl_at; }
static int sl_said(void) { return sl_told && now - sl_told < 1200u; }
static int swaps_(void) { int k, m = 0; for (k = 0; k < NCH; k++) m |= eng_swapped(k) >= 0 || lay_lev[k] != 80; return m; }
static int changed_(void) { int k, m = tmp_ || key_ || sw_ || swaps_(); for (k = 0; k < NHAND; k++) m |= eng_hand[k] != (k == H_TIME ? 0 : 50); return m; }      /* is the song other than composed */
#define RESETS (dial == song.number && song.ok && !composing && (changed_() || roll_.n))      /* REC would undo all that: it has to be held */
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
            if (!composing && eng_muted()) {         /* between the part and the key: something is off */
                int m = (W + wide(&SMALL, SECN[song.sec[sec_now()].type & 7]) - wide(&SMALL, s)) / 2, n = 0, w; Pen z = p; z.neg = 1;
                for (i = 0; i <= NCH; i++) n += (int)(eng_muted() >> i & 1u);
                d = num(s, (uint32_t)n, 1); cat(d, n == 1 ? " TRACK OFF" : " TRACKS OFF"); w = wide(&SMALL, s); fill(m - w / 2 - 3, 25, w + 6, 13, ink[1][15]); text(&SMALL, s, m, 27, 1, &z);
            }
        }
        fill(8, 40, W - 16, 1, ink[8 < p.edge][15]);
        { static const char *const F[4][4] = {{"KNOB 1 TRACK", "2 SOUND", "3 LEVEL", "KEYS PLAY"}, {"SEL GENRE", "LFO FAVORITES", "EDIT TEMPO KEY", 0}, {"SEQ ROLL PARTS", "ENV SWAP", "SAVE SLOTS", 0}, {"GLOBAL NEXT MIDI STEMS", "ARP", "FX TRACKS", 0}};
          int k, n, sum, x, gap; for (k = 0; k < 4; k++) { for (n = sum = 0; n < 4 && F[k][n]; n++) sum += wide(&SMALL, F[k][n]); gap = (W - 16 - sum) / (n - 1); for (x = 8, i = 0; i < n; i++) { text(&SMALL, F[k][i], i == n - 1 ? W - 8 : x, 43 + 12 * k + (k > 0), i == n - 1 ? 2 : 0, &p); x += wide(&SMALL, F[k][i]) + gap; } } }
        return;
    }
    p.edge = W; p.neg = 1; fill(0, 0, W, TOP, ink[1][15]);
    if (page == EDITP) {
        text(&SMALL, "THE SONG", 8, 6, 0, &p); text(&SMALL, tmp_ || key_ || sw_ ? "HOLD EDIT RESETS" : "AS COMPOSED", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); num(s, (uint32_t)eng_bpm(), 1); text(&BIG, s, 8, 44, 0, &p); text(&SMALL, "TEMPO", 8, 71, 0, &p);
        text(&SMALL, "KNOB 2", 96, 29, 0, &p); d = s; if (key_) { *d++ = key_ < 0 ? '-' : '+'; } num(d, (uint32_t)iabs_(key_), 1); text(&BIG, s, 96, 44, 0, &p); d = cat(cat(s, "KEY "), KEYN[(song.key + key_ + 12) % 12]); text(&SMALL, s, 96, 71, 0, &p);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); num(s, (uint32_t)(song.swing + sw_), 1); text(&BIG, s, W - 8, 44, 2, &p); text(&SMALL, "SWING", W - 8, 71, 2, &p);
        return;
    }
    if (page == SLOTP) {
        text(&SMALL, sl_other ? "ROOM IS TAKEN BY ANOTHER FIRMWARE" : "16 SLOTS", 8, 5, 0, &p); if (!sl_other) text(&SMALL, sl_down || sl_store == 1 ? "WHITE KEYS STORE" : sl_store ? "WHITE KEYS ERASE" : "WHITE KEYS LOAD", W - 8, 5, 2, &p);
        for (i = 0; i < 16; i++) {
            int x = 4 + (i & 7) * 29, y = 20 + (i >> 3) * 28; Pen z = p;
            if (slen[i]) { fill(x, y, 28, 26, ink[1][i == sl_at ? 0 : 5]); z.neg = 0; } else { fill(x, y, 28, 1, ink[1][i == sl_at ? 0 : 9]); if (i == sl_at) { fill(x, y + 25, 28, 1, ink[1][0]); fill(x, y, 1, 26, ink[1][0]); fill(x + 27, y, 1, 26, ink[1][0]); } }
            num(s, (uint32_t)i + 1, 1); text(&SMALL, s, x + 14, y + 8, 1, &z);
        }
        text(&SMALL, sl_other ? "PRESS SAVE: THE OLD CONTENT IS ERASED" : sl_said() ? "SAVED" : sl_down ? "PRESS A WHITE KEY" : sl_at < 0 ? "ALL FULL. KNOB 1: LOAD STORE ERASE" : "KNOB 1: LOAD STORE ERASE", 8, 80, 0, &p);
        return;
    }
    if (ROLLING) { draw_roll(); return; }
    if (page == SEQP) {
        int k = sec_now(), x, x1; static const char *const LN[6] = {"OFF", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "PART"};
        head("PARTS", 2, 1, &p); writes(&p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, SECN[song.sec[k].type & 7], 8, 44, 0, &p); text(&SMALL, "KNOB 2 LOOP", W - 8, 29, 2, &p); text(&BIG, LN[lp_], W - 8, 44, 2, &p);
        for (i = 0; i < song.nsec; i++) { x = bar_x(SEC_AT(&song.sec[i])); x1 = bar_x(SEC_AT(&song.sec[i]) + song.sec[i].bars); fill(x, 71, x1 - x - 2, 10, ink[1][i == k ? 0 : 9]); }
        return;
    }
    if (page == ARPP) {
        static const char *const AN[5] = {"OFF", "UP", "DOWN", "UP DOWN", "RANDOM"}, *const RN[6] = {"1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/32"};
        text(&SMALL, "HELD KEYS IN A ROW", 8, 6, 0, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, AN[arm], 8, 44, 0, &p); blocks(8, 71, 5, 12, 10, arm);
        text(&SMALL, "KNOB 2", 112, 29, 0, &p); text(&BIG, RN[arr], 112, 44, 0, &p); blocks(112, 71, 6, 10, 8, arr);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); num(s, (uint32_t)aro, 1); text(&BIG, s, W - 8, 44, 2, &p); text(&SMALL, "OCTAVES", W - 8, 71, 2, &p);
        return;
    }
    if (page == PLAYP) {
        text(&SMALL, arm ? "ARP ON TOP" : "PLAY ON TOP", 8, 6, 0, &p); d = cat(s, "OCT "); if (oct >= 0) *d++ = '+'; else { *d++ = '-'; } num(d, (uint32_t)iabs_(oct), 1); text(&SMALL, s, W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, GRP[grp], 8, 44, 0, &p); blocks(8, 71, 8, 7, 5, grp);
        text(&SMALL, "KNOB 2", 78, 29, 0, &p); text(&BIG, ins_name(grp, snd[grp]), 78, 44, 0, &p); blocks(78, 71, 16, 6, 4, snd[grp]);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); num(s, (uint32_t)lev, 1); text(&BIG, s, W - 8, 44, 2, &p); fill(192, 71, 40, 9, ink[1][9]); fill(192, 71, 40 * lev / 100, 9, ink[1][0]);
        return;
    }
    if (page == ENVP) {
        int in = eng_swapped(layer) >= 0 ? eng_swapped(layer) : eng_sounds(layer);
        text(&SMALL, "SWAP SOUNDS", 8, 6, 0, &p); text(&SMALL, swaps_() ? "HOLD ENV RESETS" : "AS COMPOSED", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, GRP[layer], 8, 44, 0, &p); blocks(8, 71, 7, 8, 6, layer);
        text(&SMALL, "KNOB 2", 78, 29, 0, &p); text(&BIG, ins_name(layer, in), 78, 44, 0, &p); blocks(78, 71, 16, 6, 4, in);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); num(s, (uint32_t)lay_lev[layer], 1); text(&BIG, s, W - 8, 44, 2, &p); fill(192, 71, 40, 9, ink[1][9]); fill(192, 71, 40 * lay_lev[layer] / 100, 9, ink[1][0]);
        return;
    }
    if (page == GLOP && sub == 1) {
        static const char *const SY[3] = {"OFF", "FOLLOW", "SEND"};
        head("MIDI", 4, 1, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, SY[eng_sync % 3], 8, 44, 0, &p); if (eng_sync == 1 && eng_clocked()) { d = cat(s, "CLOCK "); num(d, (uint32_t)eng_bpm(), 1); text(&SMALL, s, 8, 71, 0, &p); } else text(&SMALL, eng_sync == 1 ? "NO CLOCK YET" : "SYNC", 8, 71, 0, &p);
        text(&SMALL, "KNOB 2", 102, 29, 0, &p); text(&BIG, eng_notes ? "ON" : "OFF", 102, 44, 0, &p); text(&SMALL, "NOTES OUT USB", 102, 71, 0, &p);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); text(&BIG, eng_local ? "ON" : "OFF", W - 8, 44, 2, &p); text(&SMALL, "SOUND", W - 8, 71, 2, &p);
        return;
    }
    if (page == GLOP && sub == 2) {
        head("CHANNELS", 4, 2, &p); if (!eng_notes) text(&SMALL, "NOTES OUT OFF", W - 8, 6, 2, &p);
        text(&SMALL, "KNOB 1 TRACK", 8, 22, 0, &p); text(&SMALL, "KNOB 2 CHANNEL", W - 8, 22, 2, &p);
        for (i = 0; i < 9; i++) {
            int x = 8 + (i % 5) * 46, y = 35 + (i / 5) * 28; Pen z = p;
            if (i == mc_at) { fill(x - 3, y, 45, 27, ink[1][0]); z.neg = 0; } else fill(x - 3, y, 45, 1, ink[1][9]);
            text(&SMALL, i < NCH ? GRP[i] : "YOU", x, y + 2, 0, &z); if (eng_chan[i]) { num(s, eng_chan[i], 1); text(&BIG, s, x + 40, y + 12, 2, &z); } else text(&SMALL, "OFF", x + 40, y + 15, 2, &z);
        }
        return;
    }
    if (page == GLOP && sub == 3) {                  /* where the layers are to be had as files; the square is the address */
        static uint8_t c[LINKMAX]; int j, lost, n = link_(c, &lost), z = square(c, n), a = z == 25 ? 3 : 2, o = (90 - z * a) / 2;
        head("STEMS", 4, 3, &p); text(&SMALL, "UP TO 9 AND A MIDI FILE", 8, 21, 0, &p); text(&BIG, "OWIMAHN.DE", 8, 37, 0, &p); text(&BIG, "/SEED", 8, 55, 0, &p); text(&SMALL, lost ? "ROLL IS TOO FULL TO SCAN" : z == 41 ? "SCAN SONG + FX + ROLL" : c[0] >> 3 ? "SCAN SONG + FX" : "SCAN THIS NUMBER", 8, 78, 0, &p);
        fill(W - 92, 2, 90, 90, ink[0][0]); for (j = 0; j < z; j++) for (i = 0; i < z; i++) if (qm[j][i >> 5] >> (i & 31) & 1u) fill(W - 92 + o + i * a, 2 + o + j * a, a, a, ink[1][15]);
        return;
    }
    if (page == GLOP) {
        static const char *const ST_[3] = {"ANY", "GENRE", "KIND"};
        head("AFTER THE SONG", 4, 0, &p);
        text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&BIG, rep ? "ON" : "OFF", 8, 44, 0, &p); text(&SMALL, "REPEAT SONG", 8, 71, 0, &p);
        text(&SMALL, "KNOB 2", 96, 29, 0, &p); text(&BIG, nxt ? "ON" : "OFF", 96, 44, 0, &p); text(&SMALL, "AUTO NEXT", 96, 71, 0, &p);
        text(&SMALL, "KNOB 3", W - 8, 29, 2, &p); text(&BIG, ST_[stay], W - 8, 44, 2, &p); text(&SMALL, stay ? "STAY IN" : "STAY OFF", W - 8, 71, 2, &p);
        return;
    }
    if (page == LFOP) {                              /* the lists, the newest on top; the one that is turned to becomes the big number */
        int l = lfo_pg - 1, n = nl[l], top = iclamp(sel[l] - 2, 0, imax(0, n - 5));
        d = cat(s, l ? "FAVORITES " : "HISTORY "); if (n) { d = num(d, (uint32_t)(sel[l] + 1), 1); *d++ = '/'; num(d, (uint32_t)n, 1); }
        head(s, 2, !l, &p); text(&SMALL, "KNOB 1", W - 8, 6, 2, &p);
        if (!n) { text(&SMALL, l ? "NO FAVORITES YET" : "NOTHING COMPOSED YET", 120, 36, 1, &p); if (l) text(&SMALL, "SAVE ADDS THE BIG NUMBER", 120, 52, 1, &p); return; }
        for (i = 0; i < 5 && top + i < n; i++) {
            uint32_t v = list_[l][n - 1 - top - i]; int y = 19 + 15 * i; Pen z = p;
            if (v == dial) { fill(4, y, W - 8, 15, ink[1][0]); z.neg = 0; }
            d = num(s, v / 1000000u, 3); *d++ = ' '; d = num(d, v / 1000u % 1000u, 3); *d++ = ' '; num(d, v % 1000u, 3);
            text(&SMALL, s, 8, y + 3, 0, &z); text(&SMALL, style_name(cp_style(v)), 82, y + 3, 0, &z); if (find_(1, v) >= 0) text(&SMALL, "*", W - 8, y + 4, 2, &z);
        }
        return;
    }
    if (page == SELP) {
        text(&SMALL, "GENRES", 8, 6, 0, &p);
        i = cp_style(dial); text(&SMALL, "KNOB 1", 8, 29, 0, &p); text(&SMALL, GENRE[i >> 3], 52, 29, 0, &p); blocks(150, 29, 8, 10, 8, i >> 3); text(&SMALL, "KNOB 2", 8, 49, 0, &p); text(&BIG, style_name(i), 52, 46, 0, &p); blocks(52, 65, 8, 22, 19, i & 7); text(&SMALL, "KNOB 3", 8, 79, 0, &p); text(&SMALL, "RANDOM NUMBER", 52, 79, 0, &p);
        return;
    }
    if (sub) {
        static const char *const HN[6] = {"ECHO", "HALL", "HALL SIZE", "ECHO TIME", "REPEATS", "PUMP"}, *const TM[7] = {"SONG", "1/16", "1/8 T", "1/8", "1/4 T", "1/8 .", "1/4"}; int k, mine = 0;
        for (k = 0; k < NHAND; k++) mine |= eng_hand[k] != (k == H_TIME ? 0 : 50);
        head(sub == 1 ? "ECHO AND HALL" : "ECHO AND PUMP", 3, sub, &p); text(&SMALL, mine ? "YOURS" : "AS COMPOSED", W - 8, 6, 2, &p);
        for (i = 0; i < 3; i++) {
            int x = i == 0 ? 8 : i == 1 ? 88 : 168, v = eng_hand[k = (sub - 1) * 3 + i]; d = cat(s, "KNOB "); num(d, (uint32_t)i + 1, 1);
            text(&SMALL, s, x, 25, 0, &p); if (k == H_TIME) cat(s, TM[v % 7]); else num(s, (uint32_t)eng_hand_pct(k, v), 1); text(&BIG, s, x, 38, 0, &p); text(&SMALL, HN[k], x, 58, 0, &p);
            if (k == H_TIME) blocks(x, 73, 7, 9, 7, v); else { fill(x, 73, 64, 9, ink[1][9]); fill(x, 73, 64 * eng_hand_pct(k, v) / (k > H_TIME ? 100 : 200), 9, ink[1][0]); fill(x + 64 * eng_hand_pct(k, 50) / (k > H_TIME ? 100 : 200), 71, 1, 13, ink[1][0]); }      /* the line: the song's own */
        }
        return;
    }
    head("TRACKS", 3, 0, &p); text(&SMALL, "KNOB 1 TRACK 2 ON 3 LEVEL", W - 8, 6, 2, &p);
    for (i = 0; i < 16; i++) {                       /* as the white keys lie: a track stays on or off, an effect lasts as long as its key is held */
        int x = 4 + (i & 7) * 29, y = 20 + (i >> 3) * 37, tr = i <= NCH, on = tr ? !(eng_muted() >> i & 1u) : (int)(eng_fx_on() >> XK[i - NCH - 1] & 1u); Pen z = p;
        if (on) { fill(x, y, 28, 35, ink[1][0]); z.neg = 0; } else fill(x, y, 28, tr ? 35 : 1, ink[1][tr ? 12 : 9]);
        text(&SMALL, XN[i], x + 14, y + (tr ? 6 : 12), 1, &z); if (tr) { if (on) num(s, (uint32_t)(i < NCH ? lay_lev[i] : lev), 1); else cat(s, "OFF"); text(&SMALL, s, x + 14, y + 19, 1, &z); if (i == fx_tr) fill(x + 3, y + 31, 22, 2, ink[1][on ? 15 : 0]); }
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
    text(&SMALL, playing ? "PLAY STOP" : "PLAY START", 8, 227, 0, &p);
    if (!SEQING && (rec_dn || (rec_say && now - rec_say < 1500u)) && RESETS) { Pen z = p; int w = wide(&SMALL, "HOLD REC RESETS"); fill(W - 10 - w, 225, w + 4, 13, ink[1][15]); z.neg = 1; text(&SMALL, "HOLD REC RESETS", W - 8, 227, 2, &z); return; }
    { Pen z = p; const char *t = SEQING ? "REC WRITE" : RESETS ? "REC RESET" : "REC COMPOSE"; int w = wide(&SMALL, t); if (dial != song.number && !SEQING) { fill(W - 10 - w, 225, w + 4, 13, ink[1][15]); z.neg = 1; } text(&SMALL, t, W - 8, 227, 2, &z); }
    { Pen z = p; int f = find_(1, dial) >= 0 && !SEQING && page != SLOTP, w = wide(&SMALL, "FAVORITE"); if (f) { fill(114 - w / 2, 225, w + 4, 13, ink[1][15]); z.neg = 1; } text(&SMALL, SEQING ? "SAVE STORE" : page == SLOTP ? "SAVE CLOSE" : f ? "FAVORITE" : nl[1] >= NFAV ? "LIST FULL" : "SAVE FAVORITE", 116, 227, 1, &z); }
}

/* ---- the panel ---- */
static int sec_seen = -1, fast; static uint32_t seen_dial = 0xFFFFFFFFu;
static void tune(void) { eng_tune(song.bpm + tmp_, key_, song.swing + sw_); }
static void hands0(void) { int k; for (k = 0; k < NHAND; k++) eng_hand[k] = k == H_TIME ? 0 : 50; }
static void cast_(void) { hands0(); ch_new = 0; tmp_ = key_ = sw_ = lp_ = 0; eng_tune(0, 0, -1); eng_loop(0, 0); int k; for (k = 0; k < NCH; k++) { eng_swap(k, -1); eng_layer(k, lay_lev[k] = 80); } for (k = 0; k < C_FX; k++) snd[k] = song.inst[0][k]; }      /* the song's own instruments lie ready under KNOB 1 */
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
static void stash_(uint32_t to);
void em_set_number(uint32_t n) { int i; if (!composing) stash_(n % 1000000000u); dial = n % 1000000000u; for (i = 8, n = dial; i >= 0; i--, n /= 10u) roll[i] = (f32)(int32_t)(n % 10u); compose(dial); }
uint32_t em_number(void) { return song.ok ? song.number : 0xFFFFFFFFu; }
int em_playing(void) { return eng_playing(); }
int em_composing(void) { return composing || want_rec; }
static int goal; static uint32_t goal_ms;
static void fx_off(void) { int k; for (k = 0; k < 27; k++) if (how[k] > 1) { eng_fx(how[k] - 2, 0); how[k] = 0; } }
static const uint8_t WHITE[27] = {0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 7, 7, 8, 8, 9, 9, 10, 11, 11, 12, 12, 13, 14, 14, 15};
static int black(int k) { static const uint32_t B = 1u << 1 | 1u << 3 | 1u << 5 | 1u << 8 | 1u << 10 | 1u << 13 | 1u << 15 | 1u << 17 | 1u << 20 | 1u << 22 | 1u << 25; return (int)(B >> k & 1u); }
static int punch(int k) { return !black(k) && WHITE[k] > NCH ? XK[WHITE[k] - NCH - 1] : -1; }      /* the effect a key is on the page FX */
static int degree(int w, int blk, int o)              /* the white keys are the song's own scale from its tonic on, a black one lies a semitone over the white one before it */
{
    static const uint8_t SC[7][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}};
    static const uint8_t LO[NCH] = {28, 0, 0, 29, 53, 60, 60, 53}; int n, tonic = song.key + key_ + (song.ok ? song.sec[sec_now()].up : 0);
    if (grp == C_SNARE) return iclamp(60 + w - 7 + 12 * o, 36, 84);
    if (grp == C_TOPS) return w < 5 ? w : 8 + (w - 5) % 8;               /* closed, open, ride, shaker, tambourine; eight drums */
    n = LO[grp] + (int)imod(tonic - LO[grp], 12) + SC[song.mode % 7][w % 7] + 12 * (w / 7) + blk + 12 * o;
    return iclamp(n, 20, 108);
}
static int key_note(int k) { return degree(WHITE[k], black(k), oct); }
static int rkey(int k) { return iclamp(WHITE[k] + 7 * ((grp == C_TOPS || grp == C_SNARE ? 0 : oct) + 2), 0, 43) | black(k) << 6; }
int em_roll_note(int key, int *ch, int *in) { *ch = grp; *in = snd[grp]; return grp == C_TOPS || grp == C_SNARE ? degree(imax(0, (key & 63) - 14), 0, 0) : degree(key & 63, key >> 6, -2); }
EM_SLOW static void pack8(uint8_t **p, int v) { *(*p)++ = (uint8_t)v; }
EM_SLOW static void slot_save(int i)
{
    uint8_t *q = slot_[i], *p = q; int k;
    if (composing || want_rec || !song.ok) return;
    slen[i] = 0; pack8(&p, 1); for (k = 0; k < 32; k += 8) pack8(&p, (int)(song.number >> k));
    pack8(&p, tmp_); pack8(&p, key_); pack8(&p, sw_); for (k = 0; k < NCH; k++) { pack8(&p, eng_swapped(k)); pack8(&p, lay_lev[k]); pack8(&p, snd[k] | (int)(eng_muted() >> k & 1u) << 7); }
    pack8(&p, grp | (int)(eng_muted() >> NCH & 1u) << 7); pack8(&p, lev); pack8(&p, oct); pack8(&p, arm); pack8(&p, arr); pack8(&p, aro); for (k = 0; k < NHAND; k++) pack8(&p, eng_hand[k]);
    pack8(&p, roll_.bars); for (k = 0; k < roll_.n; k++) { pack8(&p, roll_.v[k][0]); pack8(&p, roll_.v[k][1]); pack8(&p, roll_.v[k][2]); }
    slen[i] = (uint8_t)(p - q); sl_auto = 0; sl_at = i; sl_new |= 1u << i; version_++; ro_new = ch_new = 0; sl_told = now | 1u; dirty |= 4;
}
EM_SLOW static void slot_erase(int i)
{
    if (!slen[i]) return;
    slen[i] = 0; sl_new |= 1u << i; version_++; dirty |= 4;
    if (sl_at < 0 || sl_at == i) { sl_at = i; sl_auto = 1; ro_new = 0; }       /* free again: what is written next goes there */
}
static void slot_keep(void) { if (roll_.n) { slot_save(sl_at); sl_auto = 1; } else { slot_erase(sl_at); ro_new = 0; ch_new |= changed_(); } }     /* by itself: no notes any more, no slot */
#define SLHEAD 45
static uint32_t slot_num(int i) { const uint8_t *q = slot_[i]; return (uint32_t)q[1] | (uint32_t)q[2] << 8 | (uint32_t)q[3] << 16 | (uint32_t)q[4] << 24; }
EM_SLOW static void slot_turn(int i)                 /* its song is there: all that was turned */
{
    const uint8_t *p = slot_[i] + 5; int k; uint32_t off = 0;
    if (slen[i] < SLHEAD) return;
    tmp_ = iclamp(song.bpm + (int8_t)p[0], 60, 200) - song.bpm; key_ = iclamp((int8_t)p[1], -7, 7); sw_ = iclamp(song.swing + (int8_t)p[2], 0, 40) - song.swing; p += 3;
    if (tmp_ || key_ || sw_) tune(); else eng_tune(0, 0, -1);
    for (k = 0; k < NCH; k++, p += 3) { eng_swap(k, p[0] < 16 ? p[0] : -1); eng_layer(k, lay_lev[k] = imin(p[1], 100)); snd[k] = p[2] & 15; off |= (uint32_t)(p[2] >> 7) << k; }
    eng_mute(off | (uint32_t)(p[0] >> 7) << NCH); grp = p[0] & 7; lev = imin(p[1], 100); eng_live_level(lev); oct = iclamp((int8_t)p[2], -2, 2); arm = imin(p[3], 4); arr = imin(p[4], 5); aro = iclamp(p[5], 1, 3); eng_arp(arm, arr, aro); p += 6;
    for (k = 0; k < NHAND; k++) eng_hand[k] = (uint8_t)imin(p[k], k == H_TIME ? 6 : 100);
    p += NHAND; roll0(); roll_.bars = (uint8_t)imin(*p++, 4); for (k = 0; k < NROLL && p + 3 <= slot_[i] + slen[i]; k++, p += 3) { roll_.v[k][0] = p[0]; roll_.v[k][1] = p[1]; roll_.v[k][2] = p[2]; if ((RV(p) >> 6 & 63u) > 43) roll_.v[k][1] &= 0xF0; } roll_.n = (uint8_t)k;
    rs = rview = 0; if (roll_.n) rk = (int)(RV(roll_.v[0]) >> 6 & 127u); sl_at = i; sl_auto = ro_new = ch_new = 0; dirty = 7;
}
/* another song comes: what was written or turned and is not kept yet goes to its slot, or to a free one if its own was loaded, so that what was
 * there stays. The same song once more is what REC held is for: only notes are kept then */
static void stash_(uint32_t to)
{
    int i; if (ro_new && sl_auto && !roll_.n) { slot_erase(sl_at); ch_new |= changed_(); }
    i = sl_auto ? sl_at : empty_(); if (i >= 0 && ((ro_new && roll_.n) || (ch_new && to != song.number && changed_()))) slot_save(i);
}
EM_SLOW static void slot_load(int i)
{
    if (!slen[i] || composing || want_rec) return;
    dial = slot_num(i) % 1000000000u;
    if (song.ok && dial == song.number) { if (sl_at != i) stash_(0xFFFFFFFFu); slot_turn(i); return; }
    sl_want = i; want_rec = 1; resume = eng_playing(); fast = 1; eng_play(0);
}
const uint8_t *em_slot(int i, int *n) { *n = slen[i]; return slot_[i]; }
EM_SLOW void em_slot_put(int i, const uint8_t *p, int n)
{
    int k; if (i >= 0 && i < 16 && !n) { slen[i] = 0; version_++; return; }      /* (erased) */
    if (i < 0 || i > 16 || n < 1 || n > EM_SLOTMAX || p[0] != 1 || (i < 16 ? n < SLHEAD : n < 13)) return;
    for (k = 0; k < n; k++) slot_[i][k] = p[k];
    slen[i] = (uint8_t)n; version_++;
    if (i == 16) { eng_sync = p[1] % 3; eng_notes = p[2] & 1; eng_local = p[3] & 1; for (k = 0; k <= NCH; k++) eng_chan[k] = (uint8_t)imin(p[4 + k], 16); }
}
int em_slot_take(void) { int i; if (sl_other || (sl_new >> 16 && now - sl_ms < 1500u && !(sl_new & 0xFFFFu))) return -1; for (i = 0; i < 17; i++) if (sl_new >> i & 1u) { sl_new &= ~(1u << i); return i; } return -1; }
void em_slots_other(int yes) { sl_other = yes; }
int em_slots_go(void) { int g = sl_go; sl_go = 0; return g; }
static void setup_(void) { uint8_t *p = slot_[16]; int k; p[0] = 1; p[1] = eng_sync; p[2] = eng_notes; p[3] = eng_local; for (k = 0; k <= NCH; k++) p[4 + k] = eng_chan[k]; slen[16] = 13; sl_new |= 1u << 16; sl_ms = now; version_++; }
void em_midi(uint32_t pkt, uint32_t t)
{
    int go = eng_midi_in(pkt, t);
    if (go == 1) { in_end(); if (composing || want_rec) resume = 1; else if (song.ok) eng_play(1); dirty |= 2; } else if (go == 2) { resume = 0; if (eng_playing()) eng_play(0); dirty |= 2; }
}
void em_key(int k, int down, int vel)
{ if (down) in_end();
    if (k < 0 || k > 26) return;
    if (how[k]) { if (how[k] == 1) eng_live(k, 0, 0, 0, 0, 0); else eng_fx(how[k] - 2, 0); how[k] = 0; held &= ~(1u << k); dirty |= 4; }
    if (!down) {
        if (held >> k & 1u) { held &= ~(1u << k); dirty |= 4; }
        if (rp_[k].on == 1 && !rp_[k].len) rp_[k].len = iclamp((int)((eng_tick() + 6u) / 12u) - rp_[k].step, 1, 16);
        if (rp_[k].on == 3) { int i, m = 0; rp_[k].on = 4; for (i = 0; i < 27; i++) m |= rp_[i].on == 3; if (!m) { if (SEQING && rrec && ARPING && ARPFITS && !eng_playing()) a_fill(); for (i = 0; i < 27; i++) if (rp_[i].on == 4) rp_[i].on = 0; } }
        if (rp_[k].on == 2) { int i, m = 0; rp_[k].on = 0; for (i = 0; i < 27; i++) m |= rp_[i].on == 2; if (!m && SEQING) { rs = (rs + rn) % RSTEPS; rview = rs / 32; dirty |= 4; } }      /* all keys up: on to the next step */
        return;
    }
    held |= 1u << k; dirty |= 4;
    if (page == FXP) { fx_used = 1; { int x = punch(k); if (x < 0) { held &= ~(1u << k); if (!black(k)) { fx_tr = WHITE[k]; eng_mute(eng_muted() ^ 1u << fx_tr); } return; } how[k] = (uint8_t)(2 + x); eng_fx(x, 1); return; } }
    if (page == HOME) page = PLAYP;
    if (page == SLOTP || sl_down) {                  /* the white keys are the places */
        if (page != SLOTP) go_(SLOTP); sl_used = 1; if (black(k)) { held &= ~(1u << k); return; }
        if (sl_other) return;
        if (sl_down || sl_store == 1) { slot_save(WHITE[k]); sl_store = 0; } else if (sl_store) { slot_erase(WHITE[k]); if (sl_at == WHITE[k]) ch_new = 0; sl_store = 0; } else slot_load(WHITE[k]);      /* once: after it the keys load again */
        return;
    }
    if (SEQING) {
        rk = rkey(k); dirty |= 4;
        if (rrec) {
            if (ARPING) { ak[k] = (uint8_t)rk; av[k] = (uint8_t)iclamp(vel, 1, 127); if (!eng_playing() && ARPFITS) rp_[k].on = 3; a_live(); }
            else if (eng_playing()) { rp_[k].step = (int)((eng_tick() + 6u) / 12u); rp_[k].key = rk; rp_[k].vel = vel; rp_[k].len = 0; rp_[k].on = 1; rs = rp_[k].step % RSTEPS; }
            else { r_put(rs, rk, rn, vel); rp_[k].on = 2; }
        }
    }
    if (eng_muted() >> NCH & 1u) eng_mute(eng_muted() & ~(1u << NCH));      /* who plays is heard */
    how[k] = 1; eng_live(k, 1, grp, snd[grp], key_note(k), iclamp(vel, 1, 127));
}
uint32_t em_key_leds(void)                           /* what is held; else where the tonic lies, or the tracks that are on */
{
    uint32_t m = held; int k;
    if (!held && page != FXP && page != HOME && page != SLOTP && !sl_down && grp != C_SNARE && grp != C_TOPS) for (k = 0; k < 27; k++) if (!black(k) && WHITE[k] % 7 == 0) m |= 1u << k;
    if (page == SLOTP || sl_down) { for (k = 0; k < 27; k++) if (!black(k) && slen[WHITE[k]]) m |= 1u << k; return m; }
    if (page == FXP) for (k = 0; k < 27; k++) if (!black(k) && WHITE[k] <= NCH && !(eng_muted() >> WHITE[k] & 1u)) m |= 1u << k;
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
static void sounded(void) { if (roll_.n) { ro_new = 1; ro_ms = now; } dirty |= 6; }     /* the loop has another sound: that is kept as well */
EM_SLOW static void top_knob(int e, int d)
{
    hold_b = -1;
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
        tune(); ch_new = 1; dirty |= 2; return;
    }
    if (page == SLOTP) { if (e == E_K1) sl_store = iclamp(sl_store + (d > 0 ? 1 : -1), 0, 2); return; }
    if (ROLLING) {
        int i;
        if (e == E_K1) { rs = (int)imod(rs + d, RSTEPS); i = r_find(rs, rk); if (i < 0) for (i = roll_.n - 1; i >= 0 && (int)(RV(roll_.v[i]) & 63u) != rs; i--) ; if (i >= 0) { uint32_t v = RV(roll_.v[i]); rk = (int)(v >> 6 & 127u); rn = (int)(v >> 13 & 15u) + 1; } }      /* where a note is, it is taken up */
        else if (e == E_K2) { int o = grp == C_SNARE || grp == C_TOPS ? 0 : 1, q = r_find(rs, rk), z = rk; do { if (d > 0) z = z & 64 || !o ? (z & 63) + 1 : z | 64; else z = z & 64 ? z & 63 : o ? (z - 1) | 64 : z - 1; d += d > 0 ? -1 : 1; if ((z & 63) > 43 || z < 0) return; } while (d);
            if (q >= 0 && r_find(rs, z) < 0) { int vel = (int)(RV(roll_.v[q]) >> 17 & 127u); r_del(q); r_put(rs, z, rn, vel); } rk = z; }
        else { i = r_find(rs, rk); if (i < 0) { if (d > 0) r_put(rs, rk, rn, 100); } else { int vel = (int)(RV(roll_.v[i]) >> 17 & 127u), l = rn + (d > 0 ? 1 : -1); if (l < 1) r_del(i); else r_put(rs, rk, rn = imin(l, 16), vel); } }
        rview = rs / 32; return;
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
    if (page == GLOP && sub) {
        if (sub == 1) { if (e == E_K1) { eng_sync = (uint8_t)iclamp(eng_sync + (d > 0 ? 1 : -1), 0, 2); } else if (e == E_K2) { eng_notes = d > 0; if (!eng_notes) eng_midi_quiet(); } else eng_local = d > 0; setup_(); }
        else if (sub == 2) { if (e == E_K1) mc_at = (int)imod(mc_at + (d > 0 ? 1 : -1), 9); else if (e == E_K2) { eng_midi_quiet(); eng_chan[mc_at] = (uint8_t)iclamp(eng_chan[mc_at] + d, 0, 16); setup_(); } }
        return;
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
        if (e != E_K1) { ch_new = 1; dirty |= 2; } return;
    }
    if (page == FXP) {
        int k = (sub - 1) * 3 + e - E_K1; fx_used |= fx_down;
        if (!sub) {                                  /* the tracks: which, on or off, how loud */
            if (e == E_K1) fx_tr = (int)imod(fx_tr + (d > 0 ? 1 : -1), NCH + 1);
            else if (e == E_K2) eng_mute(d > 0 ? eng_muted() & ~(1u << fx_tr) : eng_muted() | 1u << fx_tr);
            else if (fx_tr == NCH) { lev = iclamp(lev + d * 2, 0, 100); eng_live_level(lev); }
            else { lay_lev[fx_tr] = iclamp(lay_lev[fx_tr] + d * 2, 0, 100); eng_layer(fx_tr, lay_lev[fx_tr]); ch_new = 1; dirty |= 2; }
            return;
        }
        ch_new = 1; dirty |= 2;
        eng_hand[k] = (uint8_t)(k == H_TIME ? iclamp(eng_hand[k] + (d > 0 ? 1 : -1), 0, 6) : iclamp(eng_hand[k] + d, 0, 100)); return;
    }
    page = PLAYP;
    if (e == E_K1) grp = (int)imod(grp + d, 8);
    else if (e == E_K2) snd[grp] = (int)imod(snd[grp] + d, 16);
    else { lev = iclamp(lev + d * 2, 0, 100); eng_live_level(lev); }
    sounded();
}
static void go_s(void) { dirty |= 7; rview = rs / 32; }
static void go_(int to)                              /* to another page: its first sheet */
{
    if (page != to) { fx_off(); back = page; }
    rrec = rrec_dn = 0; sl_store = 0; page = to; sub = 0; dirty |= 7;
}
static void rec_go(void) { sl_want = -1; want_rec = 1; resume = eng_playing(); eng_play(0); stop_ms = 0; dirty |= 2; }
EM_SLOW static void page0(void)                      /* EDIT or ENV held while its page is open: only that is as it was composed */
{
    int k;
    if (page == EDITP) { tmp_ = key_ = sw_ = 0; eng_tune(0, 0, -1); } else for (k = 0; k < NCH; k++) { eng_swap(k, -1); eng_layer(k, lay_lev[k] = 80); }
    ch_new = 1; dirty |= 7;
}
EM_SLOW void em_button(int b, int down)
{
    if (down) { in_end(); if (b != hold_b) hold_b = -1; }
    if (b == B_FX_) {                                /* tapped: the page stays until the next tap; held while keys are played: only so long */
        if (down) { fx_down = page == FXP ? 2 : 1; if (fx_down == 1) { go_(FXP); } fx_used = 0; fx_ms = now; }
        else if (fx_down) { if (fx_used || now - fx_ms > 400u) { fx_off(); if (fx_down == 1) go_(back); } else if (fx_down == 2) { fx_off(); if (++sub > 2) go_(HOME); } fx_down = 0; }
        dirty |= 4; return;
    }
    if (b == B_SAVE_) {                              /* tapped: a favorite; held: the places */
        if (down) { if (page == SLOTP && sl_other) { sl_go = 1; sl_other = 0; dirty |= 4; return; } sl_down = 1; sl_used = 0; sl_ms = now; }
        else if (sl_down) { sl_down = 0; dirty |= 4; if (!sl_used && page == SLOTP) go_(HOME); else if (!sl_used && SEQING) { if (sl_at >= 0) slot_save(sl_at); else { go_(SLOTP); sl_store = 1; } } else if (!sl_used) { int f = find_(1, dial) >= 0; if (f || nl[1] < NFAV) note_((f ? 2u : 1u) << 30 | dial); sel[1] = iclamp(sel[1], 0, imax(0, nl[1] - 1)); dirty |= 6; } }
        return;
    }
    if (b == B_REC_ && SEQING) {                     /* tapped: the keys write, or not; held for a second where the notes are seen: an empty roll */
        if (down) { rrec_dn = 1; rrec_ms = now; } else if (rrec_dn) { rrec_dn = 0; if (sub || now - rrec_ms < 600u) rrec = !rrec; }
        dirty |= 4; return;
    }
    if (b == B_REC_) {                               /* composes; the same song again, and all that was turned undone, only when it is held */
        rrec_dn = 0; if (!down) { if (rec_dn) rec_say = now | 1u; rec_dn = 0; dirty |= 2; return; }
        if (!composing && !want_rec) { if (RESETS) { rec_dn = 1; rec_ms = now; dirty |= 2; } else rec_go(); }
    }
    if (hold_b == b && !down) { hold_b = -1; if (page == EDITP || page == ENVP) go_(HOME); return; }
    if (!down) return;
    if ((b == B_EDIT_ && page == EDITP) || (b == B_ENV_ && page == ENVP)) { hold_b = b; hold_ms = now; return; }      /* its own page: HOME when it is let go */
    if (b == B_ENV_ || b == B_GLO_ || b == B_SEL_ || b == B_EDIT_ || b == B_SEQ_ || b == B_ARP_) { int to = b == B_ENV_ ? ENVP : b == B_GLO_ ? GLOP : b == B_SEL_ ? SELP : b == B_EDIT_ ? EDITP : b == B_SEQ_ ? SEQP : ARPP; if (page != to) go_(to); else if (++sub >= (to == GLOP ? 4 : to == SEQP ? 2 : 1)) go_(HOME); else go_s(); dirty |= 4; }
    if (b == B_LFO_) {                               /* favorites, history, HOME */
        int i; fx_off(); if (page == LFOP && lfo_pg == 1) { go_(HOME); return; } lfo_pg = page == LFOP ? 1 : 2; go_(LFOP); dirty |= 4;
        i = find_(lfo_pg - 1, dial); sel[lfo_pg - 1] = i >= 0 ? nl[lfo_pg - 1] - 1 - i : 0;
    }
    if (b == B_HOME_ && page != HOME) go_(HOME);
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
    if (ROLLING) { if (e == E_SELECT) { roll_.bars = (uint8_t)iclamp(roll_.bars + (d > 0 ? 1 : -1), 0, 4); rs %= RSTEPS; rview = rs / 32; } else { if (e == E_PRESET) grp = (int)imod(grp + d, 8); else snd[grp] = (int)imod(snd[grp] + d, 16); sounded(); } dirty |= 4; return; }
    d *= streak > 60 ? 37 : streak > 30 ? 11 : streak > 14 ? 3 : 1;
    v = dial / U[e] % 1000u; k = imod((int)v + d, 1000);
    dial = dial - v * U[e] + (uint32_t)k * U[e];
    hot = 2 - e; hot_ms = now; dirty |= 1;
}
static const uint8_t PB[] = {B_HOME_, B_HOME_, B_FX_, B_ENV_, B_LFO_, B_GLO_, B_SEL_, B_EDIT_, B_SEQ_, B_ARP_, B_SAVE_};      /* one light says which page it is; those of HOME, PLAYP .. */
uint32_t em_button_leds(void) { return in_ ? 0 : (eng_playing() ? 1u << B_PLAY_ : 0) | 1u << PB[page] | (find_(1, dial) >= 0 ? 1u << B_SAVE_ : 0) | (SEQING ? (rrec ? 1u << B_REC_ : 0) : composing || want_rec || dial != song.number ? (now / 260u & 1u || composing ? 1u << B_REC_ : 0) : 0); }
void em_rows(uint16_t *d, int y, int n) { const uint8_t *q = fb + y * W; int i; for (i = 0; i < n * W; i++) d[i] = ramp[q[i] & 31]; }
void *em_scratch(void) { return fb; }
void em_all_new(void) { dirty = 15; }
void em_init(void)
{
    sub = sl_store = sl_other = sl_go = sl_down = sl_used = mc_at = rs = rrec = rview = rrec_dn = 0; sl_new = 0; sl_auto = ro_new = 0; sl_told = 0; sl_at = sl_want = -1; rk = 21; rn = 1; roll0(); roll_.bars = 0; hands0(); eng_sync = eng_notes = 0; eng_local = 1; { int k; for (k = 0; k < 17; k++) slen[k] = 0; for (k = 0; k <= NCH; k++) eng_chan[k] = (uint8_t)(k + 1); for (k = 0; k < 27; k++) rp_[k].on = 0; }
    in_ = 0; eng_init(); composing = want_rec = resume = fast = 0; nl[0] = nl[1] = qn = sel[0] = sel[1] = rep = nxt = stay = 0; lfo_pg = 1; tmp_ = key_ = sw_ = lp_ = arm = 0; arr = 4; aro = 1; song.ok = 0; song.bars = 0; song.nsec = 0; song.nev = 0; song.bpm = 0; now = last_ms = 0; shown = sec_shown = -1; prog = 0; page = HOME; grp = C_LEAD; lev = 80; oct = 0; held = 0; layer = C_LEAD; { int k; for (k = 0; k < NCH; k++) lay_lev[k] = 80; } fx_down = 0; goal_ms = 0; fx_tr = ch_new = rec_dn = 0; rec_say = 0; hold_b = -1; { int k; for (k = 0; k < 27; k++) how[k] = 0; }
    em_set_number(909);
}
int em_frame(uint32_t ms, int *y0, int *y1)
{
    int t, s;
    now = ms; (void)last_ms; last_ms = ms;
    if (rec_dn && ms - rec_ms > 700u) { rec_dn = 0; if (!composing && !want_rec) rec_go(); }
    if (rec_say && ms - rec_say >= 1500u) { rec_say = 0; dirty |= 2; }
    if (hold_b >= 0 && ms - hold_ms > 700u) { hold_b = -1; if (page == EDITP || page == ENVP) page0(); }
    if (want_rec && eng_idle()) { want_rec = 0; stash_(dial); compose(dial); }
    if (composing) {
        for (t = 0; t < (fast ? 4 : 1) && (prog = cp_step()) < 100; t++) ;
        dirty = 7;
        if (prog >= 100) { composing = 0; fast = 0; cast_(); if (!(ro_new && roll_.n)) { roll0(); ro_new = 0; } rs = rview = 0; sl_at = empty_(); sl_auto = sl_at >= 0; 
#ifdef EM_EXPORT
        if (ln_want) link_turn();
#endif
        if (sl_want >= 0) { if (slot_num(sl_want) == song.number) slot_turn(sl_want); sl_want = -1; } if (!nl[0] || list_[0][nl[0] - 1] != song.number) note_(song.number); if (sel[0]) sel[0] = 0; if (resume) { eng_play(1); resume = 0; } }
    }
    if (eng_ended()) {                               /* again, or on to the next: the number that is dialled already, or one that is found */
        dirty |= 6;
        if (rep) eng_play(1); else if (nxt && !want_rec && !composing) { if (dial == song.number) dial = following(); want_rec = resume = fast = 1; }
    }
    if (dial != seen_dial) { seen_dial = dial; dirty |= page == LFOP || page == SELP || (page == GLOP && sub == 3) ? 7 : 3; }
    if (hot >= 0 && ms - hot_ms > 900u) { hot = -1; dirty |= 1; }
    t = (int)(eng_tick() * 2u / 192u); if ((page == HOME || page == SEQP) && song.ok && !composing && sec_now() != sec_seen) { sec_seen = sec_now(); dirty |= 4; } s = eng_playing(); if (t != shown || s != sec_shown) { shown = t; sec_shown = s; dirty |= 2; }
    if (page == ENVP && seen_in[layer] != eng_sounds(layer)) { seen_in[layer] = eng_sounds(layer); dirty |= 4; }
    if (ro_new && sl_auto && !rrec_dn && !composing && !want_rec && now - ro_ms > 2000u) slot_keep();
    if (sl_told && now - sl_told >= 1200u) { sl_told = 0; dirty |= 4; }
    if (sl_down && !sl_used && now - sl_ms > 400u) { sl_used = 1; if (page != SLOTP) go_(SLOTP); dirty |= 4; }
    if (rrec_dn && ROLLING && now - rrec_ms > 300u) { dirty |= 4; if (now - rrec_ms > 1000u) { roll0(); ro_new = sl_auto; ro_ms = now - 2001u; rrec_dn = 0; } }
    if (eng_sync == 1 && page == GLOP && sub == 1) { static int cl; int c = eng_clocked() ? eng_bpm() : 0; if (c != cl) { cl = c; dirty |= 4; } }
    a_live();
    {                                                /* played while it writes: into the roll once the place has gone by, or it would sound twice */
        int k; for (k = 0; k < 27; k++) if (rp_[k].on == 1 && rp_[k].len) { int g = (int)(eng_tick() / 12u); if (g > rp_[k].step || g + 32 < rp_[k].step || !eng_playing()) { r_put(rp_[k].step % RSTEPS, rp_[k].key, rp_[k].len, rp_[k].vel); rp_[k].on = 0; dirty |= 4; } }
    }
    if (ROLLING) { static int st; int g = eng_playing() ? (int)(eng_tick() / 12u) % RSTEPS : -1; if (g != st) { st = g; if (rrec && g >= 0) rview = g / 32; dirty |= 4; } }
    if (in_) { if (intro()) { *y0 = 0; *y1 = H; return 1; } if (in_) return 0; }
    dirty &= 7; if (!dirty) return 0;
    if (ROLLING && dirty & 4) dirty |= 1;
    *y0 = dirty & 4 ? 0 : dirty & 1 ? TOP : SPLIT; *y1 = dirty & 2 ? H : dirty & 1 ? SPLIT : TOP;
    t = dirty; dirty = 0;
    if (t & 4) draw_top();
    if (t & 1) draw_number();
    if (t & 2) draw_line();
    return 1;
}
