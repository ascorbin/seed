/* The composer. A number goes in, a whole song comes out: always the same one for the same number, on every machine, because
 * everything here is worked out in whole numbers.
 *   1 It picks a style (and often a second one to borrow from), tempo, key and mode.
 *   2 It lets sixty bands audition: chords, melody, bass, arpeggio and drums out of the library (core/lib.h), judged together: does
 *     the tune sit on these chords, does the bass leave room for the kick, does the rhythm of one answer the other's?
 *   3 It works the winner out: answers, sequences, endings for the tune; chords led from one to the next by the shortest way; a
 *     second theme for the breaks; a second cast of instruments for later drops.
 *   4 It takes a form that comes out at four to seven minutes and plans every eight bars so that something always changes.
 *   5 It writes it all down, note by note, with fills, rolls, ghost notes and pauses, and the mixer's curves with it. */
#include "song.h"
#include "lib.h"
Song song EM_POOL;

/* ---- chance: a stream of its own for each question, so one answer does not shift the others ---- */
enum { Q_STYLE, Q_BAND, Q_THEME, Q_FORM, Q_PLAN, Q_DRUM, Q_NOTE, Q_CAST, Q_MIX, NQ };
static uint32_t rs[NQ];
static int iabs_(int x) { return x < 0 ? -x : x; }
static int R(int q, int n) { return n > 1 ? (int)((rng(&rs[q]) >> 8) % (uint32_t)n) : 0; }
static int P(int q, int pct) { return R(q, 100) < pct; }
static int pickbit(int q, uint32_t m) { int n = 0, i, k; for (i = 0; i < 32; i++) n += (int)(m >> i & 1u); if (!n) return 0; k = R(q, n); for (i = 0; i < 32; i++) if ((m >> i & 1u) && k-- == 0) return i; return 0; }

/* ---- styles ---- */
enum { H_EUPH, H_THREE, H_LONG, H_RIFF, H_CALL, H_ISLE, H_HALF, H_ROLL, H_BLIP, H_ODD };
enum { S_OFF, S_ROLL, S_HOUSE, S_DISCO, S_ACID, S_SUST, S_REESE, S_WOB, S_GAR, S_GAL, S_PEDAL, S_808, S_TEKR, S_MINI, S_ODD };
enum { D_HOUSE, D_TECHNO, D_TRANCE, D_PSY, D_ELECTRO, D_HALF, D_TRAP, D_DNB, D_GARAGE, D_BREAKS, D_HARD, D_DISCO, D_TEK, D_HARDT, D_MINI, D_EXP };
#define B1(a) (1u << (a))
#define B2(a, b) (1u << (a) | 1u << (b))
#define B3(a, b, c) (1u << (a) | 1u << (b) | 1u << (c))
typedef struct {
    uint8_t lo, hi, sw, half, form;      /* tempo, most swing, half time, the kind of form */
    uint16_t mode, drum, bass, hook, crd, crb, arp;      /* which of the library's kinds, as bits: chord rhythm in the drop, in the break */
    uint16_t kick, snare, tops, chord, pad, lead, pluck, perc;
    uint8_t leadp, chordp, pluckp, color, slow;          /* how likely in a drop, %; coloured chords, %; two bars a chord, % */
    uint8_t pump, room, efb, glue, fill, hats;           /* hats: rolls, % */
} Style;
#define NBASE 24                         /* the families all kinds descend from */
/* modes: 0 minor 1 dorian 2 phrygian 3 minor with a major fifth chord 4 major 5 mixolydian 6 lydian */
static const Style ST[NBASE] = {
    {126, 129, 0, 0, 1, B3(0, 3, 2), B1(D_ELECTRO) | B1(D_HOUSE), B2(S_OFF, S_PEDAL) | B1(S_HOUSE), B3(H_THREE, H_RIFF, H_CALL), B2(6, 7), B2(0, 6), B2(0, 4), 0x91, 0x85, 0x05, 0x11, 0x43, 0x33, 0x21, 0x60, 92, 45, 25, 10, 25, 75, 55, 30, 12, 60, 5},
    {122, 127, 4, 0, 0, B3(0, 4, 6) | B1(1), B2(D_HOUSE, D_TRANCE), B3(S_OFF, S_HOUSE, S_GAL), B3(H_EUPH, H_THREE, H_LONG), B3(6, 2, 7), B2(0, 6), B3(0, 1, 4), 0x83, 0x85, 0x41, 0x49, 0xC2, 0x87, 0x23, 0x07, 78, 88, 60, 40, 35, 72, 60, 42, 9, 45, 4},
    {119, 124, 12, 0, 0, B3(0, 1, 0), B2(D_HOUSE, D_GARAGE), B3(S_HOUSE, S_SUST, S_GAR), B2(H_CALL, H_LONG), B2(2, 5), B2(0, 2), B2(1, 3), 0x03, 0xD1, 0x4A, 0x2C, 0xA2, 0x4C, 0x54, 0x07, 45, 95, 50, 90, 45, 58, 50, 45, 6, 35, 4},
    {124, 128, 10, 0, 0, B3(0, 1, 2), B2(D_HOUSE, D_TECHNO), B3(S_HOUSE, S_GAR, S_ACID), B2(H_CALL, H_RIFF), B2(1, 2), B2(0, 2), B2(3, 5), 0x83, 0x51, 0x46, 0x14, 0x22, 0x0A, 0x98, 0x9F, 40, 55, 55, 45, 60, 55, 30, 40, 9, 60, 8},
    {130, 138, 4, 0, 5, B2(0, 2), B1(D_TECHNO), B3(S_PEDAL, S_ACID, S_ROLL), B2(H_CALL, H_RIFF), B2(1, 2), B1(0), B3(3, 5, 1), 0x84, 0x91, 0x2D, 0x10, 0x82, 0x30, 0xA0, 0x68, 28, 40, 72, 20, 70, 70, 65, 48, 12, 55, 5},
    {120, 126, 4, 0, 0, B3(0, 1, 3), B2(D_TECHNO, D_HOUSE), B3(S_ROLL, S_PEDAL, S_GAL), B3(H_LONG, H_EUPH, H_THREE), B2(0, 1), B1(0), B3(0, 1, 4), 0x86, 0x51, 0x48, 0x42, 0xC2, 0xC4, 0x33, 0x4B, 62, 72, 92, 45, 70, 66, 78, 52, 9, 40, 4},
    {136, 141, 0, 0, 2, B3(0, 3, 4), B1(D_TRANCE), B3(S_OFF, S_GAL, S_ROLL), B3(H_EUPH, H_LONG, H_THREE), B2(3, 0), B2(0, 6), B3(0, 4, 1), 0x85, 0x87, 0x61, 0x41, 0xC2, 0x05, 0x23, 0x05, 95, 88, 86, 18, 45, 74, 80, 50, 10, 45, 3},
    {140, 147, 0, 0, 2, B3(2, 3, 0), B1(D_PSY), B1(S_ROLL), B3(H_RIFF, H_CALL, H_ROLL), B2(1, 3), B1(0), B3(5, 1, 0), 0x08, 0x13, 0x24, 0x10, 0x82, 0x32, 0xA8, 0x98, 42, 25, 90, 10, 80, 40, 60, 45, 9, 50, 6},
    {125, 134, 6, 0, 5, B3(0, 2, 1), B2(D_TECHNO, D_HOUSE), B1(S_ACID), B2(H_CALL, H_LONG), B2(1, 2), B1(0), B2(5, 3), 0x25, 0x83, 0x03, 0x14, 0x42, 0x28, 0x98, 0x99, 25, 48, 45, 25, 75, 50, 45, 50, 10, 60, 5},
    {126, 131, 2, 0, 1, B3(0, 2, 3), B1(D_ELECTRO), B3(S_WOB, S_ACID, S_HOUSE), B2(H_RIFF, H_THREE), B2(2, 7), B2(0, 6), B3(5, 2, 0), 0x91, 0x87, 0x25, 0x19, 0x82, 0x32, 0x28, 0xD0, 82, 48, 35, 15, 45, 68, 42, 32, 13, 65, 10},
    {140, 158, 6, 1, 3, B3(4, 6, 0), B2(D_TRAP, D_HALF), B2(S_808, S_SUST), B3(H_HALF, H_ISLE, H_CALL), B2(4, 6), B2(0, 4), B3(2, 4, 1), 0x60, 0x4C, 0x14, 0x01, 0xA8, 0x4C, 0x4B, 0x86, 72, 100, 58, 75, 30, 78, 62, 38, 9, 55, 45},
    {138, 145, 0, 1, 3, B3(0, 2, 3), B1(D_HALF), B2(S_WOB, S_REESE), B3(H_HALF, H_CALL, H_RIFF), B2(2, 6), B1(0), B2(1, 2), 0x90, 0x2C, 0x25, 0x11, 0xC2, 0x39, 0x23, 0x60, 48, 35, 25, 15, 45, 60, 58, 34, 14, 65, 15},
    {138, 152, 0, 1, 3, B3(0, 2, 3), B1(D_TRAP), B1(S_808), B3(H_CALL, H_HALF, H_RIFF), B2(6, 2), B1(0), B2(2, 3), 0x20, 0x4C, 0x10, 0x90, 0xC2, 0xAE, 0x16, 0x98, 84, 40, 42, 18, 45, 45, 52, 36, 10, 55, 75},
    {171, 176, 0, 0, 4, B3(0, 1, 4), B1(D_DNB), B3(S_REESE, S_SUST, S_WOB), B3(H_ROLL, H_LONG, H_HALF), B2(0, 2), B1(0), B3(1, 2, 4), 0x40, 0x20, 0x81, 0x66, 0xEA, 0x8D, 0x47, 0x0B, 60, 72, 56, 50, 70, 45, 62, 36, 10, 70, 14},
    {130, 135, 18, 0, 0, B3(0, 1, 5), B1(D_GARAGE), B3(S_GAR, S_REESE, S_SUST), B3(H_CALL, H_ISLE, H_ROLL), B2(5, 2), B2(0, 5), B2(3, 2), 0x43, 0x52, 0x4A, 0x2C, 0xA2, 0x4C, 0x56, 0x8F, 62, 90, 48, 85, 40, 45, 46, 38, 8, 55, 14},
    {118, 126, 6, 0, 0, B3(1, 4, 5) | B1(0), B1(D_DISCO), B2(S_DISCO, S_HOUSE), B3(H_CALL, H_EUPH, H_RIFF), B3(2, 7, 1), B2(0, 7), B3(4, 0, 2), 0x03, 0x83, 0x81, 0x4D, 0x68, 0x82, 0x15, 0x97, 50, 98, 45, 80, 30, 88, 38, 32, 11, 55, 4},
    {150, 156, 0, 0, 1, B3(0, 3, 0), B1(D_HARD), B2(S_GAL, S_OFF), B3(H_EUPH, H_THREE, H_RIFF), B2(0, 7), B2(0, 6), B2(0, 5), 0x10, 0x06, 0x25, 0x41, 0xC2, 0x31, 0x21, 0x60, 98, 58, 32, 8, 25, 55, 58, 32, 14, 60, 3},
    {104, 118, 0, 0, 0, B3(0, 1, 4), B2(D_ELECTRO, D_BREAKS), B2(S_DISCO, S_PEDAL), B3(H_LONG, H_EUPH, H_CALL), B2(0, 7), B1(0), B3(0, 4, 2), 0x03, 0x26, 0x83, 0x42, 0xC2, 0x86, 0x29, 0x60, 80, 92, 72, 40, 55, 42, 70, 40, 8, 55, 2},
    {128, 137, 4, 0, 3, B3(0, 1, 2), B1(D_BREAKS), B3(S_REESE, S_ACID, S_808), B3(H_CALL, H_RIFF, H_ROLL), B2(2, 5), B1(0), B3(3, 5, 1), 0x43, 0x22, 0x85, 0x1C, 0xC2, 0x3A, 0x9A, 0x9F, 48, 68, 55, 35, 45, 40, 50, 40, 10, 75, 10},
    {100, 113, 8, 0, 1, B3(4, 5, 4), B2(D_HOUSE, D_DISCO), B3(S_HOUSE, S_SUST, S_GAR), B1(H_ISLE), B2(6, 2), B2(0, 4), B3(4, 2, 0), 0x03, 0x51, 0x48, 0x0C, 0xAA, 0x4C, 0x54, 0x07, 94, 90, 64, 60, 25, 66, 55, 38, 7, 50, 5},
    /* TECHNO */ {128, 135, 4, 0, 5, B3(0, 2, 1), B2(D_TEK, D_TECHNO), B3(S_TEKR, S_PEDAL, S_ACID) | B1(S_MINI), B3(H_BLIP, H_CALL, H_RIFF), B2(1, 2), B1(0), B3(6, 5, 1), 0x4385, 0xD91, 0x4C2D, 0x0710, 0x6082, 0x9610, 0xFDA0, 0xE8, 16, 46, 74, 12, 80, 62, 62, 50, 12, 50, 6},
    /* HARD TECHNO */ {143, 156, 0, 0, 5, B3(0, 2, 2), B2(D_HARDT, D_TEK), B3(S_TEKR, S_PEDAL, S_GAL) | B1(S_ACID), B3(H_RIFF, H_BLIP, H_THREE), B2(1, 7), B1(0), B3(5, 6, 0), 0x8E14, 0x9D05, 0x5424, 0x0610, 0xA082, 0x9330, 0xEC80, 0xE8, 42, 38, 62, 6, 75, 72, 48, 36, 15, 65, 10},
    /* MINIMAL */ {122, 129, 12, 0, 6, B3(0, 1, 2), B1(D_MINI) | B1(D_TEK), B3(S_MINI, S_TEKR, S_SUST), B2(H_BLIP, H_CALL), B2(1, 5), B1(0), B3(7, 6, 3), 0x3142, 0x2A51, 0x2B4C, 0x0D24, 0x7082, 0x4C44, 0x7F16, 0x9F, 26, 42, 82, 40, 70, 48, 40, 52, 7, 45, 9},
    /* EXPERIMENTAL */ {88, 148, 14, 0, 7, B3(0, 2, 6) | B1(1), B2(D_EXP, D_MINI) | B2(D_BREAKS, D_HALF), B3(S_ODD, S_MINI, S_REESE) | B1(S_SUST), B3(H_ODD, H_BLIP, H_LONG), B3(1, 5, 4), B2(0, 6), B3(6, 7, 3), 0xF1C4, 0xFF10, 0xFFA8, 0xFE20, 0xFCC2, 0xFFC8, 0xFFD2, 0xFF, 52, 55, 74, 55, 60, 34, 80, 58, 10, 55, 22}};
/* more to choose from for the older styles (instruments 9 to 16), and how each of them behaves, %: vamp: stays on one chord; wild: how much
 * the knobs are turned; poly: patterns of odd lengths against the bar */
static const uint8_t MORE[20][7] = {      /* kick, snare, tops, chord, pad, lead, pluck */
    {0x40, 0x90, 0x44, 0x02, 0x10, 0x81, 0x80}, {0x40, 0x20, 0x21, 0x10, 0x18, 0x43, 0x92}, {0x20, 0x22, 0x23, 0x11, 0x30, 0x40, 0x03}, {0x31, 0x26, 0x0B, 0x03, 0x20, 0x48, 0x07},
    {0x46, 0x19, 0x54, 0x07, 0x60, 0x94, 0x7C}, {0x22, 0x22, 0x21, 0x15, 0x78, 0x07, 0x93}, {0x40, 0x10, 0x04, 0x02, 0x18, 0x81, 0x80}, {0x10, 0x4A, 0x4A, 0x06, 0x20, 0xB1, 0x9C},
    {0x41, 0x04, 0x84, 0x02, 0x20, 0x20, 0x06}, {0x4C, 0x9C, 0x54, 0x06, 0x20, 0x8B, 0x84}, {0x20, 0xA0, 0x48, 0x28, 0x38, 0x53, 0x11}, {0x8C, 0x99, 0x94, 0x06, 0x60, 0x8B, 0x64},
    {0x20, 0x82, 0x48, 0x06, 0x68, 0x68, 0x05}, {0x81, 0x84, 0x54, 0x05, 0x78, 0x07, 0x12}, {0x31, 0x26, 0x2B, 0x19, 0x30, 0x44, 0x07}, {0x20, 0x20, 0x20, 0x01, 0x10, 0x40, 0x02},
    {0x0C, 0x90, 0x04, 0x02, 0x20, 0x81, 0x80}, {0x40, 0x20, 0x20, 0x20, 0x30, 0x43, 0x80}, {0x81, 0x9C, 0x94, 0x07, 0x68, 0xBF, 0x7C}, {0x20, 0x22, 0x21, 0x10, 0x18, 0x50, 0x11}};
