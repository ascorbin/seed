/* SEED on the FM-1 (fm1-base): the panel in, the sound, the lights and the picture out, the number into flash. */
#include "app.h"
#include "../core/em.h"
#ifndef PLAT_HOST
#include "hw/panel.h"
#endif

/* ---- the screen: the rows that changed go out in strips; the next picture is not begun before they are all gone ---- */
#define STRIP 20u
static uint16_t two[2][240 * STRIP] __attribute__((section(".pool"), aligned(4)));    /* one goes out while the next one is made */
static int which;
static uint32_t out_y, out_end;
static int panel_idle(void)
{
#ifdef PLAT_HOST
    return 1;
#else
    return !lcd_busy || hw_panel_done();
#endif
}
static void send_rest(void)
{
    int made = 0;
    while (out_y < out_end) {
        uint32_t h = out_end - out_y < STRIP ? out_end - out_y : STRIP;
        if (!made) { em_rows(two[which], (int)out_y, (int)h); made = 1; }
        if (panel_idle()) {
            lcd_blit(0, out_y, 240, h, two[which]);
            out_y += h; which ^= 1; made = 0;
        } else
            plat_yield();
    }
    lcd_sync();
}

/* ---- the panel ---- */
/* MIDI out: what a block brings leaves at its own millisecond, not all at the block's beginning (the render fills it, the tick empties it) */
#define OUTQ 128u
static volatile uint32_t mq[OUTQ], mt[OUTQ], mw, mr, block_at;
static void midi_out(uint32_t pkt)
{
    if (mw - mr >= OUTQ)
        return;
    mq[mw % OUTQ] = pkt; mt[mw % OUTQ] = block_at + (uint32_t)eng_slice * 17415u;     /* 32 frames in 24 000 000ths */
    mw = mw + 1;
}
void app_tick(void)
{
    uint32_t t = plat_ticks24();
    while (mr != mw && (int32_t)(t - mt[mr % OUTQ]) >= 0) { plat_midi_send(mq[mr % OUTQ], TO_USB); mr = mr + 1; }
}
static uint32_t keys_was, btn_was, remote_was;
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k, pkt;
    touch_ev_t e;
    int port;
    static int curve = -99;
    if (!touch_is_on())
        touch_on(1);
    if (curve != 0)
        touch_curve(curve = 0);
    keys = plat_keys();
    for (k = 0; k < NKEYS; k++)
        if ((keys ^ keys_was) >> k & 1u) {
            int down = (int)(keys >> k & 1u);
            uint32_t v;
            if (touch_sensed(k) && !((remote_was | plat_remote_keys()) >> k & 1u))
                continue;                /* its press comes with its reading, a few ms on */
            v = down ? touch_vel_contact(k) : 0;
            em_key((int)k, down, v ? (int)v : 100);
        }
    remote_was = plat_remote_keys();
    while (touch_take(&e)) {
        static uint32_t at[NKEYS], held;         /* a contact that bounces is pressed again within some ms: not a new note */
        uint32_t ms = plat_ms(), bit = 1u << e.key;
        if (e.type == TOUCH_PRESS && (held & bit) && ms - at[e.key] < 35u)
            continue;
        em_key(e.key, 0, 0);
        held &= ~bit;
        if (e.type == TOUCH_PRESS) {
            em_key(e.key, 1, e.vel);
            held |= bit; at[e.key] = ms;
        }
    }
    for (k = 0; k < NB; k++)
        if ((btn ^ btn_was) >> k & 1u)
            em_button((int)k, (int)(btn >> k & 1u));
    btn_was = btn; keys_was = keys;
    for (k = 0; k < NE; k++) {
        int32_t d = plat_enc((int)k);
        if (d)
            em_encoder((int)k, (int)d);
    }
    while (plat_midi_in(&pkt, &port)) em_midi(pkt, plat_midi_in_t24());
}

/* ---- the number in flash -----------------------------------------------------------------------
 * Every place there is belongs to OM-1, OM-2 or Ghost Beat, and what they keep must be found again. Ghost Beat's ten sectors end with
 * 248 bytes it never uses (0xF08 on): thirty-one records fit there (em.h says what a record is), each written once, without an erase and so
 * without a gap in the sound. Read in the order of their counts they tell the history, the favorites and the settings. When little room
 * is left, the sector with the most that no longer matters is copied, erased and written back without that, with the counts as they were
 * (the picture's memory lends the room); never while a song plays. */
