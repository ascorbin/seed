/* SEED's insides: a song is a list of events, worked out whole when REC is pressed, and curves for the mixer. */
#pragma once
#include "m.h"
#include "em.h"
enum { C_KICK, C_SNARE, C_TOPS, C_BASS, C_CHORD, C_LEAD, C_PLUCK, C_FX, NCH };
enum { T_NONE, T_INTRO, T_GROOVE, T_BREAK, T_BUILD, T_DROP, T_BRIDGE, T_OUTRO };
#define TPQ 48                           /* ticks a beat; a sixteenth is 12 */
#define TPBAR 192
#define MAXBAR 320
#define MAXEV 14000
#define MAXSEC 32
#define MAXVOX 256
/* note: a MIDI note; the chords' is a place in vox; the fx's and the tops' say what sounds. gate: ticks, from 200 on (g - 198) * 48 */
typedef struct { uint16_t t; uint8_t ci, note, vel, gate; } Ev;      /* ci: channel | instrument << 3. vel bit 7: slides in */
typedef struct { uint8_t type, energy, bar0_lo, bar0_hi, bars, twist, up; } Sec;       /* up: semitones over the song's key */
#define SEC_AT(s) ((s)->bar0_lo | (s)->bar0_hi << 8)
/* automation: every eight bars each channel has a curve for each of eight things, and the mix six more. A curve goes from a to b by a
 * shape, once over the part or again and again in step with the beat */
enum { P_CUT, P_WOB, P_LEV, P_RES, P_DEC, P_DRV, P_TON, P_ECHO, NPAR };      /* cut 128: as the instrument has it, 16 an octave; wob: added to it, 24 an octave; lev 200; dec, ton 128 */
enum { G_VERB, G_HP, G_LP, G_PUMP, G_WASH, G_BITS, NGLO };
enum { S_LIN, S_IN, S_OUT, S_TRI, S_SIN, S_STEP, S_LATE, S_FALL, S_SQ };
enum { T_PART, T_4BAR, T_2BAR, T_BAR, T_HALF, T_BEAT, T_DOT8, T_8TH, T_16TH, T_8BAR, T_DOT4, T_TRIP };
typedef struct { uint8_t a, b, sh; } Cv;             /* sh: shape | period << 4 */
typedef struct { uint16_t bar; uint8_t bars; Cv c[NCH][NPAR], g[NGLO]; } Auto;
#define MAXPART 72
typedef struct {
    uint32_t number;
    uint8_t style, second, key, mode, bpm, swing, half, ok;
    uint8_t npart, inst[2][NCH];                /* two casts: the second one comes on in later drops */
    uint8_t wete, wets;                  /* how much of it all goes into the echo and into the space, %: from close and dry to wide */
    uint8_t echo, efb, room, glue, dry;  /* echo: which time, feedback %, size of the space; dry: the instruments' own echo hardly there */
    uint16_t bars;
    uint16_t nsec, nvox;
    uint32_t nev;
    Sec sec[MAXSEC];
    int8_t vox[MAXVOX][6];               /* chords: how many, then the notes */
    Auto part[MAXPART];
    Ev ev[MAXEV];
} Song;
extern Song song;
/* compose.c */
void cp_begin(uint32_t number);
int cp_step(void);                       /* a slice of the work; 0..100 how far, 100: done */
#define NSTYLE 64                        /* eight genres of eight kinds */
extern const char *const GENRE[8];
const char *style_name(int y);
int cp_style(uint32_t number);
uint32_t song_seconds(void);
/* synth.c */
void eng_init(void);
void eng_play(int on);
int eng_playing(void);
int eng_idle(void);                      /* the sound has let go of the song */
uint32_t eng_tick(void);
int eng_ended(void);
f32 eng_beat(void);                      /* the kick, 1 when it strikes */
void eng_seek(uint32_t bar);             /* there: at once and in step if the song plays, else PLAY begins there */
/* played on top: six voices of their own. key: whose it is; note as the song's events have it */
void eng_live(int key, int down, int ch, int in, int note, int vel);
void eng_live_level(int pct);
void eng_live_off(void);
/* another instrument on one of the song's layers, while it plays; -1: the song's own again */
void eng_swap(int ch, int in);
int eng_swapped(int ch);
int eng_sounds(int ch);                  /* what the layer played last */
/* over the song as it is written: beats a minute (0: its own), semitones, swing (-1: its own) */
void eng_tune(int bpm, int semi, int swing);
int eng_bpm(void);
void eng_loop(int bar, int bars);        /* these bars again and again; bars 0: no more */
/* what is held on top is played one after the other, in step with the song: 0 off, 1 up, 2 down, 3 up and down, 4 any; ARATE; octaves */
void eng_arp(int mode, int rate, int oct);
void eng_layer(int ch, int pct);        /* a layer's level, 80: as the song has it */
const char *ins_name(int ch, int i);
/* punched in while held, any number at once; of those that need the tape (1/8 .. STOP) the last one pressed. STOP: like a record, and up to speed again when it is let go */
enum { X_LOW, X_HIGH, X_GATE, X_L8, X_L16, X_REV, X_STOP, NX_ };
/* tracks that are off, a bit each, NCH: what is played on top. Neither heard nor sent as notes; a stem is written all the same */
void eng_mute(uint32_t off);
uint32_t eng_muted(void);
void eng_fx(int x, int on);
uint32_t eng_fx_on(void);
/* the hands on the rack, 0..100, 50: as the song has it, echo and space up to 200 % whatever it has. echo, space, its size, feedback, pump; the echo's time 0: the song's, 1..6 */
enum { H_ECHO, H_SPACE, H_SIZE, H_TIME, H_FB, H_PUMP, NHAND };
extern volatile uint8_t eng_hand[NHAND];
int eng_hand_pct(int k, int v);          /* what that comes to in this song, %, with the hand at v (50: the song's own) */
/* MIDI: sync 0 off, 1 follows a clock, 2 gives one; notes: out they go, each layer (and what is played on top, 8) on its channel, 0: none.
 * A packet is USB's: cable and kind, status, two bytes. Times are in 24 000 000ths of a second and may wrap */
extern volatile uint8_t eng_sync, eng_notes, eng_local, eng_chan[NCH + 1];
int eng_midi_in(uint32_t pkt, uint32_t t);   /* 1: begin to play now, 2: stop */
void eng_midi_quiet(void);
int eng_clocked(void);                   /* a clock is there, and followed */
/* the roll: up to 64 steps of a sixteenth over the song, played by what is on top. A note: the step, the key (white + 7 an octave, + 14; bit 6: the
 * black one over it), how many steps - 1, velocity: 6, 7, 4, 7 bits */
#define NROLL 64
typedef struct { uint8_t bars, n, v[NROLL][3]; } Roll;       /* bars 0: silent */
extern Roll roll_;
#define RV(q) ((uint32_t)(q)[0] | (uint32_t)(q)[1] << 8 | (uint32_t)(q)[2] << 16)
int em_roll_note(int key, int *ch, int *in);
/* the arpeggio into the roll: while eng_arpw is on and the song plays, each note it strikes is told: step (6 bits), key held (5), octaves up (2), steps it takes (3) */
extern volatile uint8_t eng_arpw; extern uint8_t roll_arp[NROLL];      /* which note of a step the arpeggio wrote: its key + 1 */
int eng_arp_told(uint32_t *x);
int eng_arp_at(int mode, int i, int n, uint32_t *seed);      /* the i-th one struck of n */
/* tops: which of a kit */
enum { K_CLOSED, K_OPEN, K_RIDE, K_SHAKER, K_TAMB, K_P1, K_P2, K_P3 };