static const uint8_t VAMP[NBASE] = {10, 5, 18, 45, 62, 30, 0, 55, 60, 25, 0, 30, 25, 12, 15, 20, 0, 0, 40, 0, 78, 85, 72, 50};
static const uint8_t WILD[NBASE] = {35, 45, 40, 55, 80, 78, 40, 72, 85, 62, 50, 78, 45, 52, 45, 70, 38, 42, 60, 32, 92, 80, 85, 100};
static const uint8_t POLY[NBASE] = {5, 15, 15, 35, 50, 50, 8, 40, 35, 15, 12, 15, 20, 20, 22, 10, 4, 8, 30, 10, 62, 35, 78, 88};
/* eight genres of eight kinds. Each is one of the families with some things of its own; 0: as the family has it */
typedef struct { const char *name; uint8_t base, lo, hi, sw, form, leadp, chordp, pluckp, vamp, wild, poly, pump; uint16_t mode, drum, bass, hook, crd, kick, tops; } Kind;
const char *const GENRE[8] = {"HOUSE", "TECHNO", "HARD", "MINIMAL", "TRANCE", "BASS", "MAINSTAGE", "EXPERIMENT"};
#define M_(a) B1(a)
static const Kind KIND[NSTYLE] = {
    /* house */
    {"DEEP HOUSE", 2}, {"TECH HOUSE", 3}, {"PROGRESSIVE HOUSE", 1}, {"FRENCH HOUSE", 15}, {"TROPICAL HOUSE", 19},
    {"ACID HOUSE", 8, 119, 126, 10, 1, 20, 62, 40, 55, 72, 30, 50, B2(0, 1), B2(D_HOUSE, D_DISCO), 0, 0, B2(2, 1), 0x2103, 0x0083},
    {"CHICAGO HOUSE", 2, 120, 126, 14, 1, 30, 92, 35, 35, 45, 15, 48, B2(0, 1), B2(D_HOUSE, D_DISCO), B2(S_HOUSE, S_DISCO), B2(H_CALL, H_RIFF), B2(2, 5), 0x2003, 0x0083},
    {"AFRO HOUSE", 2, 118, 124, 6, 1, 45, 70, 85, 45, 58, 62, 45, B2(1, 2), B1(D_HOUSE), B2(S_MINI, S_SUST), B3(H_ISLE, H_CALL, H_BLIP), B2(5, 0), 0x2002, 0x2048},
    /* techno */
    {"CLUB TECHNO", 20}, {"PEAK TIME", 4}, {"MELODIC TECHNO", 5},
    {"DETROIT", 20, 124, 132, 8, 6, 45, 92, 55, 40, 70, 40, 52, B2(0, 1), B2(D_TECHNO, D_TEK), B2(S_TEKR, S_HOUSE), B2(H_LONG, H_CALL), B2(2, 5), 0x0305, 0x0083},
    {"ACID TECHNO", 8, 132, 142, 0, 6, 14, 34, 50, 82, 92, 50, 60, B2(0, 2), B2(D_TEK, D_TECHNO), B1(S_ACID), B1(H_BLIP), 0, 0x4384, 0x0421},
    {"DUB TECHNO", 20, 116, 126, 10, 7, 8, 96, 42, 88, 82, 45, 48, B2(0, 1), B2(D_TEK, D_MINI), B2(S_MINI, S_SUST), B1(H_LONG), B2(1, 5), 0x2106, 0x2948},
    {"HYPNOTIC", 20, 128, 136, 0, 7, 10, 24, 96, 92, 95, 92, 58, B2(0, 2), B1(D_TEK), B2(S_TEKR, S_PEDAL), B1(H_BLIP), 0, 0x4206, 0x0D48},
    {"RAW TECHNO", 20, 132, 141, 0, 6, 20, 50, 60, 88, 90, 50, 64, B1(2), B2(D_TEK, D_HARDT), B2(S_TEKR, S_MINI), B2(H_BLIP, H_RIFF), B1(1), 0xC284, 0x9400},
    /* hard */
    {"HARD TECHNO", 21}, {"HARDSTYLE", 16},
    {"INDUSTRIAL", 21, 138, 150, 0, 6, 24, 46, 48, 92, 95, 50, 66, B1(2), B2(D_HARDT, D_BREAKS), B2(S_TEKR, S_ODD), B2(H_BLIP, H_ODD), B1(1), 0x8C10, 0x9420},
    {"GABBER", 16, 170, 190, 0, 2, 62, 30, 34, 40, 50, 12, 50, B2(0, 2), B2(D_HARD, D_HARDT), B2(S_OFF, S_GAL), B2(H_RIFF, H_THREE), B1(7), 0x0810, 0x0425},
    {"SCHRANZ", 21, 148, 160, 0, 6, 8, 40, 60, 96, 92, 55, 72, B1(2), B1(D_HARDT), B2(S_PEDAL, S_TEKR), B1(H_BLIP), B1(1), 0x4684, 0x9424},
    {"HARD TRANCE", 6, 142, 150, 0, 3, 88, 60, 88, 10, 62, 10, 74, B2(0, 3), B2(D_HARD, D_TRANCE), B3(S_GAL, S_ACID, S_ROLL), B2(H_EUPH, H_RIFF), 0, 0x4090, 0x0425},
    {"RAWSTYLE", 16, 150, 160, 0, 2, 82, 40, 25, 30, 72, 10, 58, B2(0, 2), B1(D_HARD), B2(S_OFF, S_WOB), B2(H_RIFF, H_THREE), B1(7), 0x0C10, 0x1420},
    {"HARDGROOVE", 21, 138, 146, 6, 6, 14, 52, 58, 80, 78, 62, 62, B2(1, 0), B2(D_TEK, D_TECHNO), B2(S_TEKR, S_MINI), B1(H_CALL), B2(1, 5), 0x0105, 0x0C83},
    /* minimal */
    {"MINIMAL TECHNO", 22},
    {"MICROHOUSE", 22, 118, 125, 16, 7, 34, 70, 78, 50, 80, 72, 40, B2(0, 1), B2(D_MINI, D_HOUSE), B2(S_MINI, S_GAR), B2(H_BLIP, H_CALL), B2(5, 2), 0x3002, 0x2948},
    {"CLICKS", 22, 120, 130, 10, 7, 18, 30, 92, 80, 90, 92, 38, B2(0, 6), B2(D_MINI, D_EXP), B1(S_MINI), B1(H_BLIP), B1(1), 0x1100, 0x2944},
    {"DEEP MINIMAL", 22, 119, 126, 8, 7, 12, 82, 60, 78, 78, 60, 46, B2(0, 1), B1(D_MINI), B2(S_SUST, S_MINI), B1(H_LONG), B2(0, 1), 0x2002, 0x2248},
    {"ROMINIMAL", 22, 123, 129, 18, 7, 20, 34, 84, 84, 84, 84, 44, B2(1, 0), B2(D_MINI, D_TEK), B2(S_MINI, S_TEKR), B2(H_BLIP, H_CALL), B1(1), 0x2140, 0x2B4C},
    {"DUB MINIMAL", 22, 117, 125, 10, 7, 6, 95, 46, 90, 84, 55, 44, B1(0), B1(D_MINI), B2(S_MINI, S_SUST), B1(H_LONG), B2(1, 5), 0x2002, 0x2208},
    {"MINIMAL TECH", 3, 125, 130, 10, 7, 28, 36, 74, 72, 74, 62, 55, B2(0, 2), B2(D_MINI, D_TECHNO), B2(S_MINI, S_ACID), B2(H_BLIP, H_RIFF), B1(1), 0x1143, 0x0946},
    {"LOOPS", 22, 126, 134, 0, 7, 6, 60, 90, 96, 98, 70, 55, B1(0), B1(D_TEK), B2(S_TEKR, S_MINI), B1(H_BLIP), B2(1, 5), 0x4105, 0x0D05},
    /* trance */
    {"UPLIFTING", 6}, {"PSYTRANCE", 7},
    {"PROGRESSIVE TRANCE", 6, 126, 133, 0, 3, 72, 86, 88, 12, 60, 20, 68, 0, B2(D_TRANCE, D_HOUSE), B2(S_ROLL, S_GAL), B2(H_LONG, H_THREE), B2(3, 0), 0x2003, 0x0141},
    {"GOA", 7, 138, 146, 0, 3, 60, 28, 96, 50, 85, 32, 42, B2(2, 3), B1(D_PSY), B2(S_ROLL, S_ACID), B2(H_RIFF, H_ODD), B1(3), 0, 0x0023},
    {"TECH TRANCE", 6, 136, 142, 0, 6, 52, 40, 86, 45, 80, 30, 72, B2(0, 2), B2(D_TRANCE, D_TEK), B2(S_TEKR, S_ACID), B2(H_THREE, H_BLIP), B1(1), 0x4084, 0x0425},
    {"EUROTRANCE", 6, 138, 144, 0, 2, 98, 82, 70, 0, 40, 5, 66, B2(0, 4), B1(D_TRANCE), B2(S_OFF, S_GAL), B2(H_EUPH, H_THREE), B2(3, 1), 0x0081, 0x0021},
    {"DARKPSY", 7, 148, 168, 0, 7, 26, 14, 94, 80, 96, 55, 40, B1(2), B1(D_PSY), B1(S_ROLL), B2(H_ODD, H_BLIP), 0, 0x1008, 0x4D24},
    {"BALEARIC", 1, 116, 126, 4, 1, 82, 96, 72, 0, 50, 15, 60, B2(4, 6), B2(D_HOUSE, D_TRANCE), B2(S_OFF, S_SUST), B2(H_ISLE, H_LONG), B2(0, 2), 0x2003, 0x2048},
    /* bass */
    {"DUBSTEP", 11}, {"TRAP", 12}, {"FUTURE BASS", 10}, {"DRUM AND BASS", 13}, {"UK GARAGE", 14}, {"BREAKBEAT", 18},
    {"JUNGLE", 13, 160, 170, 4, 5, 34, 74, 46, 25, 62, 30, 34, B2(0, 1), B2(D_BREAKS, D_DNB), B2(S_SUST, S_REESE), B2(H_CALL, H_LONG), B1(0), 0x0040, 0x1090},
    {"LIQUID", 13, 172, 176, 0, 5, 74, 98, 66, 0, 42, 15, 44, B3(0, 4, 1), B1(D_DNB), B2(S_SUST, S_REESE), B2(H_LONG, H_ROLL), B2(0, 5), 0x2040, 0x2080},
    /* mainstage */
    {"BIG ROOM", 0}, {"ELECTRO HOUSE", 9}, {"SYNTHWAVE", 17},
    {"FUTURE HOUSE", 9, 124, 128, 6, 2, 70, 66, 36, 15, 60, 12, 72, B2(0, 1), B1(D_HOUSE), B2(S_GAR, S_HOUSE), B2(H_CALL, H_THREE), B1(2), 0x0081, 0x0045},
    {"SLAP HOUSE", 1, 122, 126, 0, 2, 88, 58, 26, 5, 48, 5, 78, B2(0, 3), B1(D_HOUSE), B2(S_GAL, S_OFF), B2(H_THREE, H_ISLE), B2(6, 0), 0x0083, 0x0041},
    {"EURODANCE", 0, 134, 146, 0, 2, 98, 82, 40, 0, 35, 3, 60, B2(0, 3), B2(D_HOUSE, D_TRANCE), B2(S_OFF, S_DISCO), B2(H_RIFF, H_EUPH), B2(1, 7), 0x0081, 0x0003},
    {"ITALO DISCO", 17, 112, 124, 0, 1, 84, 82, 70, 10, 50, 5, 40, B2(0, 3), B1(D_DISCO), B1(S_DISCO), B2(H_EUPH, H_CALL), B2(1, 2), 0x0003, 0x0083},
    {"COMPLEXTRO", 9, 126, 131, 0, 2, 72, 60, 52, 20, 92, 35, 66, B2(0, 2), B2(D_ELECTRO, D_BREAKS), B3(S_WOB, S_ODD, S_ACID), B2(H_RIFF, H_ODD), B2(2, 7), 0x0C10, 0x0525},
    /* experiment */
    {"FREE FORM", 23},
    {"GLITCH", 23, 100, 140, 8, 8, 40, 35, 90, 55, 100, 85, 36, 0, B2(D_EXP, D_MINI), B2(S_ODD, S_MINI), B2(H_BLIP, H_ODD), 0, 0x9100, 0x7F24},
    {"IDM", 23, 110, 160, 10, 8, 76, 82, 80, 10, 90, 78, 28, B3(1, 6, 4), B2(D_EXP, D_BREAKS), B2(S_ODD, S_SUST), B2(H_ODD, H_LONG), 0, 0x3140, 0x2990},
    {"BROKEN TECHNO", 23, 126, 140, 4, 6, 18, 46, 70, 85, 92, 70, 50, B2(0, 2), B2(D_EXP, D_BREAKS), B2(S_TEKR, S_MINI), B1(H_BLIP), B1(1), 0xC204, 0x9428},
    {"DRONE", 23, 80, 110, 0, 8, 26, 98, 40, 95, 96, 60, 24, B2(0, 2), B2(D_HALF, D_MINI), B1(S_SUST), B1(H_LONG), B1(0), 0x2020, 0x2208},
    {"NOISE", 23, 110, 150, 0, 8, 55, 50, 62, 90, 100, 70, 48, B1(2), B2(D_EXP, D_HARDT), B2(S_ODD, S_WOB), B1(H_ODD), 0, 0x8C10, 0x9400},
    {"POLYRHYTHM", 23, 116, 136, 0, 7, 40, 55, 98, 70, 78, 100, 40, B2(1, 6), B2(D_EXP, D_TEK), B2(S_ODD, S_TEKR), B2(H_BLIP, H_ODD), 0, 0x1106, 0x2D48},
    {"AMBIENT TECHNO", 5, 100, 118, 4, 7, 62, 98, 72, 45, 80, 55, 34, B3(1, 6, 0), B2(D_MINI, D_TECHNO), B2(S_SUST, S_MINI), B2(H_LONG, H_BLIP), B2(0, 1), 0x2002, 0x2248}};
const char *style_name(int y) { return KIND[y & 63].name; }
static Style yc;                                     /* the kind that is being composed, whole */
static int base_, vamp_, wild_, poly_;
static void kind(int y)
{
    const Kind *k = &KIND[y]; base_ = k->base; yc = ST[base_]; vamp_ = VAMP[base_]; wild_ = WILD[base_]; poly_ = POLY[base_];
    if (!k->lo) return;
    yc.lo = k->lo; yc.hi = k->hi; yc.sw = k->sw; yc.form = (uint8_t)(k->form - 1); yc.leadp = k->leadp; yc.chordp = k->chordp; yc.pluckp = k->pluckp; yc.pump = k->pump; vamp_ = k->vamp; wild_ = k->wild; poly_ = k->poly;
    if (k->mode) yc.mode = k->mode; if (k->drum) yc.drum = k->drum; if (k->bass) yc.bass = k->bass; if (k->hook) yc.hook = k->hook; if (k->crd) yc.crd = k->crd; if (k->kick) yc.kick = k->kick; if (k->tops) yc.tops = k->tops;
    if (yc.half && !(yc.drum & (B2(D_HALF, D_TRAP)))) yc.half = 0;
}
static uint32_t of(const Style *Y, int what)                         /* the instruments a style chooses from */
{
    int y = Y == &yc ? base_ : (int)(Y - ST); uint32_t m = what == 0 ? Y->kick : what == 1 ? Y->snare : what == 2 ? Y->tops : what == 3 ? Y->chord : what == 4 ? Y->pad : what == 5 ? Y->lead : Y->pluck;
    if (Y == &yc && what < 3 && what != 1 && KIND[song.style].lo) return m;      /* (its own choice is the whole choice) */
    return y < 20 ? m | (uint32_t)MORE[y][what] << 8 : m;
}
/* which instrument plays a kind of bass line */
static const uint16_t BASSI[15] = {0x0D41, 0x4110, 0x4841, 0x0141, 0x8504, 0x2208, 0x2008, 0x1C20, 0x4249, 0x4511, 0x4790, 0x0202, 0x4790, 0x5B40, 0xFE28};
static const int8_t SC[7][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}};