#define SECS 10
#define SLOTS 31
#define TAIL 0xF08u
static const uint32_t SEC[SECS] = {0xC7000u, 0x93000u, 0x94000u, 0x95000u, 0x96000u, 0xF7000u, 0xF8000u, 0xF9000u, 0xFA000u, 0xFB000u};
static uint32_t count_, waiting; static int have_wait, no_flash, low;
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
/* a slot: the count (20 bits) and a check (12 bits), the number */
static uint32_t check_(uint32_t c, uint32_t n) { uint32_t x = (c ^ n * 2654435761u) * 2246822519u; return (x >> 20) & 0xFFFu; }
static int slot(int s, int k, uint32_t *c, uint32_t *n)     /* 1 good, 0 empty, -1 something else */
{
    const uint8_t *p = plat_data(SEC[s]);
    uint32_t a, b;
    if (!p)
        return -1;
    p += TAIL + (uint32_t)k * 8u;
    a = rd32(p); b = rd32(p + 4);
    if (a == 0xFFFFFFFFu && b == 0xFFFFFFFFu)
        return 0;
    *c = a & 0xFFFFFu; *n = b;
    return a >> 20 == check_(*c, b) ? 1 : -1;
}
static void load_all(void)
{
    uint32_t c, n, last = 0, best, bn = 0;
    int s, k, any = 0;
    for (;;) {                           /* the next higher count, again and again */
        best = 0xFFFFFFFFu;
        for (s = 0; s < SECS; s++)
            for (k = 0; k < SLOTS; k++)
                if (slot(s, k, &c, &n) == 1 && (!any || c > last) && c < best) { best = c; bn = n; }
        if (best == 0xFFFFFFFFu)
            break;
        em_restore(bn); last = best; any = 1;
    }
    count_ = last;
}
static int room(void)
{
    uint32_t c, n;
    int s, k, f = 0;
    for (s = 0; s < SECS; s++)
        for (k = 0; k < SLOTS; k++)
            f += slot(s, k, &c, &n) == 0;
    return f;
}
static int write_slot(int s, int k, uint32_t c, uint32_t n)
{
    uint8_t b[8];
    uint32_t rc, rn;
    wr32(b, c | check_(c, n) << 20); wr32(b + 4, n);
    return plat_data_write(SEC[s] + TAIL + (uint32_t)k * 8u, b, 8) == 0 && slot(s, k, &rc, &rn) == 1 && rn == n;
}
static int append(uint32_t n)
{
    uint32_t c, x;
    int s, k;
    for (s = 0; s < SECS; s++)
        for (k = 0; k < SLOTS; k++)
            if (slot(s, k, &c, &x) == 0 && write_slot(s, k, count_ + 1u, n)) { count_++; return 1; }
    return 0;
}
/* does this record still say something no later one does? */
static int alive(uint32_t c0, uint32_t n0)
{
    uint32_t c, n, k0 = n0 >> 30;
    int s, k, i, older_on = 0;
    for (s = 0; s < SECS; s++)
        for (k = 0; k < SLOTS; k++) {
            if (slot(s, k, &c, &n) != 1)
                continue;
            if (c > c0 && (n == n0 || (k0 == 3 && n >> 30 == 3)))
                return 0;
            if (k0 == 2 && c < c0 && n == ((n0 & 0x3FFFFFFFu) | 1u << 30))
                older_on = 1;
        }
    if (k0 == 3)
        return 1;
    if (k0 == 2)
        return older_on;
    for (i = 0; i < em_recs(); i++)
        if (em_rec(i) == n0)
            return 1;
    return 0;
}
static int tidy(void)                    /* one sector; 1 if that made room */
{
    uint32_t c, n;
    int s, k, st, most = 0, at = -1;
    for (s = 0; s < SECS; s++) {
        int dead = 0;
        if (!plat_data(SEC[s]))
            continue;
        for (k = 0; k < SLOTS; k++) { st = slot(s, k, &c, &n); dead += st < 0 || (st == 1 && !alive(c, n)); }
        if (dead > most) { most = dead; at = s; }
    }
    if (at < 0)
        return 0;
    {
        uint8_t *m = (uint8_t *)em_scratch(), *q = m + TAIL;
        const uint8_t *p = plat_data(SEC[at]);
        uint32_t i;
        int ok;
        for (i = 0; i < 4096u; i++) m[i] = i < TAIL ? p[i] : 0xFFu;
        for (k = 0; k < SLOTS; k++)
            if (slot(at, k, &c, &n) == 1 && alive(c, n)) { wr32(q, c | check_(c, n) << 20); wr32(q + 4, n); q += 8; }
        ok = plat_data_erase(SEC[at]) == 0;
        if (ok)
            for (i = 0; i < 4096u; i += 256u) plat_data_write(SEC[at] + i, m + i, 256);
        em_all_new();
        return ok;
    }
}
static void keep(void)                   /* what is new goes into the flash */
{
    if (no_flash || count_ >= 0xFFFF0u)
        return;
    if (!have_wait)
        have_wait = em_take(&waiting);
    if (have_wait && append(waiting)) { have_wait = 0; low = room() <= 40; }
    if ((!low && !have_wait) || em_playing())
        return;
    send_rest();
    low = 0;
    if (!tidy() && have_wait)
        no_flash = 1;                    /* a flash that will not take it is not asked again and again */
}
/* ---- the sixteen places and the settings, in a sector of their own that no other firmware of ours knows (0xFE000) -------------
 * After eight letters one record behind the other: which place, how long, a check, the bytes; the last one of a place counts. A new one is
 * only written behind them, so the sound goes on; full, the sector is erased and written with what still counts, and that waits until no
 * song plays. If somebody else's bytes lie there, nothing is written until SAVE has been pressed for it. */
