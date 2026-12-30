/* SEED in a browser: the same core as the firmware, as WebAssembly with a handful of calls */
#include "../../core/em.h"
#define E(n) __attribute__((used, visibility("default"), export_name(#n)))
void *memset(void *d, int c, unsigned long n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
static int32_t lr[512];
E(init) void init(void) { em_init(); }
E(audio) int32_t *audio(void) { em_render(lr, 256); return lr; }
E(intro) void intro(void) { em_intro(); }
E(frame) int frame(uint32_t ms) { int a, b; return em_frame(ms, &a, &b); }
static uint16_t px[240 * 240];
E(pic) const uint16_t *pic(void) { em_rows(px, 0, 240); return px; }
E(btn) void btn(int b, int d) { em_button(b, d); }
E(enc) void enc(int e, int n) { em_encoder(e, n); }
E(key) void key(int k, int d, int v) { em_key(k, d, v); }
E(ledk) uint32_t ledk(void) { return em_key_leds(); }
E(ledb) uint32_t ledb(void) { return em_button_leds(); }
E(num) uint32_t num(void) { return em_number(); }
E(setnum) void setnum(uint32_t n) { em_set_number(n); }
E(restore) void restore(uint32_t r) { em_restore(r); }
E(recs) int recs(void) { return em_recs(); }
E(rec) uint32_t rec(int i) { return em_rec(i); }
E(ver) uint32_t ver(void) { uint32_t r; while (em_take(&r)) ; return em_version(); }
static uint8_t sb_[256];
E(slotbuf) uint8_t *slotbuf(void) { return sb_; }
E(slotn) int slotn(int i) { int n, k; const uint8_t *q = em_slot(i, &n); for (k = 0; k < n; k++) sb_[k] = q[k]; return n; }
E(slotput) void slotput(int i, int n) { em_slot_put(i, sb_, n); }
E(busy) int busy(void) { return em_composing(); }
E(playing) int playing(void) { return em_playing(); }

/* ---- files: a layer alone (stem, then audio until playing says 0), and the notes as a MIDI file ---- */
#include "../../core/song.h"
void eng_stem(int ch); int eng_semi(void); f32 eng_warp(uint32_t t); void eng_cc(int ch, uint32_t t, int *cut, int *res);
#define NME 90000
typedef struct { uint32_t t; uint8_t o, s, a, b; } Me;       /* o: at one time the offs come first */
static Me me[NME]; static uint32_t nm; static uint8_t mf[1 << 20]; static uint32_t ml;
E(stem) void stem(int ch) { eng_stem(ch); }
E(open) uint32_t open_(void) { sb_[255] = 0; return em_open((const char *)sb_); }
E(stems) uint32_t stems(void) { uint32_t m = roll_.n && roll_.bars ? 1u << NCH : 0, i; for (i = 0; i < song.nev; i++) m |= 1u << (song.ev[i].ci & 7); return m; }
E(bars) int bars(void) { return song.bars; }
E(bpm) int bpm(void) { return eng_bpm(); }
E(crc) uint32_t crc(uint32_t c, const uint8_t *p, uint32_t n)
{
    static uint32_t T[256]; uint32_t i, k; if (!T[1]) for (i = 0; i < 256; i++) { uint32_t x = i; for (k = 0; k < 8; k++) x = x & 1 ? 0xEDB88320u ^ x >> 1 : x >> 1; T[i] = x; }
    c = ~c; while (n--) c = T[(c ^ *p++) & 255] ^ c >> 8; return ~c;
}
static int16_t out16[2 * 256 * 64];
E(pcm) const int16_t *pcm(void) { int k, i; for (k = 0; k < 64; k++) { em_render(lr, 256); for (i = 0; i < 512; i++) out16[k * 512 + i] = (int16_t)iclamp((lr[i] + 128) >> 8, -32768, 32767); } return out16; }
static void b1(int x) { if (ml < sizeof mf) mf[ml++] = (uint8_t)x; }
static void b4(uint32_t x) { b1((int)(x >> 24)); b1((int)(x >> 16)); b1((int)(x >> 8)); b1((int)x); }
static void vlq(uint32_t x) { int k = 21; while (k > 0 && !(x >> k)) k -= 7; for (; k > 0; k -= 7) b1((int)(x >> k & 127) | 128); b1((int)(x & 127)); }
static void str(int type, const char *s) { int n = 0; while (s[n]) n++; vlq(0); b1(255); b1(type); vlq((uint32_t)n); while (*s) b1(*s++); }
static void put(uint32_t t, int o, int s, int a, int b) { if (nm < NME) { Me *m = &me[nm++]; m->t = t; m->o = (uint8_t)o; m->s = (uint8_t)s; m->a = (uint8_t)a; m->b = (uint8_t)b; } }
static int after(const Me *a, const Me *b) { return a->t > b->t || (a->t == b->t && a->o > b->o); }
static uint32_t track_(void) { b4(0x4D54726Bu); b4(0); return ml; }
static void done_(uint32_t at) { uint32_t e = ml, n; vlq(0); b1(255); b1(47); b1(0); n = ml - at; (void)e; ml = at - 4; b4(n); ml = at + n; }
#define TK(t) ((uint32_t)(eng_warp(t) * 10.0f + 0.5f))       /* 480 a beat, the swing written out */
const char *insname(int c);
E(midi) const uint8_t *midi(void)
{
    static const char *const TN[NCH + 1] = {"KICK", "SNARE", "TOPS", "BASS", "CHORD", "LEAD", "PLUCK", "FX", "YOU"}, *const SN[8] = {"", "INTRO", "GROOVE", "BREAK", "BUILD", "DROP", "BRIDGE", "OUTRO"};
    static const uint8_t TOP_[5] = {42, 46, 51, 70, 54}, PC[8] = {63, 64, 60, 75, 56, 48, 45, 76}; int c, i, k, use = 0; uint32_t e, at, us = 60000000u / (uint32_t)eng_bpm(), t0;
    for (c = 0; c <= NCH; c++) use += (int)(stems() >> c & 1u);
    ml = 0; b4(0x4D546864u); b4(6); b1(0); b1(1); b1(0); b1(use + 1); b1(1); b1(0xE0);
    at = track_(); str(3, style_name(song.style)); vlq(0); b1(255); b1(81); b1(3); b1((int)(us >> 16)); b1((int)(us >> 8)); b1((int)us); vlq(0); b1(255); b1(88); b1(4); b1(4); b1(2); b1(24); b1(8);
    for (i = 0, t0 = 0; i < song.nsec; i++) { uint32_t t = (uint32_t)SEC_AT(&song.sec[i]) * TPBAR * 10u; const char *s = SN[song.sec[i].type & 7]; int n = 0; while (s[n]) n++; vlq(t - t0); t0 = t; b1(255); b1(6); vlq((uint32_t)n); while (*s) b1(*s++); }
    done_(at);
    for (c = 0; c <= NCH; c++) if (stems() >> c & 1u) {
        static int32_t last[128]; int mc = c <= C_TOPS ? 9 : c - C_BASS, pc = -1, pr = -1; char nm_[40], *d = nm_; const char *q;
        for (i = 0; i < 128; i++) last[i] = -1;
        nm = 0; for (q = TN[c]; *q; ) *d++ = *q++; if (c != C_FX) { *d++ = ' '; for (q = insname(c); *q; ) *d++ = *q++; } *d = 0;
        if (c == NCH) {                              /* the roll, again and again, in the key each part has */
            int ch, in, r = 0; em_roll_note(14, &ch, &in); if (ch <= C_TOPS) mc = 9; else mc = 6;
            for (r = 0; r < song.bars * 16; r++) for (i = 0; i < roll_.n; i++) {
                uint32_t v = RV(roll_.v[i]), a, b; int p;
                if ((int)(v & 63u) != r % (roll_.bars * 16)) continue;
                em_roll_at(r * 12); p = em_roll_note((int)(v >> 6 & 127u), &ch, &in); em_roll_at(-1);
                if (ch == C_KICK) p = 36; else if (ch == C_SNARE) p = in == 4 || in == 9 ? 37 : in == 0 || in == 7 || in == 10 || in == 13 ? 39 : 38; else if (ch == C_TOPS) p = p < 5 ? TOP_[p] : PC[(p - 8) & 7]; else if (ch == C_FX) p = 36 + in;
                a = TK((uint32_t)r * 12u); b = TK((uint32_t)r * 12u + (ch <= C_TOPS ? 6u : ((v >> 13 & 15u) + 1u) * 12u - 2u)); if (b <= a) b = a + 10;
                if (last[p] >= 0 && me[last[p]].t > a) me[last[p]].t = a;
                put(a, 2, 0x90 | mc, p, imax(1, (int)(v >> 17 & 127u))); last[p] = (int32_t)nm; put(b, 0, 0x80 | mc, p, 0);
            }
        }
        for (e = 0; e < song.nev; e++) {
            const Ev *v = &song.ev[e]; int in = v->ci >> 3, n[6], nn = 1, vel = v->vel & 127; uint32_t g = v->gate >= 200 ? (v->gate - 198u) * 48u : v->gate, a, b;
            if ((v->ci & 7) != c) continue;
            n[0] = v->note + eng_semi();
            if (c == C_KICK) n[0] = 36; else if (c == C_SNARE) n[0] = in == 4 || in == 9 ? 37 : in == 0 || in == 7 || in == 10 || in == 13 ? 39 : 38; else if (c == C_TOPS) n[0] = v->note < 5 ? TOP_[v->note] : PC[v->gate & 7]; else if (c == C_FX) n[0] = 36 + in;
            if (c == C_CHORD) { const int8_t *x = song.vox[v->note]; nn = iclamp(x[0], 1, 5); for (k = 0; k < nn; k++) n[k] = x[k + 1] + eng_semi(); }
            if (c <= C_TOPS) g = 6;
            a = TK(v->t); b = TK(v->t + g); if (b <= a) b = a + 10;
            for (k = 0; k < nn; k++) {
                int p = iclamp(n[k], 0, 127);
                if (last[p] >= 0 && me[last[p]].t > a) me[last[p]].t = a;
                put(a, 2, 0x90 | mc, p, imax(1, vel)); last[p] = (int32_t)nm; put(b, 0, 0x80 | mc, p, 0);
            }
        }
        if (c >= C_BASS && c <= C_PLUCK) for (e = 0; e < song.bars * (uint32_t)TPBAR; e += 12) { int x, y; eng_cc(c, e, &x, &y); if (x != pc) put(TK(e), 1, 0xB0 | mc, 74, x); if (y != pr) put(TK(e), 1, 0xB0 | mc, 71, y); pc = x; pr = y; }
        { uint32_t h, x, y; for (h = nm / 2; h > 0; h = h == 2 ? 1 : h * 5 / 11) for (x = h; x < nm; x++) { Me z = me[x]; for (y = x; y >= h && after(&me[y - h], &z); y -= h) me[y] = me[y - h]; me[y] = z; } }
        at = track_(); str(3, nm_); t0 = 0;
        for (e = 0; e < nm; e++) { vlq(me[e].t - t0); t0 = me[e].t; b1(me[e].s); b1(me[e].a); b1(me[e].b); }
        done_(at);
    }
    return ml < sizeof mf ? mf : 0;
}
E(midilen) uint32_t midilen(void) { return ml; }
/* */
E(insname) const char *insname(int c) { int ch, in; if (c == NCH) { em_roll_note(14, &ch, &in); return ins_name(ch, in); } return ins_name(c, eng_swapped(c) >= 0 ? eng_swapped(c) : song.inst[0][c]); }