/* ---- what the winner is made of ---- */
typedef struct { uint8_t deg, col, inv, push; } Ch;
typedef struct {
    Ch ch[8]; uint8_t span;              /* sixteenths a chord */
    uint8_t vox[3][8];                   /* where its voicings are: full, pad, and as a stack for arpeggios */
} Prog;
typedef struct {
    int prog[2], hook[2], bass[2], arp[2], crd[2], crb, drum[2], tops[2], perc[2], bcls, hcls, dcls, span;
    int score;
} Band;
static const Style *Y, *Z;
static Band bd;
static Prog pg[4];                       /* the drop's, the break's, and both lifted */
static uint8_t th[2][5][32];             /* two themes, each: the call, its answer, a middle, an ending, one thinned out */
static uint8_t thsh[2];                  /* octave, + 1 */
static uint8_t phr[2][4];                /* which of them, two bars each */
static int tonic, lift, stage, bar_, nform, want_bars;
static const uint8_t *form;
/* 000 000 909 is made by hand, in honour of the machine it is named after: raw house as from a bedroom with four boxes in it. A 909 into
 * the red, a bass that walks, an acid line, a square lead that slides and growls. No chords, hardly any space (w_909, autom) */
static int by_hand, noisy;                           /* noisy: the kind NOISE, which has no use for bars and beats (w_noise) */
#define K_NOISE 61
static const uint8_t FORM909[] = {1 | 4 << 4, 6, 2 | 4 << 4, 9, 5 | 4 << 4, 12, 3 | 2 << 4, 5, 5 | 8 << 4, 13, 6 | 4 << 4, 9, 4 | 2 << 4, 9, 5 | 8 << 4, 15, 2 | 4 << 4, 9, 7 | 2 << 4, 6, 0, 0};
static uint32_t tk[MAXBAR >> 5];

static int scale_pc(int deg, int chord) { int d = imod(deg, 7), v = SC[song.mode][d]; if (song.mode == 3 && chord == 4 && d == 6) v = 11; return v; }
static int degnote(int deg, int chord) { return 12 * ((deg - imod(deg, 7)) / 7) + scale_pc(deg, chord); }
static int fixdeg(int d) { int k; for (k = 0; k < 3; k++) { int f = scale_pc(d + 4, d) - scale_pc(d, d); if (imod(f, 12) == 7) return d; d = (d + 5) % 7; } return 0; }
static int chord_pcs(const Ch *c, int *pc)           /* pitch classes over the tonic, the root first */
{
    int d = c->deg, n = 0;
#define DP(x) imod(scale_pc(d + (x), d), 12)
    pc[n++] = DP(0);
    if (c->col == 5) { pc[n++] = DP(4); return n; }
    pc[n++] = c->col == 3 ? DP(1) : c->col == 4 ? DP(3) : DP(2);
    if (c->col == 4 && imod(pc[1] - pc[0], 12) != 5) pc[1] = DP(2);
    if (c->col == 3 && imod(pc[1] - pc[0], 12) != 2) pc[1] = DP(2);
    pc[n++] = DP(4);
    if (c->col == 1) pc[n++] = DP(6);
    if (c->col == 2 && imod(DP(1) - pc[0], 12) == 2) pc[n++] = DP(1);
    return n;
}
static int in_chord(const Ch *c, int p) { int pc[6], n = chord_pcs(c, pc), i; for (i = 0; i < n; i++) if (pc[i] == imod(p, 12)) return 1; return 0; }
static int rubs(const Ch *c, int p) { int pc[6], n = chord_pcs(c, pc), i; for (i = 0; i < n; i++) if (imod(p - pc[i], 12) == 1) return 1; return 0; }
static void get_prog(Prog *p, int idx, int major, int color, int span)
{
    const uint8_t *s = LPROG[(major ? N_PROG : 0) + idx];
    int i;
    for (i = 0; i < 8; i++) {
        p->ch[i].deg = (uint8_t)fixdeg((s[i] & 7) % 7); p->ch[i].col = s[i] >> 3 & 7; p->ch[i].inv = s[i] >> 6 & 1; p->ch[i].push = s[i] >> 7;
        if ((int)(hash32((uint32_t)idx * 8u + (uint32_t)i % 4u) % 100u) >= color) p->ch[i].col = p->ch[i].col == 5 ? 5 : 0; else if (!p->ch[i].col) p->ch[i].col = 1;
        if (p->ch[i].col > 5) p->ch[i].col = 0;
    }
    p->span = (uint8_t)span;
}
static int slot_at(const Prog *p, int bar, int step)     /* the bar within eight */
{
    int s = (bar & 7) * 16 + step, i = s / p->span;
    if (p->span >= 16 && s % p->span >= p->span - 2 && p->ch[(i + 1) & 7].push) i++;
    return i & 7;
}
#define V2DEG(v) (((v) & 31) - 8)
/* how well a tune sits on the chords: its strong and long notes belong to them */
static int hook_fit(const uint8_t *h, const Prog *p)
{
    int b, i, good = 0, all = 1;
    for (b = 0; b < 8; b += 2) for (i = 0; i < 32; i++) {
        int v = h[i] & 31, w, l = 1; const Ch *c;
        if (!v || v == 31) continue;
        while (i + l < 32 && h[i + l] == 31) l++;
        c = &p->ch[slot_at(p, b + (i >> 4), i & 15)];
        w = (i % 8 == 0 ? 4 : i % 4 == 0 ? 3 : i % 2 == 0 ? 2 : 1) + imin(l, 6);
        all += w; v = degnote(V2DEG(v), c->deg);
        good += in_chord(c, v) ? w : rubs(c, v) ? -w : w / 3;
    }
    return good * 100 / all;
}
static uint32_t hook_on(const uint8_t *h) { uint32_t m = 0; int i; for (i = 0; i < 32; i++) if (h[i] && h[i] != 31) m |= 1u << i; return m; }
static uint32_t bass_on(const uint8_t *h) { uint32_t m = 0; int i; for (i = 0; i < 32; i++) if (h[i]) m |= 1u << i; return m; }
static int pop(uint32_t x) { int n = 0; while (x) { x &= x - 1u; n++; } return n; }
#define HOOKP(b, k) LHOOK[(b)->hcls * N_HOOK + (b)->hook[k]]
#define BASSP(b, k) LBASS[(b)->bcls * N_BASS + (b)->bass[k]]
#define DRUMP(b, k) LDRUM[(b)->dcls * N_DRUM + (b)->drum[k]]
static int arpc, crdc, crbc;
static void audition(void)
{
    Band b; Prog p; const uint32_t *d; uint32_t hm, bm; int s = 0, i, t, best, over;
    int major = song.mode > 3;
    b.dcls = pickbit(Q_BAND, Y->drum); b.bcls = pickbit(Q_BAND, P(Q_BAND, 14) ? Z->bass : Y->bass); b.hcls = pickbit(Q_BAND, P(Q_BAND, 22) ? Z->hook : Y->hook);
    if (Y->half && b.bcls == S_ROLL) b.bcls = S_808;
    b.span = P(Q_BAND, Y->slow) ? 32 : P(Q_BAND, 12) ? 8 : 16;
    for (i = 0; i < 2; i++) { b.prog[i] = R(Q_BAND, N_PROG); b.hook[i] = R(Q_BAND, N_HOOK); b.bass[i] = R(Q_BAND, N_BASS); b.arp[i] = R(Q_BAND, N_ARP); b.crd[i] = R(Q_BAND, N_CR); b.drum[i] = R(Q_BAND, N_DRUM); }
    b.crb = R(Q_BAND, N_CR); for (i = 0; i < 2; i++) { b.tops[i] = R(Q_BAND, N_DRUM); b.perc[i] = R(Q_BAND, N_DRUM); }
    get_prog(&p, b.prog[0], major, Y->color, b.span);
    for (i = 0, best = -999, t = b.hook[0]; i < 10; i++) { int k = i ? R(Q_BAND, N_HOOK) : t, f = hook_fit(LHOOK[b.hcls * N_HOOK + k], &p); if (f > best) { best = f; b.hook[0] = k; } }
    s += best * 2;
    d = DRUMP(&b, 0); hm = hook_on(HOOKP(&b, 0)); bm = bass_on(BASSP(&b, 0));
    over = pop(hm & bm); s -= iabs_(over * 100 / imax(1, pop(hm)) - 45) / 2;       /* neither always together nor never */
    if (b.bcls != S_SUST && b.bcls != S_808 && b.bcls != S_REESE) s -= pop(bm & d[0]) * 3; else s += pop(bm & d[0]) * 3;
    s -= pop((d[6] | d[7]) & hm) * 2; s += pop(hm & ~(d[0] | d[1])) * 1;
    s += R(Q_BAND, 40);                              /* taste */
    b.score = s;
    if (s > bd.score) bd = b;
}

/* ---- working the tune out ---- */
static int first_note(const uint8_t *h) { int i; for (i = 0; i < 32; i++) if (h[i] && h[i] != 31) return h[i] & 31; return 15; }
static void ending(uint8_t *h, int to, int run)      /* the last beats lead somewhere */
{
    int i, st = run ? 24 : 26 - R(Q_THEME, 3), v = 0, k, n;
    for (i = st - 1; i >= 0 && !v; i--) if (h[i] && h[i] != 31) v = h[i] & 31;
    if (!v) v = 15;
    if (run) { n = 4; for (i = 0; i < 8; i++) h[24 + i] = 0; for (k = 0; k < n; k++) h[24 + k * 2] = (uint8_t)(iclamp(v + (to - v) * k / n + (k & 1), 2, 26) | (k == 0 ? 32 : 0)); }
    else { for (i = st; i < 32; i++) h[i] = i == st ? (uint8_t)(to | 32) : 31; h[31] = 0; }
}
static void shift_(uint8_t *h, int by, int from, int to) { int i; for (i = from; i < to; i++) if (h[i] && h[i] != 31) h[i] = (uint8_t)(iclamp((h[i] & 31) + by, 1, 28) | (h[i] & 32)); }
static void theme(int w, const uint8_t *a, const uint8_t *other)
{
    static const uint8_t FORMS[7][4] = {{0, 1, 0, 3}, {0, 1, 2, 3}, {0, 0, 2, 3}, {0, 1, 0, 2}, {0, 0, 0, 3}, {0, 2, 0, 3}, {0, 1, 2, 1}};
    static const int8_t SEQ[6] = {1, 2, -1, -2, 3, -3};
    int i, sum = 0, n = 0, hi = 0, m; const uint8_t *f = FORMS[R(Q_THEME, 7)];
    for (i = 0; i < 32; i++) { int k; for (k = 0; k < 5; k++) th[w][k][i] = a[i]; if (a[i] && a[i] != 31) { n++; sum += degnote(V2DEG(a[i]), 0); hi = imax(hi, degnote(V2DEG(a[i]), 0)); } phr[w][i & 3] = f[i & 3]; }
    /* the answer: the same beginning, another end */
    if (P(Q_THEME, 55)) shift_(th[w][1], SEQ[R(Q_THEME, 6)], 16, 32); ending(th[w][1], P(Q_THEME, 60) ? 12 : 10 + R(Q_THEME, 6), P(Q_THEME, 35));
    /* the middle: a sequence of the call, or a new idea, or the call upside down */
    m = R(Q_THEME, 4);
    if (m == 0) shift_(th[w][2], SEQ[R(Q_THEME, 4)] + 1, 0, 32);
    else if (m == 1) { int x = first_note(a); for (i = 0; i < 32; i++) if (a[i] && a[i] != 31) th[w][2][i] = (uint8_t)(iclamp(2 * x - (a[i] & 31) + 2, 4, 24) | (a[i] & 32)); }
    else for (i = 0; i < 32; i++) th[w][2][i] = m == 2 && i < 16 ? a[i] : other[i];
    if (th[w][2][16] == 31 && m == 2) th[w][2][16] = 0;
    /* the ending: home */
    ending(th[w][3], (first_note(a) > 13 ? 15 : 8), P(Q_THEME, 25));
    /* thinned out, for breaks: only what stands on the eighths' places, held */
    { int last = -1; for (i = 0; i < 32; i++) { int v = th[w][4][i]; if (v && v != 31 && (i % 4 == 0 || (last < 0 && i % 2 == 0))) { last = i; th[w][4][i] = (uint8_t)(v & 31); } else th[w][4][i] = last >= 0 && i - last < 12 ? 31 : 0; } }
    m = n ? sum / n + 60 + tonic : 72;                /* into the middle of the keyboard */
    i = 1; while (m < 69 && hi + 60 + tonic + 12 * (i - 1) < 78) { i++; m += 12; } while (m > 80 && i > 0) { i--; m -= 12; }
    thsh[w] = (uint8_t)i;
}

/* ---- chords led by the shortest way ---- */
static int new_vox(const int *n, int c) { int i; if (song.nvox >= MAXVOX) return MAXVOX - 1; song.vox[song.nvox][0] = (int8_t)c; for (i = 0; i < c; i++) song.vox[song.nvox][i + 1] = (int8_t)n[i]; return song.nvox++; }
static void voice_prog(Prog *p, int up, int dense)
{
    int prev = 62 + R(Q_CAST, 5), i, k;
    for (i = 0; i < 8; i++) {
        int pc[6], n = chord_pcs(&p->ch[i], pc), bestc = 9999, note[6] = {0}, full[6], c, base, r;
        if (i >= 4 && p->ch[i].deg == p->ch[i - 4].deg && p->ch[i].col == p->ch[i - 4].col) { for (k = 0; k < 3; k++) p->vox[k][i] = p->vox[k][i - 4]; continue; }
        for (base = 52; base < 68; base++) {         /* close position from each possible lowest note */
            int t[6], j, sum = 0, cost, q = -1;
            for (j = 0; j < n; j++) if (imod(base - tonic - up, 12) == pc[j]) q = j;
            if (q < 0) continue;
            for (j = 0; j < n; j++) { int x = imod(pc[(q + j) % n] + tonic + up - base, 12); t[j] = base + x; }
            for (j = 0; j < n; j++) for (r = j + 1; r < n; r++) if (t[r] < t[j]) { int z = t[j]; t[j] = t[r]; t[r] = z; }
            for (j = 0; j < n; j++) sum += t[j];
            cost = iabs_(sum * 4 / n - prev * 4) * 2 + iabs_(sum / n - 64) * 2;
            for (j = 0; j + 1 < n; j++) if (t[j + 1] - t[j] == 1) cost += 12;
            if (cost < bestc) { bestc = cost; for (j = 0; j < n; j++) note[j] = t[j]; }
        }
        for (k = 0, r = 0; k < n; k++) r += note[k];
        prev = r / n;
        c = 0; full[c++] = 48 + imod(pc[0] + tonic + up, 12); if (full[0] > 55) full[0] -= 12;     /* the root below, the chord, its lowest on top again */
        for (k = 0; k < n && c < 5; k++) full[c++] = note[k];
        if (dense && c < 5) full[c++] = note[0] + 12;
        p->vox[0][i] = (uint8_t)new_vox(full, c);
        { int pad[6]; c = 0; for (k = 0; k < n; k++) pad[c++] = note[k]; if (c < 4) pad[c++] = note[0] + 12; p->vox[1][i] = (uint8_t)new_vox(pad, c); }
        p->vox[2][i] = p->vox[1][i];
    }
}