#define PLACES 0xFE000u
static const uint8_t SIGN[8] = {'S', 'E', 'E', 'D', 'S', 'L', 'T', '1'};
static uint32_t p_end; static int p_one = -1, p_full, p_bad;
static uint32_t crc_(const uint8_t *h, const uint8_t *p, uint32_t n) { uint32_t c = 0xFFFFu, i, k; for (i = 0; i < n + 2u; i++) { c ^= (uint32_t)(i < 2 ? h[i] : p[i - 2u]) << 8; for (k = 0; k < 8; k++) c = c & 0x8000u ? c << 1 ^ 0x1021u : c << 1; } return c & 0xFFFFu; }
static void places_load(void)
{
    const uint8_t *p = plat_data(PLACES);
    uint32_t i, a = 8, blank = 1, mine = 1;
    if (!p) { p_bad = 1; return; }
    for (i = 0; i < 4096u; i++) { blank &= p[i] == 0xFF; if (i < 8) mine &= p[i] == SIGN[i]; }
    p_end = 0;
    if (blank) return;
    if (!mine) { em_slots_other(1); return; }
    while (a + 4u <= 4096u && p[a] != 0xFF) {
        uint32_t n = p[a + 1];
        if (p[a] > 16 || a + 4u + n > 4096u) { p_full = 1; break; }
        if ((uint32_t)(p[a + 2] | p[a + 3] << 8) == crc_(p + a, p + a + 4, n)) em_slot_put(p[a], p + a + 4, (int)n);
        else p_full = 1;                 /* the power went while it was written: a clean start with the next one */
        a += 4u + n;
    }
    p_end = a;
}
static uint32_t place_(uint8_t *b, int i)
{
    int n, k; const uint8_t *q = em_slot(i, &n); uint32_t c;
    b[0] = (uint8_t)i; b[1] = (uint8_t)n; c = crc_(b, q, (uint32_t)n); b[2] = (uint8_t)c; b[3] = (uint8_t)(c >> 8);
    for (k = 0; k < n; k++) b[4 + k] = q[k];
    return 4u + (uint32_t)n;
}
static void places_keep(void)
{
    static uint8_t b[4 + EM_SLOTMAX];
    uint32_t n, i;
    if (p_bad || no_flash) return;
    if (em_slots_go()) p_full = 1;
    if (p_one < 0 && (p_one = em_slot_take()) < 0) return;
    if (!p_full && !p_end) {             /* (from RAM: the flash cannot be read while it is written, and refuses) */
        for (i = 0; i < 8; i++) b[i] = SIGN[i];
        if (plat_data_write(PLACES, b, 8)) { p_bad = 1; return; }
        p_end = 8;
    }
    n = place_(b, p_one);
    if (!p_full && p_end + n <= 4096u) {
        const uint8_t *q;
        if (plat_data_write(PLACES + p_end, b, n)) { p_bad = 1; return; }
        q = plat_data(PLACES + p_end);
        for (i = 0; i < n; i++) if (q[i] != b[i]) { p_full = 1; p_end += n; return; }
        p_end += n; p_one = -1; return;
    }
    if (em_playing()) return;
    send_rest();
    {
        uint8_t *m = (uint8_t *)em_scratch(); int k, l;
        for (i = 0; i < 4096u; i++) m[i] = 0xFF;
        for (i = 0; i < 8; i++) m[i] = SIGN[i];
        for (k = 0, i = 8; k < 17; k++) { em_slot(k, &l); if (l && i + 4u + (uint32_t)l <= 4096u) i += place_(m + i, k); }
        if (plat_data_erase(PLACES)) p_bad = 1;
        else for (n = 0; n < i; n += 256u) plat_data_write(PLACES + n, m + n, 256);
        p_end = i; p_full = 0; p_one = -1;
        em_all_new();
    }
}
static int last_start_failed(void)
{
#ifdef PLAT_HOST
    return 0;
#else
    return bootguard.failed != 0;
#endif
}