/* ---- writing down ---- */
static Ev tb[420];
static int ntb;
static void ev(int t, int ch, int in, int how, int note, int vel, int gate)
{
    Ev *e = &tb[ntb];
    if (t < 0 || t >= TPBAR || ntb >= 420 || vel <= 0) return;
    e->t = (uint16_t)t; (void)how; if (ch == C_FX && in == 0) note = 60 + how; e->ci = (uint8_t)(ch | in << 3); e->note = (uint8_t)iclamp(note, 0, 127); e->vel = (uint8_t)(vel & 128 ? vel : iclamp(vel, 1, 127));
    e->gate = (uint8_t)(gate < 1 ? 1 : gate < 200 ? gate : iclamp(gate / 48 + 198, 200, 255));
    ntb++;
}
static void flush(int bar)
{
    int i, j; uint32_t n = song.nev;
    for (i = 1; i < ntb; i++) { Ev e = tb[i]; for (j = i; j > 0 && (tb[j - 1].t > e.t || (tb[j - 1].t == e.t && (tb[j - 1].ci & 7) > (e.ci & 7))); j--) tb[j] = tb[j - 1]; tb[j] = e; }
    for (i = 0; i < ntb && n < MAXEV; i++) { song.ev[n] = tb[i]; song.ev[n].t = (uint16_t)(tb[i].t + bar * TPBAR); n++; }
    song.nev = n; ntb = 0;
}

/* ---- the plan of eight bars ---- */
enum { L_KICK = 1, L_SNARE = 2, L_HAT = 4, L_OPEN = 8, L_RIDE = 16, L_PERC = 32, L_GHOST = 64, L_BASS = 128, L_CHORD = 256, L_LEAD = 512, L_PLUCK = 1024, L_HARM = 2048, L_PERC2 = 4096 };
#define L_DRUMS (L_KICK | L_SNARE | L_HAT | L_OPEN | L_PERC | L_GHOST)
typedef struct {
    int type, energy, twist, first, len, at, sec, nth;           /* the section; at: this part's first bar in it; nth: which drop */
    int mask, cast, th, prog, up, oct, bassv, drumv, crv, arpv, half, pad, thin, sil, fill, stop, plen, edit, topv, percv;
} Part;
static Part pt_;
static int plen_, alen_;             /* how long the percussion and the arpeggio are, in sixteenths */
static int intro_[7], drops, keyup, lead_ok, chord_ok, pluck_ok, perc_[2], sig, drop_style;
static int drop_layers(int energy)
{
    int m = L_DRUMS | L_BASS;
    if (lead_ok) m |= L_LEAD; if (chord_ok) m |= L_CHORD; if (pluck_ok) m |= L_PLUCK;
    if (!lead_ok + !chord_ok + !pluck_ok > 1) m |= pluck_ok ? L_CHORD : L_PLUCK;      /* two of the three at least */
    if (energy > 13) m |= L_RIDE;
    return m;
}
EM_SLOW static void plan(int s, int at, int plen)
{
    const Sec *q = &song.sec[s]; Part *p = &pt_; int k = at / 8, last = at + plen >= q->bars, i, op;
    static int prevm, prevt;
    p->type = q->type; p->energy = q->energy; p->twist = q->twist; p->first = SEC_AT(q); p->len = q->bars; p->at = at; p->sec = s; p->plen = plen;
    p->cast = 0; p->th = 0; p->prog = 0; p->up = keyup; p->oct = 0; p->bassv = 0; p->drumv = 0; p->crv = 0; p->arpv = k & 1; p->half = Y->half; p->pad = 0; p->thin = 0; p->sil = 0; p->fill = P(Q_PLAN, Y->fill) || last; p->stop = 0;
    if (s == 0 && at == 0) { drops = 0; prevm = 0; prevt = 0; }
    if (q->type == T_DROP && at == 0) drops++;
    p->nth = drops;
    switch (q->type) {
    case T_INTRO:                                    /* one after the other, in an order this song has */
        p->mask = 0; for (i = 0; i <= imin(6, 1 + (at + plen) / 4 + (s ? 2 : 0)); i++) p->mask |= intro_[i];
        if (sig && at < 8) { p->mask = L_PLUCK | (at >= 4 ? L_CHORD : 0); p->pad = 1; }
        break;
    case T_GROOVE:
        p->mask = L_KICK | L_HAT | L_SNARE | L_BASS | (k ? L_OPEN | L_GHOST : 0) | (p->energy > 7 ? L_PERC : 0);
        i = R(Q_PLAN, 4); p->mask |= i == 0 ? L_CHORD : i == 1 ? L_PLUCK : i == 2 ? L_CHORD | L_PLUCK : L_PERC | L_PERC2;
        if (last && P(Q_PLAN, 30)) p->mask &= ~L_BASS;
        if (p->twist == 1) p->mask |= L_LEAD; if (p->twist == 5) p->bassv = 1; if (p->twist == 3) p->mask &= ~(L_CHORD | L_SNARE);
        break;
    case T_BREAK:
        p->pad = 1; p->prog = 1; p->th = P(Q_PLAN, 45); p->mask = L_CHORD; p->fill = 0;
        if (p->twist == 7 && at == 0) { p->mask = P(Q_PLAN, 50) ? L_LEAD : L_PLUCK; p->thin = p->mask == L_LEAD; }
        else { if (at || plen >= p->len || P(Q_PLAN, 60)) p->mask |= P(Q_PLAN, 60) ? L_LEAD : L_PLUCK; p->thin = P(Q_PLAN, 60); if (at >= 8) p->mask |= L_PLUCK | (P(Q_PLAN, 40) ? L_HAT : 0) | (P(Q_PLAN, 35) ? L_BASS : 0); }
        if (P(Q_PLAN, 25)) p->mask |= L_PERC;
        if (at >= 8 && P(Q_PLAN, 30)) p->mask |= L_SNARE, p->half = 1;
        break;
    case T_BUILD:
        p->mask = L_CHORD | L_SNARE; p->prog = P(Q_PLAN, 60); if (lead_ok ? P(Q_PLAN, 55) : 0) p->mask |= L_LEAD; else p->mask |= L_PLUCK;
        if (P(Q_PLAN, 45)) p->mask |= L_KICK; if (P(Q_PLAN, 50)) p->mask |= L_HAT;
        p->fill = 0; if (last) p->sil = 1 + R(Q_PLAN, 4);     /* the breath before the drop, in beats */
        break;
    case T_DROP:
        p->mask = drop_layers(p->energy);
        if (drop_style == 1 && k == 0) p->mask &= ~(L_CHORD | L_PLUCK);      /* begins bare, then opens up */
        if (drop_style == 2) p->mask &= k & 1 ? ~L_LEAD : ~L_PLUCK;          /* tune and arpeggio take turns */
        if (drop_style == 3 && k == 0) p->mask &= ~L_OPEN;
        if (p->nth > 1) { p->cast = p->twist == 1 || P(Q_PLAN, 35); if (P(Q_PLAN, 30)) p->mask |= L_HARM; p->drumv = P(Q_PLAN, 45); }
        if (p->twist == 5) { p->bassv = 1; p->cast = 1; } if (p->twist == 2) p->half = !Y->half; if (p->twist == 3) p->mask &= ~(L_CHORD | L_LEAD), p->mask |= L_PLUCK;
        if (p->twist == 4 && at == 0) { keyup = lift; p->up = lift; }
        if (p->twist == 6) { p->mask = L_KICK | L_SNARE | L_BASS | L_HAT; p->stop = 1; }
        if (last && p->len >= 16 && p->nth > 1) p->mask |= L_HARM | L_RIDE;
        break;
    case T_BRIDGE:
        p->prog = 1; p->th = 1; p->cast = 1; p->mask = L_KICK | L_HAT | L_BASS | (P(Q_PLAN, 60) ? L_CHORD : L_PLUCK) | (at ? L_LEAD | L_SNARE : 0) | L_PERC; p->bassv = 1; p->thin = P(Q_PLAN, 40);
        if (p->twist == 2) p->half = !Y->half; if (p->twist == 3) p->mask &= ~(L_KICK | L_BASS);
        break;
    default:
        p->mask = L_DRUMS | L_BASS; for (i = 6; i >= imax(1, 6 - (at + plen) / 4); i--) p->mask &= ~intro_[i]; p->mask |= intro_[0]; if (at == 0 && p->len > 8) p->mask |= L_PLUCK;
        p->fill = !last; break;
    }
    if (Y->form >= 5 && (p->type == T_GROOVE || p->type == T_DROP) && !by_hand && prevt && prevt != T_BREAK && prevt != T_BUILD) {
        static const int W_[9] = {L_PERC, L_PERC2, L_OPEN, L_RIDE, L_PLUCK, L_CHORD, L_SNARE, L_LEAD, L_GHOST}; int n = 1 + R(Q_PLAN, 2);      /* one thing comes or goes, now and then two: no walls, a slow change */
        p->mask = prevm | L_KICK | L_BASS; while (n--) p->mask ^= W_[R(Q_PLAN, 9)];
        if (P(Q_PLAN, 10)) p->mask ^= P(Q_PLAN, 50) ? L_KICK : L_BASS;
        if (!(p->mask & (L_PLUCK | L_CHORD | L_LEAD))) p->mask |= L_PLUCK;
        if (p->type == T_DROP) p->mask |= L_KICK | L_BASS | L_HAT;
    }
    if (p->type == prevt && p->mask == prevm && p->type != T_BUILD) {      /* never the same eight bars twice */
        op = R(Q_PLAN, 6);
        if (op == 0) p->mask ^= L_RIDE; else if (op == 1) p->mask ^= L_PLUCK; else if (op == 2) p->drumv ^= 1; else if (op == 3) p->mask ^= L_PERC2; else if (op == 4) p->oct = 1; else p->crv ^= 1;
    } else if (at) { if (P(Q_PLAN, 35)) p->crv = 1; if (P(Q_PLAN, 25)) p->mask ^= L_PERC2; if (P(Q_PLAN, 20)) p->drumv ^= 1; }
    if (by_hand) {
        p->mask = L_KICK; p->edit = 0;
        p->pad = p->prog = p->cast = p->bassv = p->drumv = p->crv = p->thin = p->oct = p->half = p->arpv = 0;
    }
    song.sec[s].up = (uint8_t)p->up;
    prevm = p->mask; prevt = p->type;
    p->topv = P(Q_PLAN, at ? 45 : 25); p->percv = P(Q_PLAN, 45);
    p->edit = 0; if ((p->type == T_DROP || p->type == T_GROOVE || p->type == T_BRIDGE) && !p->stop && P(Q_PLAN, last ? 22 : 42)) p->edit = 1 + R(Q_PLAN, 5);
}
/* what a hand at the desk would do in the last bar: 1 the first beat again and again, 2 the same ever shorter, 3 the drums away,
 * 4 the lows away for two bars (w_mix), 5 a breath */
static void edit(int e)
{
    int i, j, n = ntb, k; Ev o[64];
    if (e == 1 || e == 2) {
        for (i = j = k = 0; i < n; i++) { int c = tb[i].ci & 7, mel = c >= C_BASS && c <= C_PLUCK; if (mel) { if (tb[i].t < 48 && k < 64) { o[k] = tb[i]; if (o[k].gate > 46) o[k].gate = 46; k++; } } else tb[j++] = tb[i]; }
        if (!k) return;
        ntb = j;
        for (i = 0; i < 16; i++) { int len = e == 1 ? 48 : i < 2 ? 48 : i < 4 ? 24 : 12, at = e == 1 ? i * 48 : i < 2 ? i * 48 : i < 4 ? 96 + (i - 2) * 24 : 144 + (i - 4) * 12; if (at >= TPBAR) break; for (j = 0; j < k; j++) if (o[j].t < len) { Ev q = o[j]; q.t = (uint16_t)(q.t + at); if (q.gate > len - q.t % 48) q.gate = (uint8_t)imax(4, len - o[j].t - 1); if (ntb < 420) tb[ntb++] = q; } }
    } else if (e == 3 || e == 5) {
        for (i = j = 0; i < n; i++) { int c = tb[i].ci & 7; if (e == 3 ? !(c <= C_TOPS && tb[i].t >= 48 && (c != C_SNARE || tb[i].t < 144)) : tb[i].t < 144 || c == C_FX) tb[j++] = tb[i]; }
        ntb = j;
    }
}

/* ---- a bar of each ---- */
#define T16(s) ((s) * 12)
static int hum(int v, int by) { return v + R(Q_NOTE, 2 * by + 1) - by; }
static void w_drums(int b, int lastbar)              /* b: the bar in the part */
{
    const Part *p = &pt_; const uint32_t *dk = DRUMP(&bd, p->drumv), *dt = LDRUM[bd.dcls * N_DRUM + bd.tops[p->topv]], *dp = LDRUM[bd.dcls * N_DRUM + bd.perc[p->percv]], d[9] = {dk[0], dk[1], dk[2], dt[3], dt[4], dt[5], dp[6], dp[7], dt[8]}; int i, bb = b & 1, end = TPBAR, inK = song.inst[p->cast][C_KICK], inS = song.inst[p->cast][C_SNARE], inT = song.inst[p->cast][C_TOPS], kn, e = p->energy;
    int fillbar = p->fill && lastbar, frm = fillbar ? 16 - 4 * (1 + R(Q_DRUM, p->at + p->plen >= p->len ? 4 : 2)) : 16;
    const uint16_t *f = LFILL[R(Q_DRUM, N_FILL)]; uint32_t k0, s0, half = LDRUM[D_HALF * N_DRUM + bd.drum[1]][0];
    int vs = e < 6 ? 84 : 104, silent = p->sil && lastbar ? TPBAR - p->sil * 24 : TPBAR;
    kn = 28 + imod(tonic + p->up - 28, 12); if (kn > 36) kn -= 5;
    k0 = d[0] >> (bb * 16); s0 = d[1] >> (bb * 16);
    if (p->half && !Y->half) { k0 = half >> (bb * 16); s0 = 1u << 8; } else if (!p->half && Y->half) { k0 = 0x1111u; s0 = 0x1010u; }
    if (p->type == T_BUILD) {
        int tot = p->len, at = p->at + b, left = tot - at, div, v;
        if (p->mask & L_KICK && left > 2) for (i = 0; i < 16; i += 4) ev(T16(i), C_KICK, inK, 0, kn, 104, 24);
        div = left > tot * 3 / 4 ? 48 : left > tot / 2 ? 24 : left > 1 ? 12 : 6;
        for (i = 0; i < silent; i += i >= 96 && left == 2 && P(Q_DRUM, 30) ? imax(6, div / 2) : div) { int pr = (at * TPBAR + i) * 100 / (tot * TPBAR); v = 40 + pr * 70 / 100; ev(i, C_SNARE, inS, 0, 60 + (div <= 12 ? pr * pr * 10 / 10000 : 0), i % 48 ? v - 16 : v, 10); }
        if (p->mask & L_HAT) for (i = 0; i < silent; i += 24) ev(i + (i + 24 < silent ? 0 : 0), C_TOPS, inT, 0, i % 48 ? K_OPEN : K_CLOSED, 60 + at * 40 / tot, 12);
        return;
    }
    if (p->stop && lastbar) end = 96;
    for (i = 0; i < 16; i++) {
        int t = T16(i), ac = (int)(d[8] >> (bb * 16 + i) & 1u); uint32_t m = 1u << (bb * 16 + i);
        if (t >= end) break;
        if (i >= frm) {                              /* a fill */
            if (p->mask & L_KICK && f[0] >> i & 1) ev(t, C_KICK, inK, 0, kn, 104, 24);
            if (f[1] >> i & 1) ev(t, C_SNARE, inS, 0, 60 + (i & 3 ? 1 : 0), hum(62 + i * 3, 6), 10);
            if (f[2] >> i & 1) ev(t, C_TOPS, inT, 0, K_P1, hum(88, 8), 5); if (f[3] >> i & 1) ev(t, C_TOPS, inT, 0, K_P2, hum(92, 8), 6);
            continue;
        }
        if (p->mask & L_KICK && k0 >> i & 1) ev(t, C_KICK, inK, 0, kn, i & 3 ? 96 : 112, 24);
        if (p->mask & L_SNARE && s0 >> i & 1) ev(t, C_SNARE, inS, 0, 60, vs + (i > 8 ? 4 : 0), 24);
        if (p->mask & L_GHOST && e > 5 && d[2] & m && !(k0 >> i & 1)) ev(t, C_SNARE, bd.dcls == D_DNB || bd.dcls == D_BREAKS ? inS : 4, 0, 60, hum(38, 8), 12);
        if (p->mask & L_HAT && d[3] & m) {
            int v = hum(ac ? 92 : i & 1 ? 52 : 70, 5);
            if (P(Q_DRUM, Y->hats * (i > 7 ? 14 : 7) / 100)) { int n = R(Q_DRUM, 3), k, st = n == 0 ? 6 : n == 1 ? 4 : 3, c = n == 0 ? 2 : n == 1 ? 3 : 4; if (Y->hats > 30 && P(Q_DRUM, 50)) c *= 2; for (k = 0; k < c; k++) ev(t + k * st, C_TOPS, inT, 0, K_CLOSED, v - (c - k) * 4, 3); }
            else ev(t, C_TOPS, inT, 0, K_CLOSED, v, 6);
        }
        if (p->mask & L_OPEN && d[4] & m) ev(t, C_TOPS, inT, 0, K_OPEN, hum(86, 4), 12);
        if (p->mask & L_RIDE && i % 4 == (bd.dcls == D_TECHNO || bd.dcls == D_TRANCE ? 2 : 0)) ev(t, C_TOPS, inT, 0, K_RIDE, hum(80, 5), 24);
        if (p->mask & L_PERC2 && d[5] & m) ev(t, C_TOPS, inT, 0, i % 4 == 2 && Y->sw < 10 ? K_TAMB : K_SHAKER, hum(i & 1 ? 54 : 76, 6), 8);
        if (p->mask & L_PERC && d[6] >> ((bar_ * 16 + i) % plen_) & 1) ev(t, C_TOPS, inT, 0, K_P1, hum(ac ? 84 : 66, 8), perc_[0]);
        if (p->mask & (e > 6 ? L_PERC : L_PERC2) && d[7] >> ((bar_ * 16 + i) % plen_) & 1) ev(t, C_TOPS, inT, 0, K_P2, hum(68, 8), perc_[1]);
    }
}
static void w_bass(const Prog *g, int b, int lastbar)
{
    static const uint8_t BL[8] = {1, 2, 3, 4, 6, 8, 12, 16}; static const int8_t IV[10] = {0, 0, 7, 12, 0, 0, 0, 0, 19, -5};
    const Part *p = &pt_; int v = p->bassv, i, bb = b & 1, in = song.inst[v][C_BASS], lim = p->fill && lastbar ? 14 : p->stop && lastbar ? 8 : 16;
    const uint8_t *h = BASSP(&bd, v ^ (p->plen >= 8 && (b & 7) >= 6 && !v && (bd.bass[1] & 1)));
    if (p->type == T_BREAK) {                        /* only long roots */
        for (i = 0; i < 16; i += g->span < 16 ? 8 : 16) { const Ch *c = &g->ch[slot_at(g, p->at + b, i)]; if (g->span == 32 && (p->at + b) & 1) break; ev(T16(i), C_BASS, song.inst[0][C_BASS] == 1 ? 1 : song.inst[1][C_BASS], 0, 31 + imod(tonic + p->up + scale_pc(c->deg, c->deg) - 31, 12), 80, g->span * 12 - 6); }
        return;
    }
    for (i = 0; i < lim; i++) {
        int x = h[bb * 16 + i], t = x & 15, sl = slot_at(g, p->at + b, i), len, n, r, how = 0; const Ch *c = &g->ch[sl], *nx = &g->ch[(sl + 1) & 7];
        if (!x) continue;
        r = 31 + imod(tonic + p->up + scale_pc(c->deg, c->deg) - 31, 12);
        n = r + IV[t % 10];
        if (t == 4) n = r + imod(scale_pc(c->deg + 2, c->deg) - scale_pc(c->deg, c->deg), 12);
        if (t == 5) n = r + imod(scale_pc(c->deg + 6, c->deg) - scale_pc(c->deg, c->deg), 12) - 12;
        if (t == 7) n = r + imod(scale_pc(c->deg + 3, c->deg) - scale_pc(c->deg, c->deg), 12);
        if (t == 6) { int z = 31 + imod(tonic + p->up + scale_pc(nx->deg, nx->deg) - 31, 12); n = z + (z > r ? -2 : 2); }
        if (n < 28) n += 12;
        if (c->inv && t == 1 && i == 0 && Y->color > 30) n = r + imod(scale_pc(c->deg + 2, c->deg) - scale_pc(c->deg, c->deg), 12);
        len = BL[x >> 5] * 12;
        if (T16(i) + len > lim * 12 && lim < 16) len = lim * 12 - T16(i);
        if (bd.bcls == S_WOB) how = (int)((hash32((uint32_t)(bd.bass[v] * 64 + bb * 16 + i)) >> 3) & 3u);
        ev(T16(i), C_BASS, in, how, n, (hum(i % 4 == 0 ? 104 : i & 1 ? 86 : 96, 4) & 127) | (x & 16 ? 128 : 0), x & 16 || (i + 1 < 16 && h[(bb * 16 + i + BL[x >> 5]) & 31] & 16) ? len + 3 : len - 2);
    }
}
static void w_chords(const Prog *g, int b, int lastbar)
{
    const Part *p = &pt_; int i, bb = b & 1, in = song.inst[p->cast][C_CHORD], end = p->sil && lastbar ? 16 - p->sil * 2 : p->stop && lastbar ? 8 : 16;
    const uint8_t *r = LCR[(p->pad ? crbc : crdc) * N_CR + (p->pad ? bd.crb : bd.crd[p->crv])];
    if (p->pad && p->type != T_BUILD) {              /* long ones, tied over the bar where the chord stays */
        int sp = g->span;
        in = song.inst[1][C_CHORD];
        if (crbc == 0 || p->at < 8) { for (i = 0; i < 16; i += imin(sp, 16)) { if (sp == 32 && (p->at + b) & 1) break; ev(T16(i), C_CHORD, in, 0, g->vox[1][slot_at(g, p->at + b, i)], hum(88, 3), sp * 12 - 2); } return; }
    }
    if (p->type == T_BUILD) {                        /* ever closer together */
        int st = p->at + b < p->len / 2 ? 8 : p->at + b < p->len - 2 ? 4 : 2;
        for (i = 0; i < end; i += st) ev(T16(i), C_CHORD, song.inst[0][C_CHORD], 0, g->vox[0][slot_at(g, p->at + b, i)], hum(84, 3), st * 12 - 6);
        return;
    }
    for (i = 0; i < end; i++) {
        int k = bb * 16 + i, x = r[k >> 2] >> ((k & 3) * 2) & 3, l = 1;
        if (!(x & 1)) continue;
        while (i + l < 16 && (r[(k + l) >> 2] >> (((k + l) & 3) * 2) & 3) == 2) l++;
        if (l == 1 && crdc == 7) l = 2;
        ev(T16(i), C_CHORD, in, 0, g->vox[0][slot_at(g, p->at + b, i)], hum(x == 3 ? 106 : 88, 4), l * 12 - (l > 1 ? 4 : 3));
    }
}
static int tune_note(const Prog *g, int bar, int i, int v, int len, int w)
{
    const Ch *c = &g->ch[slot_at(g, bar, i)]; int d = V2DEG(v), n = degnote(d, c->deg), k;
    if ((i % 4 == 0 || len >= 4) && !in_chord(c, n)) for (k = 1; k < 3; k++) { if (in_chord(c, degnote(d - k, c->deg))) { n = degnote(d - k, c->deg); break; } if (in_chord(c, degnote(d + k, c->deg))) { n = degnote(d + k, c->deg); break; } }
    else if (rubs(c, n) && len > 1) n = degnote(d - 1, c->deg);
    return n + 60 + tonic + pt_.up + 12 * (thsh[w] - 1);
}
static void w_lead(const Prog *g, int b, int lastbar)
{
    const Part *p = &pt_; int bar = p->at + b, w = p->th, u = phr[w][(bar >> 1) & 3], i, bb = b & 1, in = song.inst[p->cast][C_LEAD], end = p->sil && lastbar ? 16 - p->sil * 2 : p->stop && lastbar ? 8 : 16, prev = -1;
    const uint8_t *h;
    if (p->thin) u = 4;
    if (p->type == T_BUILD) u = 0;
    if (p->type == T_GROOVE && (bar >> 1) & 1) return;       /* only hints at it */
    h = th[w][u];
    for (i = 0; i < end; i++) {
        int v = h[bb * 16 + i], l = 1, n, vel;
        if (!v || v == 31) continue;
        while (i + l < 16 && h[bb * 16 + i + l] == 31) l++;
        if (i + l == 16 && bb == 0) while (l < 24 && h[i + l] == 31 && i + l < 32) l++;
        n = tune_note(g, bar, i, v & 31, l, w) + 12 * p->oct; while (n > 91) n -= 12;
        if (p->type == T_BUILD && bar >= p->len - 2 && i >= 8) l = 1;
        vel = hum(v & 32 ? 108 : 92, 4);
        ev(T16(i), C_LEAD, in, n & 3, n, vel, l * 12 - (l > 1 ? 3 : 2));
        if ((p->mask & L_HARM) && (l > 1 || i % 4 == 0)) {     /* a second voice in thirds and sixths, from the chord */
            const Ch *c = &g->ch[slot_at(g, bar, i)]; int m; for (m = n - 3; m > n - 10; m--) if (in_chord(c, m - tonic - p->up)) { ev(T16(i), C_LEAD, in, m & 3, m, (vel - 14) | 128, l * 12 - 3); break; }
        }
        prev = n;
    }
    (void)prev;
}
static void w_pluck(const Prog *g, int b, int lastbar)
{
    const Part *p = &pt_; int bar = p->at + b, i, bb = b & 1, in = song.inst[p->cast][C_PLUCK], end = p->sil && lastbar ? 16 - p->sil * 2 : p->stop && lastbar ? 8 : 16;
    const uint8_t *a = LARP[arpc * N_ARP + bd.arp[p->arpv]]; uint32_t hm = (p->mask & L_LEAD) && !p->thin ? hook_on(th[p->th][phr[p->th][(bar >> 1) & 3]]) : 0;
    for (i = 0; i < end; i++) {
        int k = alen_ < 32 ? (bar * 16 + i) % alen_ : bb * 16 + i, x = a[k >> 1] >> ((k & 1) * 4) & 15, n, l; const int8_t *v;
        if (!x) continue;
        if ((hm >> (bb * 16 + i) & 1u) && i % 4 && p->type == T_DROP) continue;      /* makes room for the tune */
        v = song.vox[g->vox[2][slot_at(g, bar, i)]]; l = v[0] > 3 && v[4] == v[1] + 12 ? 3 : v[0];
        n = v[1 + (x - 1) % l] + 12 * ((x - 1) / l) + (p->pad || drop_style == 1 ? 0 : 0);
        while (n > 88) n -= 12; while (n < 42) n += 12;
        ev(T16(i), C_PLUCK, in, 0, n, hum(i % 4 == 0 ? 96 : i & 1 ? 70 : 82, 6), 10);
    }
}
static void w_fx(int b, int lastbar)
{
    const Part *p = &pt_; int at = p->at + b, left = p->len - at, nx = p->sec + 1 < song.nsec ? song.sec[p->sec + 1].type : 0, i;
    if (at == 0) {
        if (p->type == T_DROP) { ev(0, C_FX, 2, 0, 60, 112, 200); ev(0, C_FX, P(Q_PLAN, 70) ? 4 : 8, 0, 36, 108, 200); if (P(Q_PLAN, 45)) ev(48, C_FX, 5, 0, 60, 84, 2 * TPBAR); }
        else if (p->type == T_BREAK) { ev(0, C_FX, 4, 0, 36, 104, 200); ev(0, C_FX, 5, 0, 60, 92, 3 * TPBAR); }
        else if (p->first && p->type != T_BUILD) ev(0, C_FX, 2, 0, 60, 92, 200);
    } else if (b == 0 && p->type == T_DROP) ev(0, C_FX, 2, 0, 60, 88, 200);
    if (p->type == T_BUILD) {
        if (at == 0) ev(0, C_FX, 0, R(Q_PLAN, 3) == 0 ? 1 + R(Q_PLAN, 2) : 0, 60, 104, p->len * TPBAR - 30);
        if (left == imin(4, p->len) && P(Q_PLAN, 55)) ev(0, C_FX, 1, 0, 60 + imod(tonic + p->up, 12), 92, left * TPBAR - (p->sil + 1) * 24);
        if (left == 1 && p->sil && P(Q_PLAN, 45)) ev(TPBAR - 48, C_FX, 7, 0, 55 + imod(tonic, 7), 104, 20);
    } else if (left == 1 && nx && nx != T_BUILD && (nx == T_DROP || P(Q_PLAN, 65))) ev(P(Q_PLAN, 50) ? 0 : 96, C_FX, 3, 0, 60, 88, P(Q_PLAN, 1) ? 90 : 96);
    if (p->type == T_DROP && Y->perc & 0x10 && lastbar && P(Q_PLAN, 40)) for (i = 0; i < 2; i++) ev(24 + 96 * i, C_FX, 6, 0, 60, 70, 40);
    if (p->type == T_DROP && (base_ == 0 || base_ == 9 || base_ == 15) && (b & 3) == 3 && P(Q_PLAN, 35)) ev(120, C_FX, 7, 0, 57, 84, 20);
}
/* ---- the hands on the knobs: for the part that is written, a curve for each knob of each channel ---- */
static uint8_t cur[NCH];                             /* where each filter was left */
#define CV(x, y, sh_, ra) (Cv){(uint8_t)iclamp(x, 0, 255), (uint8_t)iclamp(y, 0, 255), (uint8_t)((sh_) | (ra) << 4)}
static int Rr(int a, int b) { return a + R(Q_MIX, b - a + 1); }
EM_SLOW static void autom(void)
{
    static const uint8_t LO[8] = {0, 66, 84, 80, 96, 104, 76, 58}, HI[8] = {0, 120, 144, 158, 176, 166, 156, 132}, SLOW[4] = {T_PART, T_PART, T_4BAR, T_2BAR}, FAST[8] = {T_BEAT, T_DOT8, T_8TH, T_HALF, T_DOT4, T_BAR, T_TRIP, T_16TH}, HOLD[5] = {T_BEAT, T_8TH, T_HALF, T_DOT8, T_16TH};
    const Part *p = &pt_; Auto *A = &song.part[song.npart < MAXPART - 1 ? song.npart++ : MAXPART - 1]; int k, j, w = wild_, ty = p->type, u0 = p->at * 100 / p->len, u1 = (p->at + p->plen) * 100 / p->len, last = u1 >= 100;
    static const uint8_t DEF[NPAR] = {128, 128, 200, 0, 128, 0, 128, 0};
    A->bar = (uint16_t)bar_; A->bars = (uint8_t)p->plen;
    for (k = 0; k < NCH; k++) for (j = 0; j < NPAR; j++) A->c[k][j] = CV(DEF[j], DEF[j], 0, 0);
#define C(ch, par) A->c[ch][par]
#define MIXU(a, b, u) ((a) + ((b) - (a)) * (u) / 100)
    for (k = C_BASS; k <= C_PLUCK; k++) {
        int lo = LO[ty] + (k == C_BASS ? 12 : 0), hi = HI[ty] - (k == C_BASS ? 14 : 0), from = iclamp(cur[k], lo, hi), to, g = R(Q_MIX, 100), wi = k == C_BASS ? w * 3 / 4 : w;
        if (ty == T_DROP && p->at == 0) from = Rr(120, 146);
        to = Rr(lo, hi); if (iabs_(to - from) < 22) to = from > (lo + hi) / 2 ? lo : hi;
        if (ty == T_BUILD) { from = iclamp(MIXU(lo, hi, u0), 0, 255); to = MIXU(lo, hi, u1); g = 0; }
        if (ty == T_OUTRO) { from = MIXU(hi, lo, u0); to = MIXU(hi, lo, u1); g = 0; }
        if (g < 46) { C(k, P_CUT) = CV(from, to, P(Q_MIX, 60) ? S_LIN : P(Q_MIX, 50) ? S_IN : S_OUT, 0); cur[k] = (uint8_t)to; }
        else if (g < 64) { C(k, P_CUT) = CV(from, to, S_TRI, SLOW[R(Q_MIX, 4)]); cur[k] = (uint8_t)from; }
        else if (g < 76) { C(k, P_CUT) = CV(from, hi, S_LATE, 0); cur[k] = (uint8_t)from; }
        else if (g < 88 && P(Q_MIX, wi)) { C(k, P_CUT) = CV(lo, hi, S_STEP, HOLD[R(Q_MIX, 5)]); cur[k] = (uint8_t)((lo + hi) / 2); }
        else if (P(Q_MIX, wi)) { C(k, P_CUT) = CV(lo, hi, S_FALL, P(Q_MIX, 50) ? T_BAR : T_HALF); cur[k] = (uint8_t)((lo + hi) / 2); }
        else { C(k, P_CUT) = CV(from, to, S_SIN, T_8BAR); cur[k] = (uint8_t)from; }
        if (P(Q_MIX, wi / 2)) { static const uint8_t SH[5] = {S_SIN, S_STEP, S_TRI, S_SQ, S_FALL}; int d = Rr(14, 20 + wi / 2); C(k, P_WOB) = CV(128 - d, 128 + d, SH[R(Q_MIX, 5)], FAST[R(Q_MIX, 8)]); }
        if (P(Q_MIX, wi * 2 / 3)) { int a = Rr(0, 90), b = Rr(40, k == C_BASS ? 190 : 150); C(k, P_RES) = CV(a, b, P(Q_MIX, 70) ? S_LIN : S_TRI, SLOW[R(Q_MIX, 4)]); }
        if (P(Q_MIX, wi * 2 / 3)) { int a = Rr(84, 128), b = Rr(118, k == C_BASS ? 156 : 184); if (P(Q_MIX, 50)) { int z = a; a = b; b = z; } C(k, P_DEC) = CV(a, b, P(Q_MIX, 60) ? S_LIN : P(Q_MIX, 50) ? S_TRI : S_STEP, P(Q_MIX, 60) ? T_PART : T_BAR); }
        if (P(Q_MIX, wi / 2)) C(k, P_DRV) = CV(Rr(0, 40), Rr(20, k == C_BASS ? 90 : 130), P(Q_MIX, 60) ? S_IN : S_TRI, T_PART);
        if (P(Q_MIX, wi * 2 / 3)) C(k, P_TON) = CV(Rr(78, 130), Rr(124, 196), P(Q_MIX, 50) ? S_LIN : P(Q_MIX, 50) ? S_TRI : S_STEP, P(Q_MIX, 50) ? T_PART : P(Q_MIX, 50) ? T_4BAR : T_BEAT);
        if (k != C_BASS && P(Q_MIX, 34)) C(k, P_ECHO) = P(Q_MIX, 65) ? CV(0, Rr(110, 230), S_LATE, 0) : CV(Rr(0, 50), Rr(60, 170), S_TRI, SLOW[R(Q_MIX, 4)]);
    }
    /* the drums' knobs */
    if (P(Q_MIX, w * 3 / 4)) { int a = Rr(56, 100), b = Rr(120, 150); if (P(Q_MIX, 35)) { int z = a; a = b; b = z; } C(C_TOPS, P_DEC) = CV(a, b, P(Q_MIX, 60) ? S_LIN : S_TRI, P(Q_MIX, 60) ? T_PART : SLOW[R(Q_MIX, 4)]); }
    if (P(Q_MIX, w / 3)) C(C_TOPS, P_DEC) = CV(70, 140, S_STEP, HOLD[R(Q_MIX, 5)]);
    if (P(Q_MIX, w / 4)) C(C_TOPS, P_CUT) = CV(Rr(78, 104), 128, P(Q_MIX, 60) ? S_LIN : S_IN, 0);
    if (P(Q_MIX, w / 4)) C(C_TOPS, P_DRV) = CV(0, Rr(40, 120), S_IN, 0);
    if (P(Q_MIX, 24)) C(C_SNARE, P_ECHO) = CV(0, Rr(100, 220), S_LATE, 0);
    if (P(Q_MIX, w / 4)) C(C_SNARE, P_DEC) = CV(Rr(70, 110), 128, S_LIN, 0);
    if (P(Q_MIX, w / 5)) C(C_KICK, P_DRV) = CV(0, Rr(30, 90), S_IN, 0);
    if (P(Q_MIX, w / 6) && ty != T_DROP) C(C_KICK, P_CUT) = CV(Rr(60, 84), 128, S_IN, 0);
    /* levels and the whole mix, by what the part is for */
#define LEV(ch, a, b) C(ch, P_LEV) = CV(a, b, 0, 0)
    A->g[G_VERB] = CV(90, 90, 0, 0); A->g[G_HP] = CV(0, 0, 0, 0); A->g[G_LP] = CV(255, 255, 0, 0); A->g[G_PUMP] = CV(Y->pump, Y->pump, 0, 0); A->g[G_WASH] = CV(0, 0, 0, 0); A->g[G_BITS] = CV(0, 0, 0, 0);
    switch (ty) {
    case T_INTRO: LEV(C_TOPS, MIXU(160, 200, u0), MIXU(160, 200, u1)); if (p->pad) LEV(C_PLUCK, MIXU(170, 200, u0), MIXU(170, 200, u1)); if (P(Q_MIX, w / 2)) A->g[G_LP] = CV(MIXU(126, 255, u0), MIXU(126, 255, u1), S_LIN, 0); break;
    case T_GROOVE: LEV(C_LEAD, 170, 170); if (P(Q_MIX, w / 6)) A->g[G_LP] = CV(255, Rr(120, 160), S_TRI, 0); break;
    case T_BREAK: A->g[G_VERB] = CV(120, 145, 0, 0); A->g[G_WASH] = CV(50, 70, 0, 0); A->g[G_PUMP] = CV(Y->pump / 2, Y->pump / 2, 0, 0); LEV(C_BASS, 165, 165); LEV(C_LEAD, 172, 172); LEV(C_CHORD, 168, 168); LEV(C_PLUCK, 180, 180); if (P(Q_MIX, w / 4)) A->g[G_LP] = CV(last ? 140 : 255, last ? 255 : 150, S_LIN, 0); break;
    case T_BUILD: A->g[G_VERB] = CV(110 + u0 * 7 / 10, 110 + u1 * 7 / 10, 0, 0); A->g[G_WASH] = CV(u0, u1, 0, 0); A->g[G_HP] = CV(u0 * u0 / 102, u1 * u1 / 102, 0, 0); LEV(C_CHORD, 172 - u0 / 8, 172 - u1 / 8); LEV(C_LEAD, 166, 166); LEV(C_PLUCK, 172, 172); LEV(C_SNARE, 130 + u0 * 45 / 100, 130 + u1 * 45 / 100); LEV(C_FX, 180, 180);
        C(C_SNARE, P_DEC) = CV(MIXU(150, 84, u0), MIXU(150, 84, u1), 0, 0); if (P(Q_MIX, w / 3)) A->g[G_BITS] = CV(0, Rr(60, 180), S_LATE, 0); break;
    case T_DROP: A->g[G_VERB] = CV(84, 84, 0, 0); if (p->plen == 8 && p->at && P(Q_MIX, w / 8)) A->g[G_LP] = CV(255, 130, S_LATE, 0); break;
    case T_BRIDGE: A->g[G_VERB] = CV(110, 110, 0, 0); LEV(C_CHORD, 188, 188); if (P(Q_MIX, w / 3)) A->g[G_LP] = CV(255, Rr(110, 160), S_TRI, 0); break;
    default: for (k = C_BASS; k < NCH; k++) LEV(k, 200 - u0 * 9 / 10, 200 - u1 * 9 / 10); if (P(Q_MIX, w / 2)) A->g[G_LP] = CV(MIXU(255, 120, u0), MIXU(255, 120, u1), 0, 0); break;
    }
    if (base_ == 23 && P(Q_MIX, 35)) A->g[G_BITS] = P(Q_MIX, 50) ? CV(0, Rr(50, 150), S_STEP, T_HALF) : CV(0, Rr(50, 130), S_TRI, 0);
    if (Y->form >= 5 && P(Q_MIX, 16)) { C(C_KICK, P_LEV) = CV(200, 0, S_LATE, 0); }      /* the kick away for the last bar */
    if (ty != T_BREAK && (p->mask & L_LEAD)) { Cv *c = &C(C_CHORD, P_LEV); c->a = (uint8_t)(c->a * 9 / 10); c->b = (uint8_t)(c->b * 9 / 10); c = &C(C_PLUCK, P_LEV); c->a = (uint8_t)(c->a * 21 / 25); c->b = (uint8_t)(c->b * 21 / 25); }
    if (p->edit == 4 && p->plen == 8) A->g[G_HP] = CV(0, 84, S_LATE, 0);
    if (!(p->mask & L_KICK)) A->g[G_PUMP] = CV(0, 0, 0, 0);
    if (noisy) {                                     /* as dry and as far into the red as it goes; what moves, jumps */
        static const uint8_t QUICK[6] = {T_16TH, T_8TH, T_TRIP, T_BEAT, T_DOT8, T_16TH}; int hot = ty == T_DROP ? 255 : ty == T_INTRO || ty == T_BREAK ? 150 : 210;
        for (k = 0; k < NCH; k++) for (j = 0; j < NPAR; j++) C(k, j) = CV(DEF[j], DEF[j], 0, 0);
        A->g[G_LP] = CV(255, 255, 0, 0); A->g[G_HP] = CV(0, 0, 0, 0); A->g[G_WASH] = CV(0, 0, 0, 0); A->g[G_VERB] = CV(4, 4, 0, 0); A->g[G_PUMP] = CV(0, 0, 0, 0);
        A->g[G_BITS] = P(Q_MIX, 40) ? CV(Rr(40, 120), Rr(150, 255), S_STEP, QUICK[R(Q_MIX, 6)]) : CV(Rr(0, 120), Rr(60, 230), P(Q_MIX, 50) ? S_LIN : S_TRI, 0);
        for (k = 0; k < NCH; k++) if (k != C_CHORD) {
            C(k, P_DRV) = CV(Rr(hot * 2 / 3, hot), hot, 0, 0); LEV(k, k == C_FX ? 255 : k == C_BASS ? 150 : k == C_PLUCK ? 240 : 200, k == C_FX ? 255 : k == C_BASS ? 150 : k == C_PLUCK ? 240 : 200);
            if (k < C_BASS) continue;
            C(k, P_CUT) = P(Q_MIX, 60) ? CV(Rr(90, 130), Rr(150, 200), S_STEP, QUICK[R(Q_MIX, 6)]) : CV(Rr(90, 200), Rr(120, 210), S_LIN, 0);
            C(k, P_WOB) = P(Q_MIX, 60) ? CV(Rr(70, 110), Rr(140, 190), P(Q_MIX, 50) ? S_STEP : S_SQ, QUICK[R(Q_MIX, 6)]) : CV(128, 128, 0, 0);
            C(k, P_RES) = CV(Rr(0, 160), Rr(120, 255), S_STEP, QUICK[R(Q_MIX, 6)]); C(k, P_TON) = CV(Rr(80, 128), Rr(150, 230), S_STEP, QUICK[R(Q_MIX, 6)]);
        }
    }
    if (by_hand) {                                   /* 909: one hand on the acid, the other on the lead's filter and its overdrive */
        static const uint8_t AC[21][4] = {{0}, {0}, {0}, {58, 76, 0, 40}, {76, 112, 40, 70}, {112, 146, 70, 40}, {100, 178, 60, 84}, {0}, {0}, {70, 128, 80, 30}, {128, 96, 20, 80}, {0}, {0}, {70, 150, 90, 84}, {156, 120, 30, 70}, {120, 150, 60, 30}, {84, 190, 50, 84}, {150, 128, 40, 60}, {110, 60, 60, 20}, {0}, {0}};      /* the acid's filter and resonance, from and to, by eight bars */
        const uint8_t *q = AC[imin(20, bar_ / 8)]; int late = bar_ >= 112;
        for (k = 0; k < NCH; k++) for (j = 0; j < NPAR; j++) C(k, j) = CV(DEF[j], DEF[j], 0, 0);
        A->g[G_LP] = CV(255, 255, 0, 0); A->g[G_HP] = CV(0, 0, 0, 0); A->g[G_WASH] = CV(0, 0, 0, 0); A->g[G_VERB] = CV(10, 10, 0, 0); A->g[G_PUMP] = CV(46, 46, 0, 0); A->g[G_BITS] = CV(0, 0, 0, 0);
        C(C_KICK, P_DRV) = CV(50, 50, 0, 0); C(C_SNARE, P_DRV) = CV(50, 80, 0, 0); C(C_TOPS, P_DRV) = CV(40, 60, 0, 0); C(C_TOPS, P_DEC) = CV(92, 124, S_TRI, T_PART);
        C(C_BASS, P_DRV) = CV(50, 80, 0, 0); C(C_BASS, P_CUT) = ty == T_GROOVE && !late ? CV(MIXU(96, 132, u0), MIXU(96, 132, u1), 0, 0) : CV(132, 146, S_TRI, 0); C(C_BASS, P_DEC) = CV(112, 140, S_TRI, T_4BAR);
        if (q[0]) { C(C_PLUCK, P_CUT) = CV(q[0], q[1], 0, 0); C(C_PLUCK, P_RES) = CV(q[2], q[3], 0, 0); C(C_PLUCK, P_DRV) = CV(80, 170, S_TRI, 0); C(C_PLUCK, P_DEC) = CV(112, 150, S_TRI, T_4BAR); }
        C(C_LEAD, P_DRV) = CV(150, late ? 255 : 210, 0, 0); C(C_LEAD, P_CUT) = late ? CV(118, 150, S_TRI, T_4BAR) : CV(96, 136, S_LIN, 0); C(C_LEAD, P_WOB) = CV(120, 140, S_FALL, T_HALF); C(C_LEAD, P_RES) = CV(90, 180, S_TRI, T_2BAR);
        LEV(C_KICK, 194, 194); LEV(C_SNARE, 216, 216); LEV(C_TOPS, 255, 255); LEV(C_PLUCK, 236, 236); if (ty == T_BRIDGE) LEV(C_LEAD, 236, 236);
        if (ty == T_BUILD) { A->g[G_HP] = CV(0, 110, S_IN, 0); LEV(C_SNARE, 120, 190); A->g[G_BITS] = CV(0, 120, S_LATE, 0); }
        if (ty == T_BRIDGE) { C(C_LEAD, P_DRV) = CV(60, 120, 0, 0); C(C_LEAD, P_CUT) = CV(128, 128, 0, 0); C(C_LEAD, P_WOB) = CV(128, 128, 0, 0); }
        if (ty == T_GROOVE && last && !late) A->g[G_LP] = CV(255, 118, S_LATE, 0);      /* the whole desk shut, and open again on the one */
        if (ty == T_DROP && u0 == 25) A->g[G_LP] = CV(116, 255, S_IN, 0);
    }
#undef C
}