/* ---- fm1-base's calls ---- */
#ifndef FM1B_CPU2
#define FM1B_CPU2 0
#endif
#if FM1B_CPU2
static int core2_run(void (*fn)(uint32_t), uint32_t arg) { return plat_cpu2_on() && plat_cpu2_run(fn, arg); }
static int core2_wait(void) { return plat_cpu2_wait(); }
#endif
void app_init(void)
{
    uint32_t n;
    em_init();
#if FM1B_CPU2
    if (plat_cpu2_set(1) == 0)
        em_two_cores(core2_run, core2_wait);
#endif
    load_all();
    places_load();
    eng_midi_out = midi_out;
    n = em_recs() > 1 ? em_last() : 0xFFFFFFFFu;
    if (n != 0xFFFFFFFFu && !last_start_failed()) em_set_number(n);
    em_intro();
}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float now;
    uint32_t t0 = plat_ticks24(), us;
    float m = (float)master_q12 * (1.0f / 4096.0f), g = m * m;
    uint32_t i;
    block_at = t0; eng_time(t0);
    em_render(lr, n);
    for (i = 0; i < n; i++) {
        now += (g - now) * 0.004f;
        lr[2 * i] = (int32_t)((float)lr[2 * i] * now);
        lr[2 * i + 1] = (int32_t)((float)lr[2 * i + 1] * now);
    }
    us = (plat_ticks24() - t0) / PLAT_TICKS_PER_US;
#ifndef PLAT_HOST
    em_load((int)(us * 100u / 5805u));
#else
    (void)us;
#endif
}
void app_panic(void) { em_panic(); }

/* The panel's own set-up once more, in the order M-VAVE's firmware sends it: newer FM-1s (the logo under the screen)
 * came up washed out or blank without it. The values and the order are from h1 by Jake Handy (MIT, licences/h1.txt). */
#ifndef PLAT_HOST
static const uint8_t SCR[] = {
    0x28, 0, 0x00, 100, 0x11, 0, 0x00, 120, 0xB2, 5, 0x0C, 0x0C, 0x0C, 0x00, 0x33, 0xB7, 1, 0x56, 0xBB, 1, 0x18, 0xC0, 1, 0x2C,
    0xC2, 1, 0x01, 0xC3, 1, 0x1F, 0xC4, 1, 0x20, 0xC6, 1, 0x0F, 0xD0, 2, 0xA6, 0xA1,
    0xE0, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,
    0xE1, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,
    0x36, 1, 0x00, 0x3A, 1, 0x55, 0xE7, 1, 0x00, 0x51, 1, 0xFF, 0x21, 0, 0x13, 0,
};
static void scr_setup(void)
{
    uint32_t r, i;
    fm1_lcd_baud(4u);                        /* (the set-up at M-VAVE's own 12 MHz) */
    for (r = 0; r < sizeof SCR; r += 2u + (SCR[r] ? SCR[r + 1u] : 0u)) {
        if (!SCR[r]) { lcd_spin(SCR[r + 1u] * 25000u); continue; }
        lcd_cmd(SCR[r]);
        for (i = 0; i < SCR[r + 1u]; i++)
            lcd_small[16u + i] = SCR[r + 2u + i];
        if (SCR[r + 1u])
            lcd_data(lcd_small + 16, SCR[r + 1u]);
    }
    lcd_sync();
    fm1_lcd_baud(LCD_BAUD);
}
#endif
void app_splash(void)
{
#ifndef PLAT_HOST
    scr_setup();
#endif
    lcd_fill(0, 0, 240, 240, 0);
#ifndef PLAT_HOST
    lcd_cmd(0x29);
#endif
}
void app_ui_init(void) { lcd_fill(0, 0, 240, 240, 0); }

void app_frame(void)
{
    int a, b;
    send_rest();
    input();
    if (em_frame(plat_ms(), &a, &b)) {
        out_y = (uint32_t)a; out_end = (uint32_t)b;
    }
    plat_glow(1);
    plat_play_red(0);
    plat_leds(em_button_leds(), em_key_leds());
    if (!em_composing()) { keep(); places_keep(); }
}
void app_input_only(void) { input(); }
void app_say(const char *a, const char *b)
{
    if (ann_on())
        ann_say(a, b, ANN_NOW | ANN_KEEP);
}