/* ---- the work, slice by slice ---- */
#define BANDS 60
static int sec_, pat, tried;
void cp_begin(uint32_t number)
{
    int i;
    song.ok = 0; song.number = number; song.nev = 0; song.nvox = 0; song.nsec = 0; song.bars = 0; song.npart = 0;
    for (i = 0; i < NCH; i++) cur[i] = 128;
    for (i = 0; i < NQ; i++) { rs[i] = hash32(hash32(number + 1u) ^ (0x9E3779B9u * (uint32_t)(i + 1))); if (!rs[i]) rs[i] = 77; }
    stage = 0; tried = 0; bd.score = -100000; (void)tk;
}
int cp_style(uint32_t n)                             /* what kind of song a number will be */
{
    uint32_t x = hash32(hash32(n + 1u) ^ 0x9E3779B9u);
    if (n == 909) return 3;
    if (!x) x = 77;
    return (int)((rng(&x) >> 8) % NSTYLE);
}
EM_SLOW static void begin_song(void)
{
    int i, y, z;
    y = R(Q_STYLE, NSTYLE); z = P(Q_STYLE, 60) ? (y & ~7) + R(Q_STYLE, 8) : R(Q_STYLE, NSTYLE);
    song.style = (uint8_t)y; song.second = (uint8_t)z; kind(y); Y = &yc; Z = &ST[KIND[z].base];
    song.bpm = (uint8_t)(Y->lo + R(Q_STYLE, Y->hi - Y->lo + 1)); song.mode = (uint8_t)pickbit(Q_STYLE, Y->mode);
    by_hand = song.number == 909; noisy = y == K_NOISE && !by_hand;
    if (by_hand) { song.style = song.second = 3; kind(3); Z = &ST[15]; song.bpm = 125; song.mode = 0; }
    tonic = R(Q_STYLE, 12); if (by_hand) tonic = 9; song.key = (uint8_t)tonic; song.swing = (uint8_t)(Y->sw ? R(Q_STYLE, Y->sw + 1) : 0); if (by_hand) song.swing = 4; song.half = Y->half;
    lift = P(Q_STYLE, 60) ? 2 : P(Q_STYLE, 50) ? 1 : 3;
    song.echo = (uint8_t)(P(Q_MIX, 70) ? 0 : R(Q_MIX, 3)); song.efb = (uint8_t)(Y->efb + R(Q_MIX, 14)); song.room = (uint8_t)iclamp(Y->room + R(Q_MIX, 24) - 8, 10, 100); song.glue = (uint8_t)(Y->glue * 3);
    song.dry = by_hand; if (by_hand) { song.efb = 8; song.room = 10; song.glue = 60; }
    if (noisy) { song.dry = 2; song.efb = 6; song.room = 10; song.glue = 40; song.swing = 0; }
    /* near or far: each song its own, out of a draw of its own, so that no note depends on it */
    {
        static const uint8_t LOE[3] = {10, 32, 72}, LOS[3] = {24, 44, 78}; uint32_t h = hash32(hash32(song.number + 1u) ^ 0x5EED5ACEu); int dub = y == 13 || y == 29, a, b, c, d, e;
        #define H_(n) ((int)((rng(&h) >> 8) % (uint32_t)(n)))
        if (!h) h = 77;
        a = dub ? 0 : Y->room >= 70 ? 24 : Y->room > 45 ? 42 : 60; b = dub ? 45 : Y->room >= 70 ? 78 : Y->room > 45 ? 86 : 94;
        c = H_(100); d = H_(100); if (H_(100) < 60) d = c; c = c < a ? 0 : c < b ? 1 : 2; d = d < a ? 0 : d < b ? 1 : 2; e = H_(23);
        song.wets = (uint8_t)(LOS[c] + H_(22)); song.wete = (uint8_t)(LOE[d] + e); if (by_hand || noisy) song.wets = song.wete = 100;
        #undef H_
    }
    i = R(Q_FORM, 1000);
    want_bars = (250 + i * 150 / 1000) * song.bpm / 240;      /* four and a quarter to six and a half minutes; the form comes near it */
}
EM_SLOW static void work_out(void)
{
    int i, major = song.mode > 3, t; uint32_t m;
    if (by_hand) {                                   /* four on the floor, the hats between; a bass that walks around the kick */
        bd.span = 16; bd.dcls = D_DISCO; bd.bcls = S_HOUSE;
        for (i = 0; i < N_DRUM && !(LDRUM[D_DISCO * N_DRUM + i][0] == 0x11111111u && (LDRUM[D_DISCO * N_DRUM + i][4] & 0x4444u) == 0x4444u && LDRUM[D_DISCO * N_DRUM + i][1] == 0x10101010u); i++) ;
        bd.drum[0] = bd.drum[1] = i % N_DRUM;
    }
    crdc = pickbit(Q_BAND, Y->crd); crbc = pickbit(Q_BAND, Y->crb); arpc = pickbit(Q_BAND, Y->arp);
    get_prog(&pg[0], bd.prog[0], major, Y->color, bd.span);
    get_prog(&pg[1], P(Q_BAND, 45) ? bd.prog[0] : bd.prog[1], major, imin(100, Y->color + 25), P(Q_BAND, 40) && bd.span < 32 ? bd.span * 2 : bd.span);
    if (by_hand) {
        static const uint8_t DG[4] = {0, 0, 5, 6};
        crdc = 2; crbc = 2; for (i = 0; i < 8; i++) { Ch *c = &pg[0].ch[i]; c->deg = DG[i & 3]; c->col = 1; c->inv = 0; c->push = (i & 3) == 1; } pg[0].span = 16; pg[1] = pg[0];
    }
    if (!by_hand && P(Q_BAND, vamp_)) {   /* one chord, or two: the sound moves, not the harmony */
        static const uint8_t VP[5][8] = {{0}, {0}, {0, 0, 0, 0, 5, 5, 5, 5}, {0, 0, 0, 0, 0, 0, 6, 6}, {0, 0, 0, 1, 0, 0, 0, 6}}; const uint8_t *v = VP[R(Q_BAND, 5)]; int col = P(Q_BAND, 40) ? 5 : P(Q_BAND, 60) ? 1 : 0;
        for (i = 0; i < 8; i++) { Ch *c = &pg[0].ch[i]; c->deg = (uint8_t)fixdeg(v[i]); c->col = (uint8_t)col; c->inv = c->push = 0; } if (P(Q_BAND, 70)) pg[1] = pg[0];
    }
    voice_prog(&pg[0], 0, Y->chordp > 80); voice_prog(&pg[1], 0, 1);
    pg[2] = pg[0]; pg[3] = pg[1]; voice_prog(&pg[2], lift, Y->chordp > 80); voice_prog(&pg[3], lift, 1);
    {
        static uint8_t hk[32]; const uint8_t *h = HOOKP(&bd, 0); int op = P(Q_THEME, 30 + poly_ / 2) ? 1 + R(Q_THEME, 3) : 0, by = 2 * (1 + R(Q_THEME, 7)), q = 0;
        for (i = 0; i < 32; i++) hk[i] = h[i];
        if (op == 1) { for (i = 0; i < 32; i++) hk[(i + by) & 31] = h[i]; if (hk[0] == 31) for (i = 0; i < 32 && hk[i] == 31; i++) hk[i] = 0; }      /* begins elsewhere in the bar */
        if (op == 2) { uint8_t n[32]; for (i = 0; i < 32; i++) if (h[i] && h[i] != 31) n[q++] = h[i]; for (i = 0; i < 32; i++) if (h[i] && h[i] != 31) hk[i] = n[--q]; }      /* the same rhythm, the notes from behind */
        if (op == 3) for (i = 16; i < 32; i++) hk[i] = h[(i - 16 + by) & 15] == 31 && i == 16 ? 0 : h[(i - 16 + by) & 15];
        theme(0, hk, HOOKP(&bd, 1));
    }
    { int best = -999, b = 0; for (i = 0; i < 24; i++) { int c = P(Q_THEME, 50) ? H_LONG : bd.hcls, k = c * N_HOOK + R(Q_THEME, N_HOOK), f = hook_fit(LHOOK[k], &pg[1]); if (f > best) { best = f; b = k; } } theme(1, LHOOK[b], HOOKP(&bd, 0)); }
    /* the cast */
    for (i = 0; i < 2; i++) {
        m = BASSI[bd.bcls]; song.inst[i][C_KICK] = (uint8_t)pickbit(Q_CAST, of(Y, 0)); song.inst[i][C_SNARE] = (uint8_t)pickbit(Q_CAST, of(Y, 1)); song.inst[i][C_TOPS] = (uint8_t)pickbit(Q_CAST, of(Y, 2));
        song.inst[i][C_BASS] = (uint8_t)pickbit(Q_CAST, m); song.inst[i][C_CHORD] = (uint8_t)pickbit(Q_CAST, of(Y, i ? 4 : 3));
        m = P(Q_CAST, 20) ? of(Z, 5) : of(Y, 5); if (i) { m |= of(Y, 5); if (m != B1(song.inst[0][C_LEAD])) m &= ~B1(song.inst[0][C_LEAD]); } song.inst[i][C_LEAD] = (uint8_t)pickbit(Q_CAST, m);
        m = of(Y, 6) | (P(Q_CAST, 25) ? of(Z, 6) : 0u); if (i && m != B1(song.inst[0][C_PLUCK])) m &= ~B1(song.inst[0][C_PLUCK]); song.inst[i][C_PLUCK] = (uint8_t)pickbit(Q_CAST, m); song.inst[i][C_FX] = 0;
    }
    if (P(Q_CAST, 70)) song.inst[1][C_KICK] = song.inst[0][C_KICK];
    if (P(Q_CAST, 40) && bd.bcls != S_ACID) song.inst[1][C_BASS] = (uint8_t)pickbit(Q_CAST, BASSI[bd.bcls] | 0x09u);
    if (bd.bcls == S_ROLL) song.inst[1][C_BASS] = P(Q_CAST, 50) ? 4 : 14;
    { static const uint8_t LN[8] = {12, 14, 10, 20, 24, 6, 18, 28}, AN[8] = {5, 7, 9, 10, 11, 12, 13, 3}; plen_ = !by_hand && P(Q_PLAN, poly_) ? LN[R(Q_PLAN, 8)] : 32; alen_ = P(Q_PLAN, poly_) ? AN[R(Q_PLAN, 8)] : 32; }
    lead_ok = P(Q_PLAN, Y->leadp); chord_ok = P(Q_PLAN, Y->chordp); pluck_ok = P(Q_PLAN, Y->pluckp); drop_style = R(Q_PLAN, 4); sig = P(Q_PLAN, 22); keyup = 0;
    if (by_hand) {
        static const uint8_t I9[NCH] = {0, 0, 0, 8, 0, 7, 7, 0}; for (i = 0; i < 2 * NCH; i++) song.inst[i / NCH][i % NCH] = I9[i % NCH]; song.inst[1][C_SNARE] = 1; song.inst[1][C_LEAD] = 3;
        lead_ok = 0; chord_ok = 1; pluck_ok = 0; drop_style = 0; sig = 0;
    }
    if (noisy) {
        song.inst[0][C_KICK] = (uint8_t)pickbit(Q_CAST, 0x8C10); song.inst[1][C_KICK] = song.inst[0][C_KICK]; song.inst[0][C_SNARE] = (uint8_t)pickbit(Q_CAST, 0x1900); song.inst[1][C_SNARE] = 12;
        song.inst[0][C_BASS] = (uint8_t)pickbit(Q_CAST, 0x1C20); song.inst[1][C_BASS] = (uint8_t)pickbit(Q_CAST, 0x2080); song.inst[0][C_LEAD] = (uint8_t)pickbit(Q_CAST, 0x8030); song.inst[1][C_LEAD] = (uint8_t)pickbit(Q_CAST, 0x3D00);
        song.inst[0][C_PLUCK] = (uint8_t)pickbit(Q_CAST, 0x7000); song.inst[1][C_PLUCK] = (uint8_t)pickbit(Q_CAST, 0x2C00);
    }
    perc_[0] = pickbit(Q_PLAN, Y->perc); perc_[1] = pickbit(Q_PLAN, Y->perc & ~B1(perc_[0]) ? Y->perc & ~B1(perc_[0]) : Y->perc);
    { static const int A[5] = {L_HAT, L_PERC, L_SNARE, L_OPEN | L_GHOST, L_BASS}; int o[5] = {0, 1, 2, 3, 4}; intro_[0] = P(Q_PLAN, 85) ? L_KICK : L_PERC | L_HAT; for (i = 0; i < 5; i++) { int j = i + R(Q_PLAN, i > 2 ? 1 : 3 - i), z = o[i]; o[i] = o[j]; o[j] = z; } for (i = 0; i < 5; i++) intro_[i + 1] = A[o[i]]; intro_[6] = P(Q_PLAN, 50) ? L_PLUCK : L_PERC2 | L_KICK; intro_[2] |= intro_[0] & L_KICK ? 0 : L_KICK; }
    /* the form nearest to the length this song wants */
    { int best = 9999; for (i = 0; i < N_FORM; i++) { const uint8_t *f = LFORM[Y->form * N_FORM + i]; int k, n = 0, c; for (k = 0; k < 20 && f[2 * k]; k++) n += (f[2 * k] >> 4) * 4; c = iabs_(n - want_bars) + R(Q_FORM, 16); if (c < best) { best = c; form = f; nform = k; } } }
    if (by_hand) { form = FORM909; nform = (int)sizeof FORM909 / 2 - 1; }
    for (i = t = 0; i < nform; i++) { Sec *s = &song.sec[i]; s->type = form[2 * i] & 15; s->bars = (uint8_t)((form[2 * i] >> 4) * 4); s->energy = form[2 * i + 1] & 15; s->twist = form[2 * i + 1] >> 4; t += s->bars; }
    song.nsec = (uint16_t)nform;
    while (t * 240 / song.bpm < 246) { int b = -1; for (i = 0; i < nform; i++) if (song.sec[i].type != T_BUILD && song.sec[i].bars < 24 && (b < 0 || song.sec[i].bars * 4 + R(Q_FORM, 24) < song.sec[b].bars * 4)) b = i; if (b < 0) b = nform - 1; song.sec[b].bars = (uint8_t)(song.sec[b].bars + 8); t += 8; }
    while (t * 240 / song.bpm > 412 || t > MAXBAR - 4) { int b = 0; for (i = 0; i < nform; i++) if (song.sec[i].bars > song.sec[b].bars || (song.sec[i].bars == song.sec[b].bars && song.sec[i].type != T_DROP && P(Q_FORM, 50))) b = i; song.sec[b].bars = (uint8_t)(song.sec[b].bars - 8); t -= 8; }
    for (i = t = 0; i < nform; i++) { song.sec[i].bar0_lo = (uint8_t)t; song.sec[i].bar0_hi = (uint8_t)(t >> 8); t += song.sec[i].bars; }
    song.bars = (uint16_t)t; sec_ = pat = 0; bar_ = 0;
}
/* NOISE: no bars, no beats: blocks of noise that stand for a while and are cut off, and holes between them. Each block has its length by
 * chance, in sixteenths, and what is in it by what the section wants */
static int nleft;
EM_SLOW static void w_noise(int b)
{
    enum { WALL, SAW_, RADIO_, DUSTY, LOWS, SCREECH, HITS, STUTTER, HOLE };
    static const uint8_t WHAT[8][10] = {{0}, {RADIO_, DUSTY, HOLE, LOWS, DUSTY, RADIO_, HOLE, SCREECH, SAW_, HITS}, {SAW_, WALL, DUSTY, HITS, SCREECH, HOLE, STUTTER, SAW_, RADIO_, LOWS}, {LOWS, HOLE, RADIO_, DUSTY, LOWS, HOLE, SCREECH, LOWS, RADIO_, WALL}, {SCREECH, SAW_, STUTTER, WALL, STUTTER, SAW_, SCREECH, WALL, STUTTER, HITS},
        {WALL, WALL, SAW_, STUTTER, WALL, SCREECH, HITS, WALL, HOLE, SAW_}, {STUTTER, DUSTY, SCREECH, HITS, HOLE, SAW_, RADIO_, STUTTER, WALL, LOWS}, {SAW_, RADIO_, LOWS, HOLE, DUSTY, RADIO_, HOLE, LOWS, DUSTY, SCREECH}};
    static const uint8_t LEN[12] = {3, 5, 7, 9, 11, 14, 18, 23, 29, 34, 41, 52};
    const Part *p = &pt_; int i, k, n, len, rt = 28 + imod(tonic - 28, 12), in; const uint8_t *c0 = song.inst[0], *c1 = song.inst[1];
    if (b == 0 && p->at == 0) nleft = 0;
    for (i = 0; i < 16; i++) {
        int t = T16(i), g, w;
        if (nleft-- > 0) continue;
        w = WHAT[p->type & 7][R(Q_NOTE, 10)]; len = LEN[w == WALL ? 5 + R(Q_NOTE, 7) : w == HOLE ? R(Q_NOTE, 5) : 2 + R(Q_NOTE, 7)];
        if (p->type == T_DROP && p->at + b == 0 && i == 0) { w = WALL; len = 41; }
        len = imin(len, (p->len - p->at - b) * 16 - i); nleft = len - 1; g = len * 12 - 1;
        switch (w) {
        case WALL:                                   /* everything at once, a tritone and a semitone apart */
            ev(t, C_FX, 11, 0, 60, 127, g); ev(t, C_FX, R(Q_NOTE, 2) ? 10 : 9, 0, 40 + R(Q_NOTE, 30), 120, g); ev(t, C_BASS, c0[C_BASS], 0, rt, 127, g);
            for (k = 0; k < 2; k++) ev(t + k, C_LEAD, c0[C_LEAD], 0, rt + 12 + k * 6 + R(Q_NOTE, 2), 127, g);
            ev(t, C_KICK, c0[C_KICK], 0, 33, 127, 24); ev(t, C_SNARE, 12, 0, 54, 120, 24); break;
        case SAW_:                                   /* two of them grind against each other, now and then torn */
            for (k = 0; k < len; k += n) { n = imin(len - k, 2 + R(Q_NOTE, 12)); ev(t + k * 12, C_BASS, c0[C_BASS], 0, rt + (R(Q_NOTE, 3) ? 0 : 1 + 5 * R(Q_NOTE, 2)), 120, n * 12 - (R(Q_NOTE, 3) ? 1 : 9)); if (t + (k + n) * 12 >= TPBAR) { nleft = k + n - 1; break; } }
            ev(t, C_LEAD, c1[C_LEAD], 0, rt + 13, 110, nleft * 12 + 11); break;
        case RADIO_: ev(t, C_FX, 12, 0, 48 + R(Q_NOTE, 36), 124, g); if (R(Q_NOTE, 2)) ev(t, C_FX, 11, 0, 60, 96, g); break;
        case DUSTY:                                  /* crackle: anywhere, in no order */
            n = imin(len, 16 - i); nleft = n - 1; for (k = 6 + R(Q_NOTE, 22); k > 0; k--) ev(t + R(Q_NOTE, n * 12), C_PLUCK, k & 3 ? 13 : c0[C_PLUCK], 0, 40 + R(Q_NOTE, 56), 50 + R(Q_NOTE, 76), 2 + R(Q_NOTE, 14)); break;
        case LOWS: ev(t, C_BASS, c1[C_BASS], 0, rt, 122, g); if (R(Q_NOTE, 2)) ev(t, C_FX, 4, 0, 30, 118, 200); break;
        case SCREECH: in = R(Q_NOTE, 2) ? c0[C_LEAD] : c1[C_LEAD]; k = 66 + R(Q_NOTE, 24); ev(t, C_LEAD, in, 0, k, 127, g); ev(t + 1, C_LEAD, in, 0, k + 1, 127, g); if (!R(Q_NOTE, 3)) ev(t, C_FX, 14, 0, 72, 120, g); break;
        case HITS: n = 1 + R(Q_NOTE, 3); for (k = 0; k < n; k++) { int a = t + k * (17 + R(Q_NOTE, 40)); ev(a, C_KICK, c0[C_KICK], 0, 30 + R(Q_NOTE, 8), 127, 24); ev(a, R(Q_NOTE, 2) ? C_SNARE : C_FX, 12 + (R(Q_NOTE, 2) ? 0 : -1), 0, 50 + R(Q_NOTE, 14), 124, 30); } if (R(Q_NOTE, 2)) ev(t, C_FX, 13, 0, 40 + R(Q_NOTE, 30), 122, 200); break;
        case STUTTER:                                /* one thing, ever faster or ever slower */
            { int st = R(Q_NOTE, 2), a = t, d = st ? 26 : 3; in = R(Q_NOTE, 3); n = 40 + R(Q_NOTE, 30); while (a < TPBAR) { if (in == 0) ev(a, C_LEAD, c0[C_LEAD], 0, n, 124, imax(2, d - 1)); else if (in == 1) ev(a, C_SNARE, 12, 0, 50 + n % 20, 122, 8); else { ev(a, C_BASS, c0[C_BASS], 0, rt + (n & 1) * 6, 127, imax(2, d - 1)); ev(a, C_PLUCK, c1[C_PLUCK], 0, n + 20, 120, imax(2, d - 1)); } a += d; d = st ? imax(3, d * 7 / 8) : d * 9 / 8 + 1; } nleft = 15 - i; } break;
        default: break;
        }
    }
}
EM_SLOW static void w_909(int b, int lastbar)
{
    enum { _ = -99 };
    static const int8_t BS[3][32] = {                /* semitones over the root, two bars; +50: slides in */
        {0, _, _, 0, _, _, 12, 10, _, _, 0, 0, _, _, 3, 55, 0, _, _, 0, _, _, 12, _, 7, _, 5, 53, _, 0, _, -2},
        {_, _, 0, 12, _, _, 0, 12, _, _, 0, 12, _, 10, _, 57, _, _, 0, 12, _, _, 0, 12, _, _, 3, 15, _, 5, 6, 57},
        {0, _, _, _, _, _, 0, _, _, _, _, 0, _, _, _, _, 0, _, _, _, _, _, 0, _, _, _, 3, _, 0, _, _, _}};
    static const int8_t AS[3][16] = {{0, _, 12, 0, _, 3, 0, _, 0, 12, _, 0, 15, _, 10, 3}, {0, 0, 12, 0, 0, 1, 0, 0, 12, 0, 0, -2, 0, 0, 13, 1}, {0, _, 0, 12, 0, _, 10, 0, _, 0, 7, _, 0, 6, 5, 3}};
    static const uint8_t LD[4][8][3] = {             /* the lead, four bars: step, note + 20 (+ 100: slides), length */
        {{2, 20, 2}, {5, 20, 1}, {6, 27, 3}, {9, 126, 1}, {10, 125, 3}, {14, 23, 2}},
        {{0, 20, 5}, {7, 18, 1}, {8, 115, 4}, {13, 18, 1}, {14, 120, 2}},
        {{2, 20, 2}, {5, 20, 1}, {6, 30, 2}, {8, 127, 3}, {12, 25, 1}, {13, 126, 1}, {14, 125, 2}},
        {{0, 23, 3}, {3, 120, 5}, {10, 20, 1}, {11, 32, 1}, {12, 120, 4}}};
    static const uint16_t VX[2] = {0x1449, 0x5449}, RM[2] = {0x2448, 0x9248}, TM[4] = {0, 0xD000, 0x0480, 0xF450};
    static const uint8_t WHAT[21] = {                /* what plays in each eight bars: 1 kick 2 clap 4 closed 8 open 16 ride 32 rim 64 toms 128 snares between */
        5, 15, 15, 15 | 128, 15 | 128, 31, 0, 15 | 128, 31 | 128, 15 | 32, 31 | 128, 1 | 4 | 64 | 32, 15 | 64 | 128, 0, 31 | 128, 15 | 32 | 128, 31 | 64, 31 | 32 | 128, 15 | 128, 15, 7};
    static const uint8_t MEL[21] = {                 /* the bass 1..3, the acid 1..3 << 2, the lead 1, the voice 2 << 4 */
        0, 0, 1, 1 | 1 << 2, 1 | 1 << 2, 2 | 1 << 2, 1 << 2, 1 | 1 << 4, 1 | 1 << 4, 2 | 2 << 2, 1 | 2 << 2 | 1 << 4, 2 << 4, 3 | 2 << 4, 3 << 2, 2 | 3 << 2, 1 | 1 << 4, 3 | 2 << 2, 1 | 1 << 2 | 1 << 4, 1 | 1 << 2, 1, 0};
    const Part *p = &pt_; int e = imin(20, bar_ / 8), w = WHAT[e], m = MEL[e], i, f = b & 3, at = p->at + b, left = p->len - at, bs = m & 3, as = m >> 2 & 3, ld = m >> 4, hole = 16;
    int kn = 28 + imod(tonic - 28, 12), rt = 28 + imod(tonic - 28, 12), n; if (kn > 36) kn -= 5;
    if (left == 1 && (p->type == T_BREAK || p->type == T_BUILD)) hole = 12;      /* one beat of nothing */
    if (p->type == T_BUILD) for (i = 0; i < hole * 2; i += at < 4 ? 4 : at < 6 ? 2 : 1) ev(i * 6, C_SNARE, 1, 0, 60 + at / 3, 46 + at * 7 + (i & 7 ? 0 : 18), 6);
    if (p->type == T_BREAK) { if (at > 1) for (i = 4; i < hole; i += 8) ev(T16(i), C_SNARE, 0, 0, 60, 100, 24); if (at > 3) w = 4; }
    if (p->type == T_INTRO && at < 4) w = 1;
    for (i = 0; i < hole; i++) {
        int t = T16(i), roll = lastbar && i >= 12 && p->type != T_BREAK && p->type != T_BUILD && at > 7, q = i & 3; if (roll && i == 12 && !(e & 1)) ev(t, C_KICK, 0, 0, kn, 112, 24);
        if (roll) { if (e & 1 || i > 12) ev(t, C_SNARE, 1, 0, 60, 74 + (i - 12) * 13, 12); if (i > 13) ev(t + 6, C_SNARE, 1, 0, 60, 70, 6); continue; }
        if (w & 1 && (!q || (f == 3 && i == 14) || (f == 1 && i == 11 && e > 4) || (lastbar && i == 10))) ev(t, C_KICK, 0, 0, kn, q ? 92 : 116, 24);
        if (w & 2 && ((i & 7) == 4 || (f == 3 && i == 15))) ev(t, C_SNARE, 0, 0, 60, i == 15 ? 64 : 108, 24);
        if (w & 128 && (i == 7 || i == 9 || (f == 1 && i == 15) || (f == 3 && i == 2))) ev(t, C_SNARE, 1, 0, 60, i == 7 ? 62 : hum(44, 6), 12);
        if (w & 32 && RM[f & 1] >> i & 1) ev(t, C_SNARE, 4, 0, 60, hum(74, 6), 12);
        if (w & 8 && q == 2) ev(t, C_TOPS, 0, 0, K_OPEN, 98, 12);
        else if (w & 4) { ev(t, C_TOPS, 0, 0, K_CLOSED, hum(q == 0 ? 74 : q == 2 ? 98 : 50, 5), 6); if (i == 13 && f == 3) ev(t + 6, C_TOPS, 0, 0, K_CLOSED, 56, 4); }
        if (w & 16 && !q) ev(t, C_TOPS, 0, 0, K_RIDE, 86, 24);
        if (w & 64 && TM[f] >> i & 1) ev(t, C_TOPS, 0, 0, K_P1, hum(96, 6), i & 1 ? 1 : 6);
        if (bs && (n = BS[bs - 1][(b & 1) * 16 + i]) != _) { int nx = i < 15 ? BS[bs - 1][(b & 1) * 16 + i + 1] : _, sl = n > 40; ev(t, C_BASS, song.inst[0][C_BASS], 0, rt + (sl ? n - 50 : n), (i & 3 ? 92 : 106) | (sl ? 128 : 0), nx > 40 ? 15 : bs == 3 ? 40 : 10); }
        if (as && (n = AS[as - 1][i]) != _) { if (f == 3 && i > 11) n = AS[as - 1][15 - i] == _ ? 0 : AS[as - 1][15 - i] + 12; ev(t, C_PLUCK, 7, 0, rt + 24 + n, n >= 10 ? 118 : i & 3 ? 78 : 96, n >= 10 ? 16 : 9); }
        if (ld == 2 && VX[f & 1] >> i & 1) ev(t, C_LEAD, 3, 0, rt + 12 + (f == 3 && i > 9 ? 3 : i == 6 ? -2 : f == 1 && i == 10 ? 5 : 0), 104, i == 0 ? 30 : 14);
    }
    if (ld == 1) for (i = 0; i < 8 && LD[f][i][2]; i++) { const uint8_t *q = LD[f][i]; int sl = q[1] >= 100, h = i < 7 && LD[f][i + 1][2] && LD[f][i + 1][1] >= 100; if (lastbar && q[0] >= 12) break; ev(T16(q[0]), C_LEAD, 7, 0, rt + 24 + q[1] % 100 - 20, 110 | (sl ? 128 : 0), q[2] * 12 + (h ? 4 : -3)); }
    if (at == 0 && p->type != T_INTRO && p->type != T_BUILD && p->type != T_BREAK) ev(0, C_FX, 2, 0, 60, 104, 200);
}
static void write_part(void)                         /* up to eight bars */
{
    const Sec *s = &song.sec[sec_]; int n = imin(8, s->bars - pat), b; const Prog *g;
    plan(sec_, pat, n); autom();
    g = &pg[(pt_.prog ? 1 : 0) + (pt_.up ? 2 : 0)];
    for (b = 0; b < n; b++) {
        int last = b == n - 1;
        if (noisy) { w_noise(b); if (bar_ == song.bars - 1) { ntb = 0; ev(0, C_FX, 11, 0, 60, 127, 40); ev(0, C_KICK, song.inst[0][C_KICK], 0, 33, 127, 24); } flush(bar_++); continue; }
        if (by_hand) { w_909(b, last); if (bar_ == song.bars - 1) { ntb = 0; ev(0, C_KICK, 0, 0, 33, 116, 24); ev(0, C_SNARE, 0, 0, 60, 100, 24); } flush(bar_++); continue; }
        if (pt_.mask & L_DRUMS || pt_.type == T_BUILD) w_drums(b, last);
        if (pt_.mask & L_BASS) w_bass(g, b, last);
        if (pt_.mask & L_CHORD) w_chords(g, b, last);
        if (pt_.mask & L_LEAD) w_lead(g, b, last);
        if (pt_.mask & L_PLUCK) w_pluck(g, b, last);
        if (last && pt_.edit) edit(pt_.edit);
        w_fx(b, last);
        if (bar_ == song.bars - 1) { ntb = 0; ev(0, C_KICK, song.inst[0][C_KICK], 0, 30 + imod(tonic + pt_.up - 30, 7), 112, 24); ev(0, C_FX, 2, 0, 60, 104, 200); ev(0, C_FX, 4, 0, 36, 90, 200); ev(0, C_CHORD, song.inst[1][C_CHORD], 0, g->vox[1][0], 96, 150); }      /* it ends on one */
        flush(bar_++);
    }
    pat += n; if (pat >= s->bars) { pat = 0; sec_++; }
}
int cp_step(void)
{
    int k;
    if (stage == 0) { begin_song(); stage = 1; return 1; }
    if (stage == 1) { for (k = 0; k < 6 && tried < BANDS; k++, tried++) audition(); if (tried >= BANDS) stage = 2; return 1 + tried * 29 / BANDS; }
    if (stage == 2) { work_out(); stage = 3; return 32; }
    if (stage == 3) { write_part(); if (sec_ >= (int)song.nsec) { stage = 4; song.ok = 1; return 100; } return imin(99, 32 + bar_ * 67 / song.bars); }
    return 100;
}
uint32_t song_seconds(void) { return song.bpm ? (uint32_t)song.bars * 240u / song.bpm : 0; }
