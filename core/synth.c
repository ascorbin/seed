/* SEED's sound: eight channels that all play at once, each with voices of its own, so none takes another's. Saws with rounded
 * corners, two-operator FM, organs, strings, mouths, and the struck things from core/pcm.h. A block is up to eight steps of 32
 * frames; two cores share the channels. Saws, filter, echo, space and limiter grew out of OM-2 and Ghost Beat. */
#define EM_SOUND
#include "song.h"
#include "pcm.h"
#define FS 44100.0f
#define CS 32
#define MAXC 8
#define TSTEP ((f32)CS / FS)
#ifdef EM_NOLIMIT                        /* (tests/calibrate.py measures without the last stage) */
#define MASTER 1.0f
#else
#define MASTER 1.55f
#endif

/* ---- the instruments: sixteen in each of eight groups ---- */
enum { O_KICK, O_PCM, O_SAW, O_SQR, O_FM, O_ORGAN, O_STRING, O_MODAL, O_VOWEL, O_HOOVER, O_SUB, O_GROWL, O_RUMBLE, O_WHISTLE, O_RISE, O_TONE, O_IMPACT, O_LASER, O_SHOUT, O_PIANO, O_FOLD, O_SYNC, O_NOISE, O_METAL, O_GRAIN, O_BIT, O_DUST, O_RADIO };
enum { F_OFF, F_LP, F_LP4, F_BP, F_HP };
typedef struct {
    const char *name;
    uint8_t osc, n, flt, shot;           /* n: saws a note; shot: rings out whatever its length */
    f32 det, a, b, c;                    /* what they mean is the oscillator's */
    f32 att, dec, sus, rel;              /* s, s, 0..1, s */
    f32 cut, res, fenv, fdec;            /* octaves over 40 Hz, 0..1, octaves, s */
    f32 drive, echo, verb, duck, wide, gain;
} Ins;
static const Ins INS[NCH][16] = {
    { /* kicks: a, b the fast and the slow fall, c the click, n: harder and harder */
    {"PUNCH 9", O_KICK, 0, 0, 1, 0,   4.6f, 0.75f, .55f, 0, .34f, .070f, .030f, 0, 0, 0, 0, 1.5f, 0, .02f, 0, 0, 1.00f},
    {"DEEP",    O_KICK, 0, 0, 1, 0,   3.0f, 0.55f, .28f, 0, .42f, .060f, .030f, 0, 0, 0, 0, 1.2f, 0, .02f, 0, 0, 1.05f},
    {"TECHNO",  O_KICK, 1, 0, 1, 0,   5.6f, 0.95f, .42f, 0, .30f, .080f, .025f, 0, 0, 0, 0, 2.6f, 0, .05f, 0, 0, .92f},
    {"PSY",     O_KICK, 0, 0, 1, 0,   9.5f, 1.60f, .80f, 0, .17f, .035f, .020f, 0, 0, 0, 0, 1.7f, 0, 0,    0, 0, 1.00f},
    {"HARD",    O_KICK, 2, 0, 1, 0,   5.0f, 2.40f, .60f, 0, .46f, .120f, .030f, 0, 0, 0, 0, 7.0f, 0, .04f, 0, 0, .74f},
    {"BOOM 8",  O_KICK, 0, 0, 1, 0,   2.2f, 0.30f, .30f, 0, .62f, .090f, .040f, 0, 0, 0, 0, 1.3f, 0, .02f, 0, 0, 1.00f},
    {"BREAK",   O_KICK, 0, 0, 1, 0,   5.2f, 0.90f, .75f, 0, .20f, .045f, .025f, 0, 0, 0, 0, 2.0f, 0, .05f, 0, 0, 1.00f},
    {"FESTIVAL",O_KICK, 1, 0, 1, 0,   7.0f, 1.25f, .95f, 0, .36f, .090f, .030f, 0, 0, 0, 0, 3.0f, 0, .03f, 0, 0, .90f},
    {"SHORT",   O_KICK, 0, 0, 1, 0,   3.4f, 0.45f, .30f, 0, .14f, .030f, .020f, 0, 0, 0, 0, 1.4f, 0, .03f, 0, 0, 1.0f},
    {"RUMBLE",  O_KICK, 1, 0, 1, 0,   5.0f, 0.70f, .35f, 0, .62f, .050f, .040f, 0, 0, 0, 0, 3.4f, 0, .16f, 0, 0, .90f},
    {"INDUSTRY",O_KICK, 2, 0, 1, 0,   7.5f, 1.50f, .90f, 0, .30f, .100f, .025f, 0, 0, 0, 0, 9.0f, 0, .14f, 0, 0, .74f},
    {"GABBER",  O_KICK, 2, 0, 1, 0,   4.0f, 3.60f, .70f, 0, .38f, .130f, .025f, 0, 0, 0, 0, 14.f, 0, .06f, 0, 0, .70f},
    {"KNOCK",   O_KICK, 0, 0, 1, 0,   11.f, 2.20f, 1.0f, 0, .10f, .024f, .020f, 0, 0, 0, 0, 1.6f, .04f, .08f, 0, 0, 1.0f},
    {"SOFT",    O_KICK, 0, 0, 1, 0,   1.4f, 0.22f, .08f, 0, .26f, .050f, .030f, 0, 0, 0, 0, 1.1f, 0, .04f, 0, 0, 1.1f},
    {"TUBE",    O_KICK, 1, 0, 1, 0,   3.6f, 1.10f, .50f, 0, .40f, .080f, .030f, 0, 0, 0, 0, 5.0f, 0, .03f, 0, 0, .84f},
    {"RUST",    O_KICK, 3, 0, 1, 0,   6.0f, 0.80f, .80f, 0, .28f, .070f, .025f, 0, 0, 0, 0, 3.0f, 0, .10f, 0, 0, .84f}},
    { /* snares and claps */
    {"CLAP 9",  O_PCM, 0, 0, 1, 0, 0, 0, 1, 0, .5f, 1, .05f, 0, 0, 0, 0, 1.0f, .03f, .22f, .15f, .25f, .56f},
    {"SNARE 9", O_PCM, 0, 0, 1, 0, 1, 0, 1, 0, .5f, 1, .05f, 0, 0, 0, 0, 1.0f, .02f, .20f, .15f, .15f, .58f},
    {"BIG",     O_PCM, 0, 0, 1, 0, 2, 0, 1, 0, .5f, 1, .05f, 0, 0, 0, 0, 1.3f, .03f, .42f, .10f, .30f, .62f},
    {"TRAP",    O_PCM, 0, 0, 1, 0, 3, 0, 1, 0, .5f, 1, .05f, 0, 0, 0, 0, 1.2f, .02f, .26f, .10f, .15f, .62f},
    {"RIM",     O_PCM, 0, 0, 1, 0, 4, 0, 1, 0, .5f, 1, .05f, 0, 0, 0, 0, 1.0f, .12f, .30f, .15f, .10f, .52f},
    {"BREAK",   O_PCM, 0, 0, 1, 0, 5, 0, 1, 0, .5f, 1, .05f, 0, 0, 0, 0, 1.3f, .02f, .18f, .10f, .15f, .66f},
    {"SNAP",    O_PCM, 0, 0, 1, 0, 6, 0, 1, 0, .5f, 1, .05f, 0, 0, 0, 0, 1.0f, .10f, .36f, .15f, .30f, .54f},
    {"STACK",   O_PCM, 0, 0, 1, 0, 7, 0, 1, 0, .5f, 1, .05f, 0, 0, 0, 0, 1.0f, .03f, .28f, .15f, .30f, .54f},
    {"STATIC",  O_NOISE, 0, F_BP, 1, 0, 0, 0, 0,   .001f, .16f, 0, .05f, 5.6f, .45f, 1.2f, .05f, 1.6f, .05f, .24f, .15f, .3f, .6f},
    {"TICK",    O_PCM, 0, 0, 1, 0, 4, 0, 1.5f,  0, .5f, 1, .05f, 0, 0, 0, 0, 1.0f, .16f, .22f, .15f, .2f, .52f},
    {"SLAP",    O_PCM, 0, 0, 1, 0, 0, 0, .82f,  0, .5f, 1, .05f, 0, 0, 0, 0, 3.0f, .03f, .30f, .15f, .25f, .5f},
    {"IRON",    O_METAL, 0, F_OFF, 1, 0, 1.47f, 3.0f, .5f, .001f, .20f, 0, .05f, 0, 0, 0, .08f, 1.8f, .08f, .40f, .15f, .3f, .5f},
    {"BURST",   O_NOISE, 1, F_HP, 1, 0, 0, 0, 0,   .001f, .26f, 0, .05f, 4.6f, .20f, 0, .05f, 1.4f, .04f, .36f, .15f, .4f, .5f},
    {"LOW CLAP",O_PCM, 0, 0, 1, 0, 7, 0, .68f,  0, .5f, 1, .05f, 0, 0, 0, 0, 1.6f, .04f, .34f, .15f, .3f, .54f},
    {"ZAP",     O_LASER, 0, F_OFF, 1, 0, 0, 0, 0,  .001f, .14f, 0, .05f, 0, 0, 0, 0, 1.6f, .14f, .26f, .15f, .3f, .4f},
    {"CRACK",   O_PCM, 0, 0, 1, 0, 3, 0, 1.24f, 0, .10f, 0, .05f, 0, 0, 0, 0, 3.2f, .04f, .20f, .15f, .2f, .5f}},
    { /* tops: a the closed one, b the open one, c how bright, sus: the percussion's level */
    {"NINE",    O_PCM, 0, 0, 1, 0, 0, 0, 1.00f, 0, .5f, .8f, .05f, 0, 0, 0, 0, 1, .02f, .06f, .30f, .4f, .30f},
    {"EIGHT",   O_PCM, 0, 0, 1, 0, 1, 1, 1.00f, 0, .5f, .9f, .05f, 0, 0, 0, 0, 1, .03f, .07f, .30f, .4f, .30f},
    {"TIGHT",   O_PCM, 0, 0, 1, 0, 2, 2, 1.00f, 0, .5f, .8f, .05f, 0, 0, 0, 0, 1, .05f, .06f, .35f, .5f, .30f},
    {"DUSK",    O_PCM, 0, 0, 1, 0, 3, 4, 0.94f, 0, .5f, .9f, .05f, 0, 0, 0, 0, 1, .06f, .12f, .30f, .5f, .30f},
    {"TRAP",    O_PCM, 0, 0, 1, 0, 4, 1, 1.12f, 0, .5f, .8f, .05f, 0, 0, 0, 0, 1, .02f, .05f, .10f, .5f, .30f},
    {"STEEL",   O_PCM, 0, 0, 1, 0, 5, 3, 1.00f, 0, .5f, 1.f, .05f, 0, 0, 0, 0, 1, .06f, .10f, .35f, .4f, .28f},
    {"AIR",     O_PCM, 0, 0, 1, 0, 6, 2, 1.06f, 0, .5f, .7f, .05f, 0, 0, 0, 0, 1, .05f, .14f, .45f, .6f, .30f},
    {"LIVE",    O_PCM, 0, 0, 1, 0, 7, 4, 1.00f, 0, .5f, 1.f, .05f, 0, 0, 0, 0, 1, .02f, .10f, .15f, .4f, .30f},
    {"DUST",    O_PCM, 0, 0, 1, 0, 6, 2, 1.30f, 0, .5f, .8f, .05f, 0, 0, 0, 0, 1, .08f, .10f, .30f, .6f, .30f},
    {"LOW",     O_PCM, 0, 0, 1, 0, 3, 3, 0.70f, 0, .5f, 1.f, .05f, 0, 0, 0, 0, 1, .06f, .12f, .30f, .5f, .30f},
    {"HARD",    O_PCM, 0, 0, 1, 0, 5, 2, 1.12f, 0, .5f, .9f, .05f, 0, 0, 0, 0, 2.8f, .02f, .06f, .35f, .4f, .26f},
    {"TINY",    O_PCM, 0, 0, 1, 0, 2, 0, 1.45f, 0, .5f, .9f, .05f, 0, 0, 0, 0, 1, .10f, .08f, .30f, .6f, .30f},
    {"SCRAP",   O_PCM, 0, 0, 1, 0, 7, 3, 0.80f, 0, .5f, 1.f, .05f, 0, 0, 0, 0, 3.4f, .05f, .10f, .30f, .4f, .25f},
    {"PAPER",   O_PCM, 0, 0, 1, 0, 6, 4, 0.84f, 0, .5f, .8f, .05f, 0, 0, 0, 0, 1, .06f, .16f, .35f, .6f, .30f},
    {"SHARP",   O_PCM, 0, 0, 1, 0, 4, 3, 1.26f, 0, .5f, .9f, .05f, 0, 0, 0, 0, 1.4f, .04f, .05f, .25f, .5f, .28f},
    {"GRIT",    O_PCM, 0, 0, 1, 0, 1, 1, 0.80f, 0, .5f, 1.f, .05f, 0, 0, 0, 0, 3.6f, .04f, .10f, .35f, .4f, .25f}},
    { /* basses: a the sub's share */
    {"HOUSE",   O_SAW, 2, F_LP4, 0, .10f, .70f, 0, 0, .001f, .26f, .55f, .050f, 3.0f, .30f, 2.6f, .16f, 1.7f, 0, 0,    .35f, 0, .62f},
    {"SUB 8",   O_SUB, 0, F_OFF, 0, 0,    1.0f, 0, 0, .002f, .90f, .75f, .090f, 0,    0,    0,    0,    1.8f, 0, 0,    .20f, 0, .80f},
    {"ACID",    O_SAW, 1, F_LP4, 0, 0,    .22f, 0, 0, .001f, .30f, .50f, .030f, 2.7f, .86f, 3.0f, .17f, 2.6f, .10f, .04f, .25f, 0, .52f},
    {"REESE",   O_SAW, 3, F_LP4, 0, .24f, .75f, 0, 0, .004f, .90f, .90f, .090f, 3.9f, .20f, .6f,  .40f, 2.1f, 0, .03f, .45f, .5f, .58f},
    {"PSY",     O_SAW, 1, F_LP4, 0, 0,    .55f, 0, 0, .001f, .11f, .45f, .018f, 2.9f, .34f, 2.7f, .06f, 1.9f, 0, 0,    .10f, 0, .66f},
    {"GROWL",   O_GROWL, 0, F_LP4, 0, 0,  .70f, 2.0f, 5.5f, .003f, .90f, .90f, .050f, 4.9f, .46f, 0, .3f, 2.8f, .02f, .05f, .40f, .4f, .50f},
    {"DONK",    O_FM,  1, F_OFF, 0, 0,    1.0f, 2.6f, .12f, .001f, .22f, .30f, .050f, 0,  0,    0,    .09f, 1.6f, .02f, .02f, .30f, 0, .70f},
    {"RUMBLE",  O_RUMBLE, 0, F_LP4, 0, 0, .90f, .55f, 0, .006f, .28f, .60f, .080f, 1.9f, .15f, .9f, .22f, 2.4f, 0, .10f, .62f, 0, .78f},
    {"TECHNO",  O_SAW, 1, F_LP4, 0, 0,    .60f, 0, 0, .001f, .14f, .25f, .030f, 2.4f, .42f, 2.4f, .09f, 2.2f, .02f, .03f, .30f, 0, .62f},
    {"DUB",     O_SQR, 1, F_LP4, 0, 0,    .80f, 0, 0, .004f, .50f, .70f, .070f, 1.7f, .10f, .8f,  .20f, 1.5f, .02f, .03f, .30f, 0, .70f},
    {"HARD",    O_SAW, 2, F_LP4, 0, .14f, .60f, 0, 0, .001f, .22f, .55f, .040f, 3.4f, .52f, 2.4f, .12f, 5.0f, .02f, .04f, .40f, 0, .46f},
    {"FOLD",    O_FOLD,1, F_LP,  0, 0,    .60f, .35f, 1.1f, .001f, .30f, .50f, .050f, 5.4f, .1f, 0, .14f, 1.8f, .03f, .03f, .30f, 0, .58f},
    {"BROKEN",  O_BIT, 3, F_LP,  0, 0,    .70f, 0, 0, .001f, .26f, .60f, .040f, 4.8f, .2f, .8f, .12f, 1.6f, .04f, .04f, .25f, 0, .50f},
    {"DRONE",   O_SAW, 3, F_LP4, 0, .12f, .70f, 0, 0, .020f, 1.5f, .95f, .160f, 2.3f, .30f, .4f,  .60f, 1.8f, .02f, .06f, .45f, 0, .62f},
    {"KNOTS",   O_FM,  1, F_OFF, 0, 0,    .50f, 4.4f, .12f, .001f, .16f, .30f, .040f, 0, 0, 0, .06f, 2.0f, .03f, .03f, .30f, 0, .62f},
    {"SQUELCH", O_SQR, 1, F_LP4, 0, 0,    .22f, 0, 0, .001f, .28f, .50f, .030f, 2.5f, .88f, 3.2f, .15f, 2.4f, .10f, .04f, .25f, 0, .50f}},
    { /* chords */
    {"SUPERSAW",O_SAW, 3, F_LP,  0, .30f, 0, 0, 0,    .004f, .70f, .85f, .16f, 6.9f, .10f, .9f,  .30f, 1.1f, .10f, .22f, .75f, 1, .42f},
    {"WARM PAD",O_SAW, 2, F_LP4, 0, .16f, 0, 0, 0,    .380f, 2.0f, .90f, .80f, 3.9f, .12f, .8f,  1.6f, 1.0f, .10f, .40f, .60f, 1, .50f},
    {"ORGAN",   O_ORGAN,0,F_OFF, 0, 0,    .6f, 0, 0,  .002f, .24f, .45f, .070f, 0,   0,    0,    0,    1.4f, .10f, .16f, .50f, .5f, .40f},
    {"PIANO",   O_PIANO,0,F_LP,  0, 0,    1.0f, 1.9f, 0, .001f, .85f, .10f, .16f, 6.4f, 0, 1.2f, .35f, 1.2f, .08f, .20f, .50f, .5f, .46f},
    {"RAVE",    O_SQR, 2, F_LP4, 0, .10f, 0, 0, 0,    .001f, .20f, .12f, .090f, 4.3f, .32f, 2.4f, .16f, 1.7f, .22f, .22f, .50f, .8f, .42f},
    {"RHODES",  O_FM,  1, F_OFF, 0, 0,    1.0f, .75f, 0, .002f, 1.3f, .18f, .22f, 0,  0,    0,    .60f, 1.3f, .12f, .24f, .45f, .5f, .40f},
    {"STRINGS", O_SAW, 3, F_HP,  0, .20f, 0, 0, 0,    .130f, 1.4f, .90f, .45f, 2.7f, .05f, 0,    1,    1.0f, .10f, .38f, .65f, 1, .34f},
    {"CHOIR",   O_VOWEL,2,F_OFF, 0, .16f, .02f, 0, 0, .200f, 1.6f, .90f, .55f, 0,    0,    0,    0,    1.0f, .12f, .46f, .60f, .8f, .62f},
    {"DUB CHORD",O_SAW,2, F_LP4, 0, .10f, 0, 0, 0,    .001f, .16f, .02f, .14f, 3.4f, .30f, 1.8f, .12f, 1.5f, .55f, .34f, .40f, .7f, .46f},
    {"STAB",    O_SQR, 1, F_LP4, 0, 0,    0, .32f, 0, .001f, .10f, .05f, .06f, 4.0f, .40f, 2.2f, .08f, 2.4f, .24f, .22f, .40f, .6f, .40f},
    {"ALLOY",   O_FM,  1, F_OFF, 0, 0,    1.41f, 1.6f, 0, .001f, .40f, .10f, .18f, 0, 0, 0, .16f, 1.4f, .26f, .32f, .40f, .6f, .36f},
    {"CLOUD",   O_GRAIN,4,F_OFF, 0, 0,    9.f, 0, 0,  .100f, 2.0f, .90f, .50f, 0, 0, 0, 0, 1.0f, .20f, .46f, .55f, .9f, .44f},
    {"GLASS PAD",O_FM, 1, F_OFF, 0, 0,    2.0f, .60f, 0, .300f, 2.0f, .85f, .70f, 0, 0, 0, 2.0f, 1.0f, .16f, .46f, .55f, .7f, .36f},
    {"DARK PAD",O_SAW, 3, F_LP4, 0, .22f, 0, 0, 0,    .250f, 2.0f, .90f, .60f, 2.7f, .28f, .6f, 1.2f, 1.4f, .10f, .40f, .60f, 1, .50f},
    {"BOWED",   O_FOLD,1, F_LP,  0, 0,    0, .30f, .5f, .160f, 1.6f, .90f, .45f, 6.0f, .05f, 0, .8f, 1.1f, .14f, .40f, .55f, .8f, .36f},
    {"BREATH",  O_VOWEL,2,F_OFF, 0, .10f, .35f, 0, 0, .120f, 1.6f, .90f, .50f, 0, 0, 0, 0, 1.0f, .16f, .50f, .55f, .8f, .5f}},
    { /* leads */
    {"SUPERLEAD",O_SAW,5, F_LP,  0, .34f, 0, 0, 0,    .003f, .50f, .80f, .14f, 7.4f, .12f, .6f,  .25f, 1.3f, .26f, .24f, .45f, 1, .40f},
    {"SQUARE",  O_SQR, 1, F_LP,  0, .06f, 0, 0, 0,    .002f, .35f, .65f, .10f, 6.0f, .18f, 1.2f, .20f, 1.3f, .28f, .20f, .35f, .3f, .40f},
    {"BELL",    O_FM,  2, F_OFF, 0, 0,    3.5f, .85f, 0, .001f, 1.0f, .10f, .40f, 0,  0,    0,    .45f, 1.0f, .30f, .34f, .35f, .6f, .40f},
    {"VOX",     O_VOWEL,3,F_OFF, 0, .12f, .05f, 1, 0, .012f, .60f, .85f, .09f, 0,    0,    0,    0,    1.2f, .28f, .30f, .40f, .5f, .74f},
    {"SCREAM",  O_SAW, 2, F_LP4, 0, .08f, 0, 0, 0,    .001f, .30f, .60f, .06f, 4.0f, .80f, 2.8f, .22f, 3.0f, .24f, .16f, .30f, .3f, .36f},
    {"HOOVER",  O_HOOVER,3,F_LP, 0, .28f, 0, 0, 0,    .006f, .60f, .90f, .12f, 6.8f, .10f, 0,    .30f, 1.7f, .18f, .22f, .45f, 1, .36f},
    {"WHISTLE", O_WHISTLE,0,F_OFF,0, 0,   .10f, 0, 0, .020f, .50f, .90f, .12f, 0,    0,    0,    0,    1.0f, .32f, .30f, .30f, .2f, .40f},
    {"GLIDE",   O_SQR, 2, F_LP4, 0, .12f, 0, 0, 0,    .004f, .80f, .80f, .16f, 4.8f, .20f, 1.0f, .40f, 1.4f, .30f, .28f, .40f, .6f, .42f},
    {"SYNC",    O_SYNC,1, F_LP,  0, 0,    2.0f, 3.0f, 0, .002f, .40f, .70f, .10f, 7.0f, .05f, 0, .22f, 1.6f, .24f, .20f, .35f, .4f, .42f},
    {"FOLD",    O_FOLD,2, F_LP,  0, 0,    0, .45f, 1.3f, .002f, .45f, .70f, .12f, 7.0f, .05f, 0, .25f, 1.3f, .26f, .24f, .35f, .5f, .38f},
    {"RADIO",   O_RADIO,1,F_BP,  0, 0,    .5f, 0, .02f, .008f, .60f, .80f, .12f, 5.2f, .30f, .6f, .3f, 1.6f, .32f, .34f, .30f, .5f, .5f},
    {"BROKEN",  O_BIT, 0, F_LP,  0, 0,    0, 0, 0,    .001f, .30f, .60f, .06f, 6.4f, .10f, 0, .2f, 1.2f, .30f, .20f, .30f, .4f, .34f},
    {"SWARM",   O_GRAIN,4,F_OFF, 0, 0,    26.f, 0, 0, .004f, .60f, .80f, .14f, 0, 0, 0, 0, 1.2f, .28f, .36f, .35f, .8f, .42f},
    {"SIREN",   O_SQR, 1, F_BP,  0, 0,    0, .5f, 0,  .010f, .80f, .90f, .12f, 5.0f, .55f, .8f, .5f, 2.2f, .34f, .34f, .30f, .4f, .42f},
    {"THIN",    O_SQR, 1, F_LP,  0, 0,    0, .12f, 0, .001f, .24f, .45f, .07f, 6.6f, .20f, 1.0f, .16f, 1.2f, .32f, .22f, .30f, .3f, .40f},
    {"RAZOR",   O_SAW, 3, F_LP4, 0, .22f, 0, 0, 0,    .001f, .40f, .75f, .08f, 5.0f, .55f, 1.8f, .2f, 5.0f, .20f, .20f, .35f, .7f, .32f}},
    { /* plucks */
    {"PLUCK",   O_SAW, 2, F_LP4, 0, .14f, 0, 0, 0,    .001f, .26f, .05f, .12f, 3.2f, .22f, 3.4f, .13f, 1.2f, .34f, .24f, .45f, .8f, .46f},
    {"GLASS",   O_FM,  2, F_OFF, 1, 0,    2.0f, 1.5f, 0, .001f, .45f, .0f, .20f, 0,   0,    0,    .12f, 1.0f, .36f, .32f, .35f, .6f, .36f},
    {"MARIMBA", O_MODAL,0,F_OFF, 1, 0,    0, 0, 0,    .001f, .40f, .0f, .20f, 0,    0,    0,    0,    1.0f, .28f, .26f, .30f, .4f, .46f},
    {"CHIP",    O_SQR, 1, F_LP,  0, 0,    0, .30f, 0, .001f, .14f, .20f, .05f, 7.2f, 0,    0,    0,    1.0f, .34f, .14f, .30f, .4f, .32f},
    {"STRING",  O_STRING,0,F_OFF,1, 0,    0, 0, 0,    .001f, 1.2f, .0f, .20f, 0,    0,    0,    0,    1.1f, .28f, .26f, .35f, .5f, .60f},
    {"GATE",    O_SAW, 3, F_LP,  0, .26f, 0, 0, 0,    .002f, .12f, .50f, .05f, 6.0f, .15f, 1.4f, .10f, 1.3f, .26f, .20f, .55f, 1, .34f},
    {"MALLET",  O_MODAL,1,F_OFF, 1, 0,    0, 0, 0,    .001f, .80f, .0f, .30f, 0,    0,    0,    0,    1.0f, .32f, .34f, .30f, .6f, .40f},
    {"ACID SEQ",O_SAW, 1, F_LP4, 0, 0,    0, 0, 0,    .001f, .16f, .30f, .04f, 3.4f, .74f, 2.8f, .11f, 2.2f, .28f, .16f, .35f, .4f, .38f},
    {"BLIP",    O_FM,  1, F_OFF, 1, 0,    1.0f, .3f, 0, .001f, .10f, 0, .05f, 0, 0, 0, .04f, 1.0f, .40f, .30f, .25f, .6f, .40f},
    {"DUB",     O_SQR, 1, F_LP4, 0, 0,    0, .4f, 0,  .001f, .12f, .02f, .10f, 3.0f, .30f, 2.0f, .08f, 1.3f, .60f, .34f, .35f, .5f, .46f},
    {"CODE",    O_BIT, 0, F_LP,  0, 0,    0, 0, 0,    .001f, .10f, .10f, .04f, 7.0f, 0, 0, .1f, 1.0f, .34f, .20f, .25f, .7f, .30f},
    {"MORSE",   O_RADIO,1,F_BP,  0, 0,    1.0f, 0, .03f, .001f, .12f, .10f, .05f, 5.4f, .30f, 0, .1f, 1.4f, .40f, .30f, .25f, .6f, .5f},
    {"SPARKS",  O_GRAIN,4,F_OFF, 0, 0,    40.f, 0, 0, .001f, .22f, .05f, .10f, 0, 0, 0, 0, 1.0f, .36f, .40f, .30f, 1, .44f},
    {"CLICKS",  O_DUST,0, F_BP,  0, 0,    260.f, 0, 0, .001f, .06f, .05f, .04f, 5.2f, .72f, 0, .1f, 1.6f, .36f, .34f, .20f, .9f, .6f},
    {"BOLTS",   O_METAL,0,F_OFF, 1, 0,    1.83f, 2.2f, .3f, .001f, .16f, 0, .08f, 0, 0, 0, .06f, 1.2f, .34f, .34f, .25f, .7f, .36f},
    {"SYNC",    O_SYNC,1, F_LP,  0, 0,    1.5f, 4.5f, 0, .001f, .16f, .15f, .06f, 6.8f, .05f, 0, .09f, 1.4f, .30f, .20f, .35f, .5f, .40f}},
    { /* fx: every song uses all of them */
    {"RISER",   O_RISE,   0, F_BP, 0, 0, 0, 0, 0, .01f, 9, 1, .06f, 5.0f, .45f, 0, 0, 1, .10f, .30f, .35f, 1, .34f},
    {"TONE UP", O_TONE,   3, F_LP, 0, .22f, 0, 0, 0, .01f, 9, 1, .05f, 5.0f, .30f, 0, 0, 1.4f, .10f, .25f, .40f, 1, .20f},
    {"CRASH",   O_PCM,    0, 0, 1, 0, 0, 0, 0, 0, .5f, 1, .05f, 0, 0, 0, 0, 1, .02f, .24f, .20f, .4f, .34f},
    {"SWELL",   O_RISE,   1, F_HP, 0, 0, 0, 0, 0, .01f, 9, 1, .02f, 5.6f, .10f, 0, 0, 1, 0, .22f, .10f, 1, .30f},
    {"IMPACT",  O_IMPACT, 0, F_OFF, 1, 0, 0, 0, 0, .001f, 1.6f, 0, .20f, 0, 0, 0, 0, 1.6f, .05f, .50f, 0, .3f, .56f},
    {"FALL",    O_RISE,   2, F_BP, 0, 0, 0, 0, 0, .003f, 9, 1, .30f, 8.0f, .40f, 0, 0, 1, .12f, .36f, .35f, 1, .26f},
    {"LASER",   O_LASER,  0, F_OFF, 1, 0, 0, 0, 0, .001f, .45f, 0, .10f, 0, 0, 0, 0, 1, .34f, .26f, .20f, .5f, .22f},
    {"SHOUT",   O_SHOUT,  3, F_OFF, 1, .30f, .12f, 0, 0, .008f, .20f, 0, .08f, 0, 0, 0, 0, 1.6f, .10f, .34f, .20f, .8f, .55f},
    {"SUB DROP",O_IMPACT, 1, F_OFF, 1, 0, 0, 0, 0, .001f, 2.6f, 0, .30f, 0, 0, 0, 0, 1.4f, 0, .10f, 0, .2f, .56f},
    {"GLITCH",  O_BIT,    4, F_LP, 0, 0, 0, 0, 0, .001f, 9, 1, .02f, 7.0f, 0, 0, 0, 1, .16f, .20f, .20f, .8f, .24f},
    {"SWIRL",   O_GRAIN,  4, F_OFF, 0, 0, 14.f, 0, 0, .20f, 9, 1, .40f, 0, 0, 0, 0, 1, .20f, .50f, .30f, 1, .30f},
    {"HISS",    O_NOISE,  2, F_HP, 0, 0, 0, 0, 0, .20f, 9, 1, .30f, 6.0f, .1f, 0, 0, 1, .10f, .20f, .50f, 1, .14f},
    {"SHORTWAVE",O_RADIO, 1, F_BP, 0, 0, .3f, 0, .2f, .30f, 9, 1, .40f, 5.0f, .3f, 0, 0, 1.4f, .20f, .30f, .30f, .8f, .30f},
    {"ANVIL",   O_METAL,  0, F_OFF, 1, 0, 1.31f, 4.0f, .4f, .001f, .7f, 0, .20f, 0, 0, 0, .2f, 1.6f, .20f, .60f, 0, .6f, .40f},
    {"DIVE",    O_LASER,  1, F_OFF, 1, 0, 0, 0, 0, .001f, 1.4f, 0, .20f, 0, 0, 0, 0, 1.4f, .20f, .30f, .20f, .4f, .30f},
    {"EXHALE",  O_VOWEL,  3, F_OFF, 0, .2f, .7f, 0, 0, .30f, 9, 1, .40f, 0, 0, 0, 0, 1, .16f, .50f, .30f, .8f, .4f}}};
static const f32 GAIN[NCH * 16] = {
#include "gains.h"
};
const char *ins_name(int ch, int i) { return INS[ch & 7][i & 15].name; }

/* ---- voices: each channel has its own ---- */
#define NSONG 28                         /* the song's voices; the rest are for what is played on top */
#define NLIVE 6
#define NV (NSONG + NLIVE)
#define HELD (1 << 30)
#define NLINE 4
#define LINE 1024
static const uint8_t V0[NCH + 1] = {0, 2, 5, 12, 14, 16, 19, 24, 28};
typedef struct {
    uint8_t on, ch, ins, stage, start, stop, nn, how, slide, pcm, half, live, key;    /* stage 0 attack, 1 decay and sustain, 2 release, 3 faded out within some ms */
    int32_t gate, n;                                 /* frames until it is let go; how old, in frames */
    uint32_t age, w, ct, ph[15], ns, pos, pend;
    f32 note[5], to[5], vel, amp, fenv, t, g1, gl, gr, len, z1, z2, z3, s1[2], s2[2], s3[2], s4[2], fm[6], pa[5], hold, ll, lr, tl, tr;
    int32_t ap, ai, apre, frac;                      /* the sample's reader */
    int line, rp;
} Voice;
static Voice vo[NV] EM_POOL;
static int16_t lines[NLINE][LINE] EM_POOL;
static int next_line;

/* ---- the place in the song ---- */
static volatile int want_play = -1, playing, busy, ended;
static f32 pos, spt;                                 /* ticks */
static uint32_t evi, ages, seed;
static volatile uint32_t tick_;
static volatile f32 kick_;
void em_panic(void) { want_play = 0; playing = 0; }
static volatile int want_seek = -1;
static volatile int tempo_, semi_, swing_ = -1, loop_a, loop_n, arp_m, arp_r = 4, arp_o = 1;
void eng_tune(int bpm, int semi, int swing) { tempo_ = bpm; semi_ = semi; swing_ = swing; }
static f32 hand_(int k, int v)                       /* 0, once, three times; echo and space: 0, the song's own, 200 % */
{
    int b = k == H_ECHO ? song.wete : k == H_SPACE ? song.wets : 0;
    return v <= 50 ? (f32)v * 0.02f : 1 + (f32)(v - 50) * (b ? 0.02f * (200.0f / (f32)b - 1) : 0.04f);
}
FN f32 hand(int k) { return hand_(k, eng_hand[k]); }
int eng_hand_pct(int k, int v)
{
    int b = k == H_ECHO ? song.wete : k == H_SPACE ? song.wets : k == H_SIZE ? song.room : k == H_FB ? song.efb : 0, r;
    if (k == H_PUMP) { for (b = r = 0; r < song.npart; r++) { const Cv *g = &song.part[r].g[G_PUMP]; if (g->a > b) b = g->a; if (g->b > b) b = g->b; } r = (int)((f32)b * hand_(k, v) + 0.5f) + (v > 50 ? (v - 50) * 4 / 5 : 0); return r > 100 ? 100 : r; }      /* where the song pumps most */
    if (k == H_SIZE) r = b + (v - 50) * 5 / 2; else r = (int)((f32)b * hand_(k, v) * (song.dry && k == H_ECHO ? 0.12f : song.dry && k == H_SPACE ? song.dry == 2 ? 0.04f : 0.10f : 1.0f) + 0.5f);      /* (the dry songs send hardly anything) */
    return r < 0 ? 0 : k == H_SIZE && r > 118 ? 118 : k == H_FB && r > 90 ? 90 : r;
}
/* a clock from outside: where it says we are, smoothed (its messages come in milliseconds, a beat has twenty-four) */
volatile uint8_t eng_sync, eng_notes, eng_local = 1, eng_chan[NCH + 1] = {1, 2, 3, 4, 5, 6, 7, 8, 9}, eng_hand[NHAND] = {50, 50, 50, 0, 50, 50};
void (*eng_midi_out)(uint32_t pkt);
static volatile uint32_t xT, xlast, xnow; static volatile f32 xper; static volatile int xn, xgood, xarm, xspp = -1, xl, want_off;
static f32 xbpm, xadv; static volatile int xb; static volatile int xon;
void eng_time(uint32_t t) { xnow = t; }
int eng_clocked(void) { return xon; }
volatile uint8_t eng_slice;
int eng_bpm(void) { return xon ? (int)(xbpm + 0.5f) : tempo_ ? tempo_ : song.bpm ? song.bpm : 125; }
int eng_midi_in(uint32_t pkt, uint32_t t)
{
    uint32_t st = pkt >> 8 & 255u; int go = 0;
    if (eng_sync != 1) return 0;
    if (st == 0xF8) {
        uint32_t d = t - xlast; f32 e;
        if (d < 180000u || d > 2200000u) { if (d >= 180000u) xgood = 0; xT = t; }
        else if (!xgood) { xper = (f32)(int32_t)d; xT = t; xgood = 1; }
        else {
            e = (f32)(int32_t)(t - xT) - xper;
            if (absf(e) > xper * 0.6f) { xper = (f32)(int32_t)d; xT = t; xgood = 1; }
            else { f32 k = xgood < 12 ? 0.10f : 0.02f; xT = xT + (uint32_t)(int32_t)(xper + e * 0.25f); xper = xper + e * k; if (xgood < 1000) xgood = xgood + 1; }
        }
        xlast = t; xn = xn + 1;
        if (xarm) {                                  /* the first clock after START is the first of the song */
            xn = 0; xb = 0; xT = t; xadv = 0; xl = 1;
            if (xspp >= 0) { want_off = xspp % 16 * 12; want_seek = xspp / 16; xspp = -1; }
            xarm = 0; go = 1;
        }
    } else if (st == 0xFA) { xspp = 0; xarm = 1; }
    else if (st == 0xFB) xarm = 1;
    else if (st == 0xFC) { xarm = 0; go = 2; }
    else if (st == 0xF2) { if (!playing) xspp = (int)((pkt >> 16 & 127u) | (pkt >> 24 & 127u) << 7); }
    return go;
}
void eng_loop(int bar, int bars) { loop_n = 0; loop_a = bar; loop_n = bars; }
static volatile f32 live_lev = 1;
#ifdef EM_EXPORT
static int stem_;                                    /* 1 a layer, 2 the roll */
#define STEM_ stem_
#else
#define STEM_ 0
#endif
#define QN 32
static volatile uint32_t q_in[QN], qi_w, qi_r;       /* the keys: note, velocity, instrument, key, down */
void eng_live(int key, int down, int ch, int in, int note, int vel)
{
    if (qi_w - qi_r >= QN) return;
    q_in[qi_w % QN] = (uint32_t)(note & 127) | (uint32_t)(vel & 127) << 7 | (uint32_t)(ch & 7) << 14 | (uint32_t)(in & 15) << 17 | (uint32_t)(key & 31) << 21 | (uint32_t)(down != 0) << 26;
    qi_w = qi_w + 1;
}
void eng_live_level(int pct) { live_lev = (f32)pct * (1.0f / 80.0f); }
static volatile int want_quiet;
void eng_live_off(void) { want_quiet = 1; }
void eng_arp(int mode, int rate, int oct) { if (!mode != !arp_m) want_quiet = 1; arp_m = mode; arp_r = rate; arp_o = oct; }
void eng_seek(uint32_t bar) { want_seek = (int)bar; }
void eng_play(int on) { ended = 0; busy = 1; playing = on; want_play = on; }
int eng_playing(void) { return playing; }
int eng_idle(void) { return !busy; }
uint32_t eng_tick(void) { return tick_; }
int eng_ended(void) { int e = ended; ended = 0; return e; }
f32 eng_beat(void) { return kick_; }
static volatile int level = 0;                       /* a processor with too much to do: 1, 2: fewer saws, never a stutter */
static int lavg, lrest;
void em_load(int pct)
{
    lavg += imin(pct, 200) - lavg / 8;
    if (lavg > 86 * 8) { if (level < 2 && ++lrest > 6) { level = level + 1; lrest = 0; } }
    else if (lavg < 60 * 8 && level) { if (++lrest > 900) { level = level - 1; lrest = 0; } }
    else lrest = 0;
}

FN f32 sclip(f32 x) { return x > 1.5f ? 1.0f : x < -1.5f ? -1.0f : x - x * x * x * (4.0f / 27.0f); }
FN f32 sin32(uint32_t p)
{
    f32 x = (f32)(int32_t)p * (1.0f / 2147483648.0f), y = 4.0f * x * (1.0f - absf(x));
    return 0.225f * (y * absf(y) - y) + y;
}
FN uint32_t inc(f32 hz) { return (uint32_t)(int32_t)(hz * (4294967296.0f / FS)); }
FN f32 nz1(uint32_t *s) { return (f32)(int32_t)rng(s) * (1.0f / 2147483648.0f); }
/* a step of a saw into a whole number sum (2^26 is 1): two additions a sample; the corner is rounded where it falls */
EM_HOT static uint32_t saws(int32_t *o, uint32_t ph, uint32_t in, int neg)
{
    uint32_t u = ph + 0x80000000u, p = ph;
    f32 iin = 1.0f / (f32)(int32_t)(in | 1u);
    int32_t i, k;
    if (neg) for (i = 0; i < CS; i += 4) { p += in; o[i] -= (int32_t)p >> 5; p += in; o[i + 1] -= (int32_t)p >> 5; p += in; o[i + 2] -= (int32_t)p >> 5; p += in; o[i + 3] -= (int32_t)p >> 5; }
    else for (i = 0; i < CS; i += 4) { p += in; o[i] += (int32_t)p >> 5; p += in; o[i + 1] += (int32_t)p >> 5; p += in; o[i + 2] += (int32_t)p >> 5; p += in; o[i + 3] += (int32_t)p >> 5; }
    for (k = 0; ; ) {
        uint32_t left = ~u, n = left < in ? 0u : left / in;
        f32 t, q;
        k += (int32_t)n;
        if (k > CS) break;
        u += (n + 1u) * in;
        t = (f32)(int32_t)(u >> 1) * 2.0f * iin;
        if (k < CS) { q = 1 - t; q = q * q * 67108864.0f; o[k] += neg ? -(int32_t)q : (int32_t)q; }
        if (k > 0) { q = t * t * 67108864.0f; o[k - 1] -= neg ? -(int32_t)q : (int32_t)q; }
        k++;
    }
    return p;
}

/* ---- what both cores read, worked out once a block ---- */
static f32 bl[2][256], br[2][256], be[2][256], bs[2][256], ta[2][CS], tb[2][CS];
static int32_t sa_[2][CS], sb_[2][CS];
static f32 pump_[MAXC + 1], pt = 9, chl[NCH][MAXC + 1], chc[NCH][MAXC + 1], chp[NCH + 1][NPAR], m_lp = 255, m_bits, m_verb = 1, m_hp, m_wash;
static int nc;
static f32 live_now = 1, you_[MAXC + 1] = {1, 1, 1, 1, 1, 1, 1, 1, 1};
static volatile uint32_t fx_on;           /* what is punched in */
static volatile int fx_tape = -1;
static f32 beat_s = 0.5f;
static const f32 VOW[5][6] = {{730, 1090, 2440, 1.0f, .55f, .20f}, {530, 1840, 2480, 1.0f, .44f, .26f}, {300, 2290, 3010, 1.0f, .32f, .28f}, {500, 880, 2410, 1.0f, .42f, .10f}, {325, 800, 2240, 1.0f, .26f, .08f}};
static const f32 PART[2][5] = {{1, 3.93f, 9.55f, 16.2f, 2.01f}, {1, 2.76f, 5.40f, 8.93f, 2.01f}};
static const f32 UN[6][5] = {{0}, {0}, {-1, 1}, {-1, .07f, 1}, {-1, -.36f, .42f, 1}, {-1, -.46f, .05f, .53f, 1}};
static const int8_t IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
static const int16_t ST[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};

static volatile int8_t swap[NCH] = {-1, -1, -1, -1, -1, -1, -1, -1};
static volatile int8_t last_in[NCH];
int eng_sounds(int ch) { return last_in[ch & 7]; }
static volatile f32 layer_[NCH] = {1, 1, 1, 1, 1, 1, 1, 1};
void eng_swap(int ch, int in) { swap[ch & 7] = (int8_t)in; }
int eng_swapped(int ch) { return swap[ch & 7]; }
void eng_layer(int ch, int pct) { f32 v = (f32)pct * (1.0f / 80.0f); layer_[ch & 7] = v * v; }
/* ---- notes out: what begins says for how long, and its end is sent when that is over ---- */
#define NMO 40
static struct { f32 left; uint8_t ch, note, key, on, tr; } mo[NMO];
static volatile uint32_t off_; static uint32_t was_off;      /* the tracks that are off */
void eng_mute(uint32_t off) { off_ = off & ((2u << NCH) - 1u); }
uint32_t eng_muted(void) { return off_; }
static volatile int mo_quiet; static f32 mclk; static int mplay;
void eng_midi_quiet(void) { mo_quiet = 1; }
static void mo_end(int i) { mo[i].on = 0; if (eng_midi_out) eng_midi_out(0x08u | (0x80u | mo[i].ch) << 8 | (uint32_t)mo[i].note << 16 | 64u << 24); }
static void mo_off(int key) { int i; for (i = 0; i < NMO; i++) if (mo[i].on && (key < 0 || mo[i].key == key)) mo_end(i); }
static void mo_real(uint32_t b) { if (eng_midi_out) eng_midi_out(0x0Fu | b << 8); }
#define NOKEY 255
static EM_SLOW void mo_note(const Ev *v, int ch, int in, int live, int key)
{
    static const uint8_t TOP_[5] = {42, 46, 51, 70, 54}, PC[8] = {63, 64, 60, 75, 56, 48, 45, 76};
    int n[5], nn = 1, k, i, b, mc = eng_chan[live ? NCH : ch]; f32 g = v->gate >= 200 ? (f32)((v->gate - 198) * 48) : (f32)v->gate;
    if (!mc || off_ >> (live ? NCH : ch) & 1u) return;
    n[0] = v->note + (live ? 0 : semi_);
    if (ch == C_KICK) n[0] = 36; else if (ch == C_SNARE) n[0] = in == 4 || in == 9 ? 37 : in == 0 || in == 7 || in == 10 || in == 13 ? 39 : 38; else if (ch == C_TOPS) n[0] = v->note < 5 ? TOP_[v->note] : PC[v->gate & 7]; else if (ch == C_FX) n[0] = 36 + in;
    if (ch == C_CHORD && !live) { const int8_t *x = song.vox[v->note]; nn = iclamp(x[0], 1, 5); for (k = 0; k < nn; k++) n[k] = x[k + 1] + semi_; }
    if (ch <= C_TOPS) g = 6;
    for (k = 0; k < nn; k++) {
        int p = iclamp(n[k], 0, 127);
        for (i = 0, b = -1; i < NMO; i++) { if (mo[i].on && mo[i].note == p && mo[i].ch == mc - 1) mo_end(i); if (!mo[i].on && b < 0) b = i; }
        if (b < 0) { b = 0; for (i = 1; i < NMO; i++) if (mo[i].left < mo[b].left) b = i; mo_end(b); }
        mo[b].on = 1; mo[b].note = (uint8_t)p; mo[b].ch = (uint8_t)(mc - 1); mo[b].key = (uint8_t)(live == 1 ? key : NOKEY); mo[b].left = live == 1 ? 1e9f : g; mo[b].tr = (uint8_t)(live ? NCH : ch);
        if (eng_midi_out) eng_midi_out(0x09u | (0x90u | (uint32_t)(mc - 1)) << 8 | (uint32_t)p << 16 | (uint32_t)imax(1, v->vel & 127) << 24);
    }
}
/* live 1: until its key is let go; 2: as long as it says */
static void start(const Ev *e, int at, int live, int key)
{
    int ch = e->ci & 7, i, b = -1, in = e->ci >> 3 & 15, how = e->note & 3, glide = 0;
    if (!live && ch != C_FX && swap[ch] >= 0 && (in == song.inst[0][ch] || in == song.inst[1][ch])) in = swap[ch];
    if (!live) last_in[ch] = (int8_t)in;
    if (eng_notes) mo_note(e, ch, in, live, key);
    if (ch == C_BASS) how = (int)(hash32((uint32_t)(e->t / 12 % 32) * 77u + song.number) >> 5 & 3u);
    const Ins *q = &INS[ch][in];
    Voice *x, *old = 0;
    int32_t g = e->gate >= 200 ? (e->gate - 198) * 48 : e->gate, v0 = live ? NSONG : V0[ch], v1 = live ? NV : V0[ch + 1];
    for (i = v0; i < v1; i++) if (vo[i].on && vo[i].stage != 3) {
        x = &vo[i];
        if (live && (x->ch != ch || (x->key != key && !(ch == C_BASS || (ch == C_TOPS && e->note <= K_OPEN && x->how <= K_OPEN))))) continue;
        if (live) ;
        else if (ch == C_TOPS) { if (!(e->note <= K_OPEN && x->how <= K_OPEN) && x->how != e->note) continue; }
        else if (ch == C_FX) { if (x->ins != in) continue; }
        else if (ch == C_PLUCK || (ch == C_LEAD && (e->vel & 128))) { if (x->to[0] != (f32)(e->note + semi_) && ch == C_PLUCK) continue; }
        if (!live && (ch == C_BASS || (ch == C_LEAD && in == 7))) { if ((e->vel & 128) && x->stage < 2 && x->ins == in) { old = x; glide = 1; continue; } }
        x->stage = 3; x->stop = (uint8_t)at;
        if (!old) old = x;
    }
    if (glide) {                                     /* the same voice goes on to another note */
        old->to[0] = (f32)(e->note + semi_); old->slide = 1; old->gate = (int32_t)((f32)g * spt); old->how = (uint8_t)how;
        if (in == 2 || in == 15) { old->fenv = maxf(old->fenv, 0.55f); }
        return;
    }
    for (i = v0; b < 0 && i < v1; i++) if (!vo[i].on) b = i;
    if (b < 0) { f32 m = 1e9f; for (i = v0; i < v1; i++) { f32 z = vo[i].amp * vo[i].vel + (vo[i].stage >= 2 ? 0.0f : 3.0f) - (f32)(int32_t)(ages - vo[i].age) * 0.01f; if (z < m) { m = z; b = i; } } }
    x = &vo[b];
    {
        if (x->on) { x->tl += x->ll; x->tr += x->lr; }       /* what was cut off here fades out under the new one */
        x->ll = x->lr = 0; x->live = (uint8_t)live; x->key = (uint8_t)key;
        x->on = 0; x->ch = (uint8_t)ch; x->ins = (uint8_t)in; x->stage = 0; x->start = (uint8_t)at; x->stop = 0; x->slide = 0;
        x->how = (uint8_t)(ch == C_TOPS ? e->note : how); x->hold = 0; x->w = rng(&seed); x->ct = 0;
        x->age = ++ages; x->n = 0; x->amp = 0; x->fenv = 1; x->t = 0; x->g1 = 0; x->z1 = x->z2 = x->z3 = 0;
        x->vel = (f32)(e->vel & 127) * (1.0f / 127.0f); x->gate = q->shot ? 1 << 30 : (int32_t)((f32)g * spt); x->len = (f32)g * spt * (1.0f / FS); if (live == 1) x->gate = HELD;
        x->ns = rng(&seed) | 1u;
        for (i = 0; i < 15; i++) x->ph[i] = q->osc == O_FM || q->osc == O_MODAL || q->osc == O_SUB || q->osc == O_KICK || q->osc == O_IMPACT || q->osc == O_PIANO || q->osc == O_LASER ? 0 : rng(&seed);
        for (i = 0; i < 2; i++) x->s1[i] = x->s2[i] = x->s3[i] = x->s4[i] = 0;
        for (i = 0; i < 6; i++) x->fm[i] = 0;
        for (i = 0; i < 5; i++) x->pa[i] = 1;
    }
    if (ch == C_CHORD && !live) { const int8_t *v = song.vox[e->note]; x->nn = (uint8_t)iclamp(v[0], 1, 5); for (i = 0; i < x->nn; i++) x->note[i] = x->to[i] = (f32)v[i + 1]; }
    else { x->nn = 1; x->note[0] = x->to[0] = (f32)e->note; }
    if (!live && semi_ && ch >= C_BASS && (ch != C_FX || in == 1)) for (i = 0; i < x->nn; i++) x->note[i] = x->to[i] = x->to[i] + (f32)semi_;
    if (q->osc == O_PCM) {
        int p = ch == C_SNARE ? PCM_SNARE + (int)q->a : ch == C_FX ? PCM_CRASH : e->note == K_CLOSED ? PCM_CLOSED + (int)q->a : e->note == K_OPEN ? PCM_OPEN + (int)q->b : e->note == K_RIDE ? PCM_RIDE : e->note == K_SHAKER ? PCM_SHAKER : e->note == K_TAMB ? PCM_TAMB : PCM_PERC + (int)(e->gate & 7);
        x->pcm = (uint8_t)p; x->pos = PCM[p].at * 2u; x->pend = x->pos + PCM[p].n; x->half = PCM[p].half; x->ap = 0; x->ai = 40; x->apre = 0; x->frac = 65536;
    }
    if (q->osc == O_STRING) { x->line = next_line; next_line = (next_line + 1) % NLINE; for (i = 0; i < NV; i++) if (i != b && vo[i].on && INS[vo[i].ch][vo[i].ins].osc == O_STRING && vo[i].line == x->line) vo[i].on = 0; for (i = 0; i < LINE; i++) lines[x->line][i] = 0; x->rp = 0; }
    if (ch == C_KICK && !live) pt = -(f32)at * TSTEP;
    x->on = 1;
}
static void let_go(int key)
{
    int i;
    mo_off(key);
    for (i = NSONG; i < NV; i++) if (vo[i].on && vo[i].key == key && vo[i].gate == HELD && !INS[vo[i].ch][vo[i].ins].shot) vo[i].gate = vo[i].amp > 0 ? 1 : 1200;      /* (a tap is still a note) */
}

EM_HOT static void voice_run(Voice *x, int core)
{
    const Ins *q = &INS[x->ch][x->ins];
    int c, i, j, k, ch = q->wide > 0.05f && q->osc != O_PCM && x->ch > C_BASS ? 2 : 1, osc = q->osc, nn = x->nn, ns = q->n;
    f32 *A = ta[core], *B = tb[core], kA, kD, kR, kF, pan = 0, pl, pr, ve = 0.15f + 0.85f * x->vel * x->vel, ech, rev;
    int32_t *SA = sa_[core], *SB = sb_[core];
    const f32 *cp = chp[x->live ? NCH : x->ch];      /* resonance, decay, drive, tone, echo: where the song's curves are */
    f32 td = cp[P_DEC], ton = cp[P_TON], drv = q->drive * cp[P_DRV], res = clampf(q->res + cp[P_RES], 0, 0.95f);
    kA = q->att < 0.0012f ? 1.0f : TSTEP / q->att;
    kD = 1 - exp2x(-TSTEP * 6.6f / maxf(q->dec * td, 0.01f));
    kR = 1 - exp2x(-TSTEP * 6.6f / maxf(q->rel * (x->live ? 1.0f : 0.5f + 0.5f * td), 0.01f));
    kF = 1 - exp2x(-TSTEP * 6.6f / maxf(q->fdec * td, 0.01f));
    if (level && ns > 2) ns -= level; if (ns < 1) ns = 1;
    if (x->ch == C_TOPS) pan = x->how == K_CLOSED ? 0.12f : x->how == K_OPEN ? -0.15f : x->how == K_SHAKER ? 0.45f : x->how == K_TAMB ? -0.45f : x->how == K_P1 ? -0.5f : x->how == K_P2 ? 0.5f : 0.2f;
    if (x->ch == C_PLUCK) pan = ((x->age & 1u) ? 0.35f : -0.35f) * q->wide;
    pl = sqrtfx(0.5f * (1 - pan)) * 1.414f; pr = sqrtfx(0.5f * (1 + pan)) * 1.414f;
    ech = (song.dry && !x->live ? q->echo * 0.12f : q->echo) + cp[P_ECHO]; rev = q->verb * (x->live ? 0.9f : m_verb); ech *= (f32)song.wete * 0.01f; rev *= (f32)song.wets * 0.01f;
    if (x->tl != 0 || x->tr != 0) {
        f32 a = x->tl, b = x->tr, *l = bl[core], *r = br[core];
        for (i = x->start * CS; i < nc * CS; i++) { l[i] += a; r[i] += b; a *= 0.985f; b *= 0.985f; }
        if (absf(a) + absf(b) < 1e-4f) a = b = 0;
        x->tl = a; x->tr = b;
    }
    c = x->start; x->start = 0;
    for (; c < nc; c++) {
        f32 hz, cut, g0, g1, d, dn, nt, co = x->live ? 0 : chc[x->ch][c];
        uint32_t in;
        if (x->stage == 3 && x->stop) { if (c < x->stop) goto still; x->stop = 0; }
    still:
        x->t += TSTEP;
        x->fenv -= x->fenv * kF - 1e-12f;       /* (here and below: never the tiny numbers that slow a processor down) */
        if (x->gate < 1 << 29) { x->gate -= CS; if (x->gate <= 0 && x->stage < 2) x->stage = 2; }
        if (x->stage == 0) { x->amp += kA; if (x->amp >= 1) { x->amp = 1; x->stage = 1; } }
        else if (x->stage == 1) x->amp += (q->sus - x->amp) * kD;
        else if (x->stage == 2) x->amp -= x->amp * kR;
        else if (!x->stop) x->amp *= 0.72f;
        if (osc == O_KICK) x->amp = x->stage == 3 ? x->amp : 1;
        
        g0 = x->g1; g1 = x->amp * ve * q->gain * GAIN[x->ch * 16 + x->ins] * (x->live ? live_now * you_[c + 1] * (x->ch == C_CHORD ? 0.6f : 1.0f) : chl[x->ch][c + 1]);
        if (q->duck > 0) g1 *= 1 - q->duck * (1 - pump_[c + 1]);
        x->g1 = g1;
        if (x->stage && x->amp < 0.0015f && (x->stage > 1 || q->sus < 0.0015f)) { x->on = 0; g1 = 0; }
        if (x->slide) { x->note[0] += (x->to[0] - x->note[0]) * 0.035f; if (absf(x->to[0] - x->note[0]) < 0.01f) { x->note[0] = x->to[0]; x->slide = 0; } }
        for (i = 0; i < CS; i++) A[i] = 0;
        if (ch == 2) for (i = 0; i < CS; i++) B[i] = 0;
        nt = x->note[0];
        if (x->ch == C_LEAD && x->len > 0.3f && x->t > 0.18f) nt += 0.16f * minf(1, (x->t - 0.18f) * 3) * sint(x->t * 5.4f);
        hz = clampf(440 * exp2x((nt - 69) * (1.0f / 12.0f)), 16, 9000);
        in = inc(hz);
        cut = q->cut + q->fenv * x->fenv * (0.55f + 0.45f * x->vel) + co + (nt - (x->ch == C_BASS ? 36 : 66)) * (0.4f / 12.0f);
        switch (osc) {
        case O_KICK: {
            f32 dec = q->dec * td, hold = q->sus, f0 = hz * (4294967296.0f / FS), e1 = x->z1, e2 = x->z2, a0, a1, k1, k2, dr = drv, nrm;
            uint32_t ph = x->ph[0], s = x->ns;
            if (x->n == 0) { e1 = q->a; e2 = q->b; x->pa[0] = 1; }
            k1 = exp2x(-1.443f / (0.0075f * FS)); k2 = exp2x(-1.443f / ((ns == 2 && q->n == 2 ? 0.075f : 0.034f) * FS));
            a0 = x->pa[0]; a1 = x->t < hold ? 1.0f : exp2x(-(x->t - hold) * 6.6f / dec); x->pa[0] = a1; a1 = (a1 - a0) * (1.0f / CS);
            nrm = 1 / sclip(minf(dr, 1.5f));
            for (i = 0; i < CS; i++) { ph += (uint32_t)(int32_t)minf(f0 * (1 + e1 + e2), 1.6e9f); e1 = e1 * k1 + 1e-15f; e2 = e2 * k2 + 1e-15f; a0 += a1; A[i] = sclip(sin32(ph) * dr * (q->n == 2 ? 0.35f + 0.65f * a0 : 1)) * nrm * a0; }
            if (q->n == 2) for (i = 0; i < CS; i++) { f32 y = sclip((A[i] + 0.18f * a0) * 2.6f); x->z3 += (y - x->z3) * 0.42f; A[i] = x->z3; }
            if (q->n == 1) for (i = 0; i < CS; i++) A[i] = sclip(A[i] * 1.25f) * 1.02f;
            if (q->n == 3) for (i = 0; i < CS; i++) { if ((i & 3) == 0) x->hold = (f32)(int32_t)(A[i] * 14.0f) * (1.0f / 14.0f); A[i] = A[i] * 0.4f + x->hold * 0.6f; }
            if (x->n < 160) for (i = 0; i < CS; i++) { f32 z = 1 - (f32)(x->n + i) * (1.0f / 160.0f), y = nz1(&s); x->fm[0] += (y - x->fm[0]) * 0.35f; A[i] += (y - x->fm[0]) * z * z * z * q->c * 0.7f; }
            x->ph[0] = ph; x->ns = s; x->z1 = e1; x->z2 = e2;
            cut = 8.8f + co;
            if (x->pa[0] < 0.001f) x->on = 0;
            break; }
        case O_PCM: {
            const Pcm *p = &PCM[x->pcm];
            f32 up = x->ch == C_SNARE ? (nt - 60) * (1.0f / 12.0f) : x->ch == C_TOPS ? (x->how >= K_P1 ? co * 0.0f : 0) : 0, g = p->g * (1.0f / 30000.0f) * (x->ch == C_TOPS ? (x->how >= K_P1 ? q->sus * 1.25f : x->how == K_RIDE ? 0.65f : x->how >= K_SHAKER ? 0.6f : 1.0f) : 1);
            f32 de = td < 0.97f && x->ch != C_FX ? exp2x(-(1 / td - 1) * 0.25f) : 1;
            int32_t st = (int32_t)(65536.0f * (x->half ? 0.5f : 1.0f) * exp2x(up) * (x->ch == C_FX ? 1 : q->c)), fr_ = x->frac, a = x->ap, id = x->ai, pr_ = x->apre;
            uint32_t po = x->pos, en = x->pend;
            for (i = 0; i < CS; i++) {
                while (fr_ >= 65536) {
                    int32_t n, s, df;
                    fr_ -= 65536; pr_ = a;
                    if (po >= en) { a = 0; continue; }
                    n = PCMD[po >> 1] >> ((po & 1u) << 2) & 15; po++;
                    s = ST[id]; df = s >> 3; if (n & 4) df += s; if (n & 2) df += s >> 1; if (n & 1) df += s >> 2;
                    a = n & 8 ? a - df : a + df; a = a > 32767 ? 32767 : a < -32768 ? -32768 : a;
                    id += IDX[n & 7]; id = id < 0 ? 0 : id > 88 ? 88 : id;
                }
                A[i] = ((f32)pr_ + (f32)(a - pr_) * (f32)fr_ * (1.0f / 65536.0f)) * g; fr_ += st;
            }
            if (de < 1) { x->hold += (1 - x->hold) * (1 - de); for (i = 0; i < CS; i++) A[i] *= 1 - x->hold; if (x->hold > 0.995f) x->on = 0; }
            if (po >= en && a == 0) x->on = 0;
            if (x->ch == C_TOPS || x->ch == C_SNARE) cut = 8.6f + co; else cut = 9;
            x->pos = po; x->ap = a; x->ai = id; x->apre = pr_; x->frac = fr_;
            break; }
        case O_SAW: case O_SQR: case O_HOOVER: case O_TONE: {
            f32 w = osc == O_HOOVER ? 0.5f + 0.32f * sint(x->t * 4.7f) : osc == O_SQR ? clampf((q->b > 0 ? q->b : 0.5f + 0.18f * sint(x->t * 0.7f + 0.1f)) * (1.4f - 0.4f * ton), 0.05f, 0.95f) : 0, mul = 1, sc, up = 0;
            int m = 0;
            if (osc == O_HOOVER) up = -3.5f * exp2x(-x->t * 26) + 0.10f * sint(x->t * 6.1f);
            if (osc == O_TONE) { f32 u = minf(1, x->t / maxf(x->len, 0.1f)); up = u * u * 12.0f; cut += 3.0f * u; }
            for (i = 0; i < CS; i++) SA[i] = SB[i] = 0;
            for (k = 0; k < nn; k++) {
                f32 h = nn > 1 ? 440 * exp2x((x->note[k] - 69) * (1.0f / 12.0f)) : hz;
                if (up != 0) h *= exp2x(up * (1.0f / 12.0f));
                for (j = 0; j < ns; j++, m++) {
                    uint32_t ii = inc(minf(h * (1 + UN[ns][j] * q->det * 0.0430f * mul * ton), 9000));
                    int32_t *O = (j + k) & 1 ? SB : SA;
                    if (osc == O_HOOVER && j == 1) ii >>= 1;
                    if (osc == O_SQR || osc == O_HOOVER) saws(O, x->ph[m] + ((uint32_t)(w * 65535.0f) << 16), ii, 1);
                    x->ph[m] = saws(O, x->ph[m], ii, 0);
                }
            }
            sc = (1.0f / 67108864.0f) * (nn * ns == 1 ? 1.0f : 1.35f * rsqrtf((f32)(nn * ns)));
            if (ch == 2 && m == 1) for (i = 0; i < CS; i++) A[i] = B[i] = (f32)(SA[i] + SB[i]) * sc;
            else if (ch == 2) for (i = 0; i < CS; i++) { f32 l = (f32)SA[i] * sc, r = (f32)SB[i] * sc; A[i] = l + 0.24f * r; B[i] = r + 0.24f * l; }
            else for (i = 0; i < CS; i++) A[i] = (f32)(SA[i] + SB[i]) * sc * 0.75f;
            break; }
        case O_FM: {                                 /* a: the modulator's ratio, b how much, c its own feedback; n 2: a second pair over it */
            f32 id = q->b * (0.35f + 0.65f * x->vel) * (0.10f + 0.90f * x->fenv) * (65536.0f / TAU) * exp2x(co * 0.35f) * ton, i0 = x->z1, di;
            if (x->n == 0) i0 = id;
            di = (id - i0) * (1.0f / CS); x->z1 = id;
            for (k = 0; k < nn; k++) {
                f32 h = nn > 1 ? 440 * exp2x((x->note[k] - 69) * (1.0f / 12.0f)) : hz, am = nn > 1 ? 1.25f * rsqrtf((f32)nn) : 1, ix = i0, *O = ch == 2 && (k & 1) ? B : A;
                uint32_t p = x->ph[k * 2], m = x->ph[k * 2 + 1], ii = inc(h), mi = inc(minf(h * q->a, 15000));
                for (i = 0; i < CS; i++) { p += ii; m += mi; ix += di; O[i] += sin32(p + (uint32_t)(int32_t)(sin32(m) * ix) * 65536u) * am; }
                x->ph[k * 2] = p; x->ph[k * 2 + 1] = m;
                if (q->n == 2 && ch == 2) { uint32_t p2 = x->ph[10], i2 = inc(minf(h * 2.005f, 15000)); f32 ae = 0.35f; for (i = 0; i < CS; i++) { p2 += i2; B[i] += A[i] * 0.8f + sin32(p2 + (uint32_t)(int32_t)(sin32(m) * ix * 0.5f) * 65536u) * ae; } x->ph[10] = p2; }
            }
            if (ch == 2 && nn > 1) for (i = 0; i < CS; i++) { f32 l = A[i], r = B[i]; A[i] = l * 0.8f + r * 0.45f; B[i] = r * 0.8f + l * 0.45f; }
            if (ch == 2 && nn == 1 && q->n != 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_PIANO: {                              /* hammered: a sine with three partials that die the faster the higher */
            f32 e1 = exp2x(-x->t * 3.5f), e2 = exp2x(-x->t * 9.0f), e3 = exp2x(-x->t * 60.0f), br_ = (0.4f + 0.6f * x->vel) * exp2x(co * 0.5f) * ton;
            for (k = 0; k < nn; k++) {
                f32 h = 440 * exp2x((x->note[k] - 69) * (1.0f / 12.0f)), am = 1.2f * rsqrtf((f32)nn), ix = br_ * q->b * (0.15f + e1) * (65536.0f / TAU), a2 = 0.45f * br_ * e2, a3 = 0.35f * e3, *O = k & 1 ? B : A;
                uint32_t p = x->ph[k * 3], m = x->ph[k * 3 + 1], z = x->ph[k * 3 + 2], ii = inc(h), mi = inc(h * 1.0015f), zi = inc(minf(h * 7.03f, 14000));
                for (i = 0; i < CS; i++) { f32 y; p += ii; m += mi; z += zi; y = sin32(m); O[i] += (sin32(p + (uint32_t)(int32_t)(y * ix) * 65536u) + sin32(p * 3u) * a2 + sin32(z) * a3) * am; }
                x->ph[k * 3] = p; x->ph[k * 3 + 1] = m; x->ph[k * 3 + 2] = z;
            }
            for (i = 0; i < CS; i++) { f32 l = A[i], r = B[i]; A[i] = l * 0.8f + r * 0.5f; B[i] = r * 0.8f + l * 0.5f; }
            break; }
        case O_ORGAN: {
            f32 e3 = 0.5f * exp2x(-x->t * 14), br_ = minf(1.4f, exp2x(co * 0.5f));
            for (k = 0; k < nn; k++) {
                f32 am = 0.75f * rsqrtf((f32)nn), *O = k & 1 ? B : A;
                uint32_t p = x->ph[k], ii = inc(440 * exp2x((x->note[k] - 69) * (1.0f / 12.0f)));
                for (i = 0; i < CS; i++) { p += ii; O[i] += (sin32(p) + (0.62f * sin32(p * 2u) + 0.42f * sin32(p * 3u) + 0.20f * sin32(p * 4u) + e3 * sin32(p * 6u)) * br_) * am; }
                x->ph[k] = p;
            }
            for (i = 0; i < CS; i++) { f32 l = A[i], r = B[i]; A[i] = l * 0.8f + r * 0.5f; B[i] = r * 0.8f + l * 0.5f; }
            break; }
        case O_STRING: {
            int16_t *D = lines[x->line];
            f32 len = clampf(FS / hz - 0.5f, 4, LINE - 4), damp = 1 - 0.30f * minf(1, 300.0f / hz), y = x->z1, fbk = exp2x(-6.0f / (hz * q->dec)), lpz = x->z2, br_ = clampf(0.45f * exp2x(co * 0.6f), 0.08f, 1);
            int li = (int)len; f32 lf = len - (f32)li; uint32_t s = x->ns;
            for (i = 0; i < CS; i++) {
                int w = x->rp; f32 a = (f32)D[(w - li) & (LINE - 1)], b = (f32)D[(w - li - 1) & (LINE - 1)], e = 0;
                a = (a + (b - a) * lf) * (1.0f / 16000.0f); y += (a - y) * damp + 1e-15f;
                if (x->n + i <= li) { lpz += (nz1(&s) - lpz) * br_; e = lpz * 1.5f; }
                a = clampf(y * fbk + e, -1.9f, 1.9f); D[w & (LINE - 1)] = (int16_t)(a * 16000.0f); x->rp = w + 1; A[i] = a;
            }
            x->z1 = y + 1e-20f; x->z2 = lpz; x->ns = s;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_MODAL: {
            const f32 *Q = PART[q->n];
            for (j = 0; j < 5; j++) {
                f32 h = hz * Q[j], am = j == 0 ? 0.9f : j == 4 ? 0.22f : 0.55f * (0.4f + 0.6f * x->vel) / (f32)(j + (q->n ? 0 : 1)), a0 = x->pa[j] * am, a1; uint32_t p = x->ph[j], ii;
                if (h > 13000) continue;
                ii = inc(h); x->pa[j] = x->pa[j] * exp2x(-TSTEP * (j == 4 ? 12.0f : (f32)j * (q->n ? 5.0f : 22.0f))) + 1e-12f; a1 = (x->pa[j] * am - a0) * (1.0f / CS);
                for (i = 0; i < CS; i++) { p += ii; A[i] += sin32(p) * a0; a0 += a1; }
                x->ph[j] = p;
            }
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_VOWEL: case O_SHOUT: {                /* saws through a mouth */
            f32 w, z, *S = x->fm, a1[3], a2[3], a3[3], gg[3], sc = (1.0f / 67108864.0f) * 1.5f * rsqrtf((f32)(nn * 2)), up = 0;
            int a, m, r = 0, ks = nn > 1 ? 1 : 3; uint32_t s = x->ns;
            if (osc == O_SHOUT) { w = 3.0f - 3.0f * minf(1, x->t * 9); up = 5 * exp2x(-x->t * 20) - 4 * x->t; }
            else if (q->b > 0) { static const f32 TO[4] = {0.0f, 3.0f, 1.0f, 4.0f}, FROM[4] = {4.0f, 4.0f, 2.0f, 0.0f}; f32 u = minf(1, x->t * 11); w = mixf(FROM[x->how & 3], TO[x->how & 3], u); }
            else w = 3.0f * (0.5f + 0.5f * sint(x->t * 0.23f)) + 0.4f;
            w = clampf(w, 0, 3.999f); a = (int)w; m = imin(4, a + 1); z = w - (f32)a;
            for (i = 0; i < CS; i++) SA[i] = 0;
            for (k = 0; k < nn; k++) { f32 h = 440 * exp2x(((nn > 1 ? x->note[k] : nt) + up - 69) * (1.0f / 12.0f)); for (j = 0; j < ks; j++, r++) x->ph[r] = saws(SA, x->ph[r], inc(h * (1 + UN[3][j] * q->det * 0.043f)), 0); if (nn > 1) { x->ph[r] = saws(SA, x->ph[r], inc(h * 1.0045f), 0); r++; } }
            for (j = 0; j < 3; j++) { f32 f = mixf(VOW[a][j], VOW[m][j], z) * (hz > 500 ? 1.16f : 1.0f) * (j == 0 && hz > 420 ? maxf(1, hz / 420) : 1), t = tanx(PI * minf(f, 9000) / FS), kk = j ? 0.10f : 0.16f; a1[j] = 1 / (1 + t * (t + kk)); a2[j] = t * a1[j]; a3[j] = t * a2[j]; gg[j] = mixf(VOW[a][3 + j], VOW[m][3 + j], z) * kk * 1.9f; }
            for (i = 0; i < CS; i++) {
                f32 v = (f32)SA[i] * sc + nz1(&s) * q->a + 1e-12f, o = v * 0.05f, v1, v2, v3;
                for (k = 0; k < 3; k++) { v3 = v - S[k * 2 + 1]; v1 = a1[k] * S[k * 2] + a2[k] * v3; v2 = S[k * 2 + 1] + a2[k] * S[k * 2] + a3[k] * v3; S[k * 2] = 2 * v1 - S[k * 2]; S[k * 2 + 1] = 2 * v2 - S[k * 2 + 1]; o += v1 * gg[k]; }
                A[i] = o * 1.6f;
            }
            x->ns = s;
            if (!(absf(S[1]) + absf(S[3]) + absf(S[5]) < 1e6f)) for (i = 0; i < 6; i++) S[i] = 0;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_SUB: {                                /* a long falling sine, warmed by the curve after it */
            f32 e = exp2x(-x->t * 34) * (x->n < 6000 ? 1.4f : 0); uint32_t p = x->ph[0], ii = inc(hz * (1 + e));
            for (i = 0; i < CS; i++) { p += ii; A[i] = sin32(p); }
            x->ph[0] = p;
            break; }
        case O_RUMBLE: {
            uint32_t p = x->ph[0], s = x->ns;
            for (i = 0; i < CS; i++) { p += in; x->z1 += (nz1(&s) - x->z1) * 0.045f; A[i] = sin32(p) * q->a + x->z1 * 3.2f * q->b + 0.25f * sin32(p * 2u + (uint32_t)(int32_t)(x->z1 * 9000.0f) * 65536u); }
            x->ph[0] = p; x->ns = s;
            break; }
        case O_GROWL: {                              /* FM into the filter, both opened and shut in time with the beat */
            static const f32 RT[4] = {1.0f, 1.5f, 2.0f, 4.0f};      /* turns a beat */
            f32 l = 0.5f - 0.5f * sint(x->t / beat_s * RT[x->how & 3] + 0.25f), id = q->c * (0.15f + l) * (65536.0f / TAU) * exp2x(co * 0.3f) * ton, i0 = x->z1, di = (id - i0) * (1.0f / CS);
            uint32_t p = x->ph[0], m = x->ph[1], mi = inc(hz * q->b);
            if (x->n == 0) { i0 = id; di = 0; }
            for (i = 0; i < CS; i++) { f32 y; p += in; m += mi; i0 += di; y = sin32(m + (uint32_t)(int32_t)(x->z2 * 7000.0f) * 65536u); x->z2 = (x->z2 + y) * 0.5f; A[i] = sin32(p + (uint32_t)(int32_t)(y * i0) * 65536u) + 0.3f * (f32)(int32_t)p * (1.0f / 2147483648.0f); }
            x->ph[0] = p; x->ph[1] = m; x->z1 = id; cut += -2.6f + 3.4f * l;
            break; }
        case O_WHISTLE: {
            uint32_t p = x->ph[0], s = x->ns; f32 up = -2.0f * exp2x(-x->t * 30); uint32_t ii = inc(hz * exp2x(up * (1.0f / 12.0f)));
            for (i = 0; i < CS; i++) { p += ii; x->z1 += (nz1(&s) - x->z1) * 0.25f; A[i] = sin32(p) * 0.95f + 0.16f * sin32(p * 2u) + x->z1 * q->a; }
            x->ph[0] = p; x->ns = s;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_RISE: {                               /* noise: n 0 rises, 1 swells to a crash backwards, 2 falls */
            f32 u = minf(1, x->t / maxf(x->len, 0.1f)), e = q->n == 0 ? 0.08f + 0.92f * u * u : q->n == 1 ? u * u * u * u : (1 - u) * (1 - u); uint32_t s = x->ns;
            cut = q->n == 0 ? 3.2f + 5.0f * u : q->n == 1 ? 5.0f + 1.0f * u : 8.2f - 5.0f * u;
            e *= q->n == 0 && x->how ? 0.55f + 0.45f * sint(x->t / beat_s * (x->how == 1 ? 2.0f : 4.0f)) : 1;
            for (i = 0; i < CS; i++) { x->z1 += (e - x->z1) * 0.02f + 1e-12f; A[i] = nz1(&s) * x->z1; B[i] = nz1(&s) * x->z1; }
            x->ns = s;
            break; }
        case O_IMPACT: {                             /* what comes after the bang: a sine that sinks for a second, and dark noise */
            f32 e = exp2x(-x->t * (q->n ? 1.1f : 2.2f)), en = q->n ? 0 : exp2x(-x->t * 5.0f); uint32_t p = x->ph[0], ii = inc(q->n ? 28 + 110 * exp2x(-x->t * 1.6f) : 30 + 95 * exp2x(-x->t * 7)), s = x->ns;
            for (i = 0; i < CS; i++) { p += ii; x->z1 += (nz1(&s) - x->z1) * 0.10f; A[i] = sin32(p) * e + x->z1 * 1.8f * en + 1e-15f; }
            x->ph[0] = p; x->ns = s;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_FOLD: {                               /* a sine folded over: a 0, b how far, c how much further at the start */
            f32 am = (0.25f + q->b + q->c * x->fenv * x->fenv) * ton * exp2x(co * 0.25f) * 65536.0f * 0.5f, a0 = x->z1, da, g = nn > 1 ? 1.2f * rsqrtf((f32)nn) : 1;
            if (x->n == 0) a0 = am;
            da = (am - a0) * (1.0f / CS); x->z1 = am;
            for (k = 0; k < nn; k++) {
                f32 h = nn > 1 ? 440 * exp2x((x->note[k] - 69) * (1.0f / 12.0f)) : hz, ax = a0, *O = ch == 2 && (k & 1) ? B : A;
                uint32_t p = x->ph[k * 2], p2 = x->ph[k * 2 + 1], ii = inc(h), i2 = inc(h * 1.004f);
                for (i = 0; i < CS; i++) { p += ii; p2 += i2; ax += da; O[i] += sin32((uint32_t)(int32_t)((sin32(p) * 0.6f + sin32(p2) * 0.4f) * ax) * 65536u) * g; }
                x->ph[k * 2] = p; x->ph[k * 2 + 1] = p2;
            }
            if (ch == 2) for (i = 0; i < CS; i++) { f32 l = A[i], q_ = B[i]; if (nn == 1) B[i] = l; else { A[i] = l * 0.8f + q_ * 0.45f; B[i] = q_ * 0.8f + l * 0.45f; } }
            break; }
        case O_SYNC: {                               /* one wave starts another again and again, and fades it out before it does */
            f32 ra = (q->a + q->b * x->fenv) * ton * exp2x(co * 0.3f) * 65536.0f, a0 = x->z1, da; uint32_t p = x->ph[0];
            if (x->n == 0) a0 = ra;
            da = (ra - a0) * (1.0f / CS); x->z1 = ra;
            for (i = 0; i < CS; i++) { f32 m; p += in; a0 += da; m = (f32)(int32_t)(p >> 1) * (1.0f / 2147483648.0f); A[i] = sin32((uint32_t)(int32_t)(m * a0) * 65536u) * (1 - m) * 1.5f + sin32(p) * 0.3f; }
            x->ph[0] = p;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_NOISE: {                              /* n 1: in bursts, 2: a bed of it */
            uint32_t s = x->ns; f32 g = 1;
            if (q->n == 1) g = x->t < 0.012f ? 0.7f : x->t < 0.024f ? 0.5f : 1.0f;
            for (i = 0; i < CS; i++) A[i] = nz1(&s) * g;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = q->n == 2 ? nz1(&s) : A[i];
            x->ns = s; cut += (nt - 60) * 0.05f;
            break; }
        case O_METAL: {                              /* three tones that have nothing to do with each other */
            uint32_t p = x->ph[0], m = x->ph[1], z = x->ph[2], mi = inc(minf(hz * q->a, 9000)), zi = inc(minf(hz * 2.76f, 9000)); f32 id = q->b * (0.2f + x->fenv) * ton * (65536.0f / TAU);
            for (i = 0; i < CS; i++) { f32 y; p += in; m += mi; z += zi; y = sin32(m); A[i] = sin32(p + (uint32_t)(int32_t)(y * id) * 65536u) * (1 - q->c + q->c * sin32(z)); }
            x->ph[0] = p; x->ph[1] = m; x->ph[2] = z;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_GRAIN: {                              /* little clouds of sines, each at an octave or fifth of its own */
            static const f32 MU[8] = {1, 2, 1.5f, 1, 4, 0.5f, 2.99f, 1.003f};
            f32 rate = q->a * ton * (1.0f / FS); uint32_t s = x->ns;
            for (j = 0; j < 4; j++) {
                f32 *O = ch == 2 && (j & 1) ? B : A, gp = x->pa[j] - (f32)ifloor(x->pa[j]), rj = rate * (1 + (f32)j * 0.17f), h = nn > 1 ? 440 * exp2x((x->note[j % nn] - 69) * (1.0f / 12.0f)) : hz;
                uint32_t ph = x->ph[j], ii = inc(minf(h * MU[x->w >> (j * 3) & 7u], 9000));
                if (x->n == 0) gp = q->att < 0.01f ? 0.3f + (f32)j * 0.1f : (f32)j * 0.25f;
                for (i = 0; i < CS; i++) { f32 z = gp * (1 - gp) * 4; ph += ii; O[i] += sin32(ph) * z * z * 0.75f; gp += rj; if (gp >= 1) { gp -= 1; x->w = (x->w & ~(7u << (j * 3))) | (rng(&s) & 7u) << (j * 3); ii = inc(minf(h * MU[x->w >> (j * 3) & 7u], 9000)); } }
                x->ph[j] = ph; x->pa[j] = gp;
            }
            x->ns = s;
            if (ch == 2) for (i = 0; i < CS; i++) { f32 l = A[i], r = B[i]; A[i] = l + r * 0.4f; B[i] = r + l * 0.4f; }
            break; }
        case O_BIT: {                                /* broken machines: n 0 a pattern of bits for a wave, 3 a square that is cut up, 4 sums that spill over */
            uint32_t ph = x->ph[0], w = x->w, ct = x->ct, sh = 1u + (uint32_t)(int32_t)(ton * 2.0f), i2 = q->n == 0 && hz < 2700 ? in * 8u : q->n == 4 ? in * 16u : in; f32 h = x->hold;
            for (i = 0; i < CS; i++) {
                uint32_t p0 = ph; ph += i2;
                if (q->n == 0) { if (ph < p0) { ct++; if ((ct & 31u) == 0) w = hash32((ct >> 5) * sh + x->age); h = w >> (ct & 7u) & 1u ? 0.8f : -0.8f; } A[i] = h; }
                else if (q->n == 4) { if (ph < p0) { uint32_t t = ++ct; h = (f32)(int32_t)((t * (t >> (4u + (sh & 3u)) | t >> 8) & 255u)) * (1.0f / 128.0f) - 1; } A[i] = h; }
                else { uint32_t g = 500u + sh * 420u; if (++ct >= g) { ct = 0; ph = 0; } A[i] = ct < g * 2u / 3u ? (ph >> 31 ? -0.8f : 0.8f) : 0; }
            }
            x->ph[0] = ph; x->w = w; x->ct = ct; x->hold = h;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_DUST: {
            uint32_t s = x->ns, th = (uint32_t)(int32_t)minf(q->a * ton * (2147483648.0f / FS), 2.0e9f); f32 h = x->n == 0 ? 1.0f : x->hold;
            for (i = 0; i < CS; i++) { if (rng(&s) >> 1 < th) h = nz1(&s) * 1.2f; A[i] = h; h *= 0.6f; h += 1e-15f; }
            x->ns = s; x->hold = h; cut += (nt - 72) * (0.6f / 12.0f);
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        case O_RADIO: {                              /* two tones through each other, one of them lost */
            uint32_t p0 = x->ph[0], p1 = x->ph[1], i1, s = x->ns;
            x->z2 -= TSTEP * (q->a > 0.7f ? 14.0f : 2.2f); if (x->z2 <= 0) { x->z2 += 1; x->z1 = rng01(&s); }
            x->hold += (x->z1 - x->hold) * (q->a > 0.7f ? 0.5f : 0.01f);
            i1 = inc(clampf(hz * (0.5f + x->hold * 2.4f * ton), 5, 9000));
            for (i = 0; i < CS; i++) { f32 y; p0 += in; p1 += i1; y = sin32(p1); A[i] = sin32(p0) * y * 0.9f + sin32(p0 / 2u + (uint32_t)(int32_t)(y * 6000.0f) * 65536u) * 0.4f + nz1(&s) * q->c; }
            x->ph[0] = p0; x->ph[1] = p1; x->ns = s;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        default: {                                   /* O_LASER */
            uint32_t p = x->ph[0], ii = inc(q->n ? 60 + 2400 * exp2x(-x->t * 2.6f) : 180 + 3800 * exp2x(-x->t * 11)); f32 e = exp2x(-x->t * (q->n ? 1.6f : 9.0f)) * (x->n == 0 ? 1.0f : 1.0f);
            for (i = 0; i < CS; i++) { p += ii; A[i] = sin32(p) * e; }
            x->ph[0] = p;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = A[i];
            break; }
        }
        x->n += CS;
        if (x->ch == C_BASS && osc == O_SAW && q->a > 0) x->z3 = 1;
        /* the filter */
        {
            int ft = (osc == O_PCM || osc == O_KICK) && x->ch != C_FX && co < -0.2f ? F_LP : q->flt;
            if (ft != F_OFF) {
                f32 fc = clampf(40 * exp2x(clampf(cut, -1, 9.2f)), 22, 17500), kk = 2 - 1.95f * res, fg = tanx(PI * minf(fc, 17000) / FS), r1 = fg + kk, b0 = fg / (1 + fg * r1), r2 = fg + 1.75f, b1 = fg / (1 + fg * r2), up = 0.45f + kk * 0.4f, ig = 1 + 0.35f * res;
                for (j = 0; j < ch; j++) {
                    f32 *O = j ? B : A, s1 = x->s1[j], s2 = x->s2[j], s3 = x->s3[j], s4 = x->s4[j], v, w, z;
                    for (i = 0; i < CS; i += 2) { O[i] += 1e-9f; O[i + 1] -= 0.5e-9f; }
                    if (ft == F_LP4) for (i = 0; i < CS; i++) { z = (O[i] * ig - s4 - s3 * r2) * b1; v = s3 + z; s3 = v + z; z = v * fg; w = s4 + z; s4 = w + z; z = (w - s2 - s1 * r1) * b0; v = s1 + z; s1 = clampf(v + z, -1.6f, 1.6f); z = v * fg; w = s2 + z; s2 = w + z; O[i] = w; }
                    else if (ft == F_LP) for (i = 0; i < CS; i++) { z = (O[i] - s2 - s1 * r1) * b0; v = s1 + z; s1 = v + z + 1e-18f; z = v * fg; w = s2 + z; s2 = w + z; O[i] = w; }
                    else if (ft == F_BP) for (i = 0; i < CS; i++) { z = (O[i] - s2 - s1 * r1) * b0; v = s1 + z; s1 = v + z + 1e-18f; z = v * fg; s2 = s2 + z + z; O[i] = v * up; }
                    else for (i = 0; i < CS; i++) { f32 u = O[i]; z = (u - s2 - s1 * r1) * b0; v = s1 + z; s1 = v + z + 1e-18f; z = v * fg; w = s2 + z; s2 = w + z; O[i] = u - kk * v - w; }
                    if (!(absf(s1) + absf(s2) + absf(s3) + absf(s4) < 1e6f)) s1 = s2 = s3 = s4 = 0;
                    x->s1[j] = s1; x->s2[j] = s2; x->s3[j] = s3; x->s4[j] = s4;
                }
            }
        }
        if (x->ch == C_BASS && q->a > 0 && (osc == O_SAW || osc == O_SQR || osc == O_GROWL || osc == O_FM || osc == O_FOLD || osc == O_BIT)) {      /* the sub under it: clean, whatever the filter does */
            uint32_t p = x->ph[14]; f32 sg = osc == O_FM ? 0.3f : q->a * 0.75f; d = drv;
            for (i = 0; i < CS; i++) { p += in; A[i] = sclip(A[i] * d + 1e-9f) + sin32(p) * sg; }
            x->ph[14] = p; d = 1; dn = 0.72f;
        } else { d = drv; dn = d > 1.01f ? 1.15f / (0.35f + 0.65f * d) + 0.12f : 1; if (osc == O_KICK) { d = 1; dn = 1; } }
        {
            f32 a = g0 * dn, dg = (g1 * dn - a) * (1.0f / CS), *l = bl[core] + c * CS, *r = br[core] + c * CS, *e = be[core] + c * CS, *s = bs[core] + c * CS;
            if (d > 1.01f) for (j = 0; j < ch; j++) { f32 *O = j ? B : A; for (i = 0; i < CS; i++) O[i] = sclip(O[i] * d + 1e-9f); }
            if (osc == O_PCM || osc == O_KICK) if (x->n == CS) { a = g1 * dn; dg = 0; }
            if (ch == 2) for (i = 0; i < CS; i++) { f32 p = A[i] * a, u = B[i] * a, m; a += dg; m = (p + u) * 0.5f; l[i] += p * pl; r[i] += u * pr; e[i] += m * ech; s[i] += m * rev; }
            else for (i = 0; i < CS; i++) { f32 p = A[i] * a; a += dg; l[i] += p * pl; r[i] += p * pr; e[i] += p * ech; s[i] += p * rev; }
            x->ll = A[CS - 1] * a * pl; x->lr = (ch == 2 ? B[CS - 1] : A[CS - 1]) * a * pr;
        }
        if (!x->on) break;
    }
}

/* ---- the song's side: what begins in this block, and where the mixer's curves are ---- */
static f32 warp(f32 t)                               /* swing: the second sixteenth of each eighth comes late */
{
    f32 sw = (f32)(swing_ >= 0 ? swing_ : song.swing) * 0.01f, e = t * (1.0f / 24.0f), i = (f32)ifloor(e), f = e - i, h = 0.5f + sw * 0.5f;
    return (i + (f < 0.5f ? f * 2 * h : h + (f - 0.5f) * 2 * (1 - h))) * 24.0f;
}
static void find(void) { uint32_t a = 0, b = song.nev; while (a < b) { uint32_t m = (a + b) / 2; if (warp((f32)song.ev[m].t) < pos) a = m + 1; else b = m; } evi = a; }
static f32 trk_[NCH + 1] = {1, 1, 1, 1, 1, 1, 1, 1, 1}, cuts[NCH];      /* trk_: how far each track is open */
static int pi_;                                      /* the part that is on */
static f32 curve(const Cv *v, f32 u, f32 t)          /* where a curve is: u through the part, t in ticks */
{
    static const f32 PER[12] = {0, 768, 384, 192, 96, 48, 36, 24, 12, 1536, 72, 16};
    int sh = v->sh & 15, ra = v->sh >> 4; f32 x = u, q;
    if (v->a == v->b) return (f32)v->a;
    if (ra) { q = t / PER[ra < 12 ? ra : 1]; x = q - (f32)(int32_t)q; }
    switch (sh) {
    case S_IN: x *= x; break;
    case S_OUT: x = 1 - (1 - x) * (1 - x); break;
    case S_TRI: x = x < 0.5f ? 2 * x : 2 - 2 * x; break;
    case S_SIN: x = 0.5f - 0.5f * sint(x + 0.25f); break;
    case S_STEP: x = H0((int)(ra ? t / PER[ra < 12 ? ra : 1] : u * 8) * 7 + (int)song.number % 9973 + (v->a << 4)); break;
    case S_LATE: x = x > 0.875f ? (x - 0.875f) * 8 : 0; break;
    case S_FALL: x = 1 - x; break;
    case S_SQ: x = x < 0.5f ? 0.0f : 1.0f; break;
    default: break;
    }
    return (f32)v->a + ((f32)v->b - (f32)v->a) * x;
}
/* the arpeggio: the keys that are held, low to high, one at each step of the grid the song's swing makes */
#define ARPKEY 30
static struct { Ev e; int key; } ah[8];
static int an_, ai_; static uint32_t aseed = 5;
static f32 apos, aoff = -1; extern Roll roll_;
static void arp_del(int key) { int i, j; for (i = j = 0; i < an_; i++) if (ah[i].key != key) ah[j++] = ah[i]; if (an_ && !j) let_go(ARPKEY); an_ = j; }
static void arp_add(int key, const Ev *e)
{
    int i;
    arp_del(key); if (an_ >= 8) return;
    if (!an_) { ai_ = 0; if (!playing) apos = 0; }
    for (i = an_++; i > 0 && ah[i - 1].e.note > e->note; i--) ah[i] = ah[i - 1];
    ah[i].e = *e; ah[i].key = key;
}
volatile uint8_t eng_arpw; uint8_t roll_arp[NROLL];
static volatile uint32_t aq[16], aq_w, aq_r;
int eng_arp_told(uint32_t *x) { if (aq_r == aq_w) return 0; *x = aq[aq_r & 15u]; aq_r = aq_r + 1; return 1; }
int eng_arp_at(int m, int i, int n, uint32_t *seed) { return m == 1 ? i % n : m == 2 ? n - 1 - i % n : m == 3 ? (n < 2 ? 0 : i % (2 * n - 2) < n ? i % (2 * n - 2) : 2 * n - 2 - i % (2 * n - 2)) : (int)((rng(seed) >> 8) % (uint32_t)n); }
static void arp_run(f32 a, f32 b, int c)             /* from tick a to tick b */
{
    static const uint8_t STEP[6] = {48, 32, 24, 16, 12, 6}; int st = STEP[arp_r % 6], k = (int)(a * (1.0f / (f32)st)), i, n = an_ * arp_o, m = arp_m, j;
    if (aoff >= 0 && a >= aoff) { let_go(ARPKEY); aoff = -1; }
    for (i = 0; i < 2; i++, k++) {
        f32 w = warp((f32)(k * st)); Ev e;
        if (w < a || w >= b) continue;
        j = eng_arp_at(m, ai_, n, &aseed);
        ai_++; e = ah[j % an_].e; if ((e.ci & 7) > C_TOPS) e.note = (uint8_t)imin(120, e.note + 12 * (j / an_));
        start(&e, c, 1, ARPKEY); aoff = w + (f32)st * 0.6f;
        if (eng_arpw && playing && st % 12 == 0 && aq_w - aq_r < 16) { aq[aq_w & 15u] = (uint32_t)(k * (st / 12) % ((roll_.bars ? roll_.bars : 1) * 16)) | (uint32_t)ah[j % an_].key << 6 | (uint32_t)(j / an_) << 11 | (uint32_t)(st / 12) << 13; aq_w = aq_w + 1; }
        return;
    }
}
Roll roll_;
static void roll_run(f32 a, f32 b, int c)
{
    static uint8_t turn_; int k = (int)(a * (1.0f / 12.0f)), i, j;
    for (i = 0; i < 2; i++, k++) {
        f32 w = warp((f32)(k * 12)); int st = k % (roll_.bars * 16);
        if (w < a || w >= b) continue;
        for (j = 0; j < roll_.n; j++) {
            uint32_t v = RV(roll_.v[j]); Ev e; int ch, in, n;
            if ((int)(v & 63u) != st || (eng_arpw && an_ && roll_arp[st] == (v >> 6 & 127u) + 1u)) continue;      /* (what is just written anew is not heard twice) */
            n = em_roll_note((int)(v >> 6 & 127u), &ch, &in);
            e.t = 0; e.ci = (uint8_t)(ch | in << 3); e.note = (uint8_t)n; e.vel = (uint8_t)(v >> 17 & 127u); e.gate = (uint8_t)(((v >> 13 & 15u) + 1u) * 12u - 2u);
            if (ch == C_TOPS && n >= 8) { e.gate = (uint8_t)(n - 8); e.note = K_P1; }
            if (ch == C_FX && in == 3) e.gate = 96;
            start(&e, c, 2, 40 + (turn_++ & 7));
        }
    }
}
static void prepare(void)
{
    int c, i, k;
    f32 bpm, per, pr;
    eng_slice = 0;
    int follow = eng_sync == 1 && !STEM_ && xgood >= 6 && (int32_t)(xnow - xlast) < 12000000;
    if (follow) { f32 b = clampf(60000000.0f / xper, 40, 260); if (!xon || absf(b - xbpm) > 0.25f) xbpm = b; }
    xon = follow; bpm = follow ? xbpm : (f32)eng_bpm(); pr = per = TSTEP * bpm * ((f32)TPQ / 60.0f);
    spt = FS * 60.0f / (bpm * (f32)TPQ); beat_s = 60.0f / bpm;
    if (want_seek >= 0) {                            /* to another bar, in step: the place within the bar stays */
        int b = imin(want_seek, song.bars ? song.bars - 1 : 0), run = playing && want_play < 0;
        want_seek = -1;
        if (run) pos -= (f32)((int32_t)(pos * (1.0f / TPBAR)) * TPBAR); else pos = 0;
        pos += (f32)(b * TPBAR); if (!run) pos += (f32)want_off; want_off = 0; mo_off(NOKEY);
        if (run) {
            uint32_t k0;
            for (i = 0; i < NSONG; i++) if (vo[i].on) { vo[i].stage = 3; vo[i].stop = 0; }
            find();
            for (k0 = evi, k = 0; k0 > 0 && k < 400; k++) {      /* what would still be sounding there: the long chords */
                Ev e = song.ev[--k0]; int32_t g = e.gate >= 200 ? (e.gate - 198) * 48 : e.gate, left = (int32_t)e.t + g - (int32_t)pos;
                if ((e.ci & 7) != C_CHORD) continue;
                if (left > 24) { e.gate = (uint8_t)(left < 200 ? left : iclamp(left / 48 + 198, 200, 255)); start(&e, 0, 0, 0); }
                break;
            }
        }
    }
    if (want_play >= 0) {
        if (want_play && song.ok) { find(); playing = 1; ages = 0; seed = 0x1D872B41u; next_line = 0; pt = 9; level = 0; for (i = 0; i < NSONG; i++) vo[i].on = 0; }
        else { playing = 0; for (i = 0; i < NSONG; i++) if (vo[i].on) { vo[i].stage = 3; vo[i].stop = 0; } }
        want_play = -1;
    }
    if (!song.ok) { pos = 0; }
    if (mo_quiet) { mo_quiet = 0; mo_off(-1); }
    if (off_ != was_off) { uint32_t m = off_; for (i = 0; i < NMO; i++) if (mo[i].on && (m & ~was_off) >> mo[i].tr & 1u) mo_end(i); was_off = m; }
    if (playing != mplay && !STEM_) {                /* begun or stopped, whoever did it */
        mplay = playing;
        if (!playing) mo_off(NOKEY); else if (!follow) xl = 0;
        if (eng_sync == 2) { if (!playing) mo_real(0xFC); else { if (pos < 1) mo_real(0xFA); else { uint32_t q = (uint32_t)(int32_t)(pos * (1.0f / 12.0f)); if (eng_midi_out) eng_midi_out(0x03u | 0xF2u << 8 | (q & 127u) << 16 | (q >> 7 & 127u) << 24); mo_real(0xFB); } mclk = 2; } }
    }
    if (playing && follow) {                         /* a little faster or slower until both are at the same place */
        f32 ph = 2 * ((f32)(xn - xb) + clampf((f32)(int32_t)(xnow - xT) / xper, -1, 4)), e = ph - xadv;
        if (!xl || absf(e) > 48) { xl = 1; xb = xn; xadv = ph = 2 * clampf((f32)(int32_t)(xnow - xT) / xper, -1, 4); e = 0; }
        if (xadv > 96) { xadv -= 96; xb = xb + 48; }
        per *= 1 + clampf(e * 0.05f, -0.06f, 0.06f);
    } else if (playing) xl = 0;
    if (want_quiet) { want_quiet = 0; an_ = 0; for (i = NSONG; i < NV; i++) if (vo[i].on) { vo[i].stage = 3; vo[i].stop = 0; } }
    live_now += (live_lev * live_lev - live_now) * 0.2f;
    while (qi_r != qi_w) {
        uint32_t x = q_in[qi_r % QN]; Ev e;
        qi_r = qi_r + 1;
        if (!(x >> 26)) { arp_del((int)(x >> 21 & 31u)); let_go((int)(x >> 21 & 31u)); continue; }
        e.t = 0; e.ci = (uint8_t)((x >> 14 & 7u) | (x >> 17 & 15u) << 3); e.note = x & 127u; e.vel = x >> 7 & 127u; e.gate = 202;
        if ((e.ci & 7) == C_TOPS && e.note >= 8) { e.gate = (uint8_t)(e.note - 8); e.note = K_P1; }
        if ((e.ci & 7) == C_FX && (e.ci >> 3) == 3) e.gate = 96;
        if (arp_m && (e.ci & 7) != C_FX) { arp_add((int)(x >> 21 & 31u), &e); continue; }
        start(&e, 0, 1, (int)(x >> 21 & 31u));
    }
    for (k = 0; k < NCH; k++) { chl[k][0] = chl[k][nc]; }
    for (c = 0; c < nc; c++) {
        f32 u;
        eng_slice = (uint8_t)c;
        if (eng_sync == 2 && !STEM_) { for (mclk += playing ? per : pr; mclk >= 2; mclk -= 2) mo_real(0xF8); }
        for (k = 0; k < NMO; k++) if (mo[k].on && mo[k].left < 1e8f && (mo[k].left -= per) <= 0) mo_end(k);
        for (k = 0; k <= NCH; k++) { f32 *t = &trk_[k]; *t += ((!STEM_ && off_ >> k & 1u ? 0.0f : 1.0f) - *t) * 0.25f; if (*t < 1e-5f) *t = 1e-5f; if (*t > 0.999f) *t = 1; }
        you_[c + 1] = trk_[NCH];
        if (playing) {
            const Auto *m;
            f32 end = pos + per, fu;
            while (evi < song.nev && warp((f32)song.ev[evi].t) < end) { start(&song.ev[evi], c, 0, 0); evi++; }
            if (pos >= (f32)(song.bars * TPBAR)) { if (pos > (f32)(song.bars * TPBAR + 2 * TPBAR)) { playing = 0; ended = 1; pos = 0; } }
            while (pi_ + 1 < song.npart && pos >= (f32)(song.part[pi_ + 1].bar * TPBAR)) pi_++;
            while (pi_ > 0 && pos < (f32)(song.part[pi_].bar * TPBAR)) pi_--;
            m = &song.part[pi_]; fu = clampf((pos - (f32)(m->bar * TPBAR)) / (f32)(m->bars * TPBAR), 0, 1);
            for (k = 0; k < NCH; k++) {
                f32 l = curve(&m->c[k][P_LEV], fu, pos) * (1.0f / 200.0f), q;
                chl[k][c + 1] = l * l * trk_[k] * layer_[k];
                q = (curve(&m->c[k][P_CUT], fu, pos) - 128) * (1.0f / 16.0f) + (curve(&m->c[k][P_WOB], fu, pos) - 128) * (1.0f / 24.0f);
                cuts[k] += (q - cuts[k]) * 0.45f + 1e-9f; chc[k][c] = chc[k][c + 1] = cuts[k];
            }
            if (c == 0) {
                for (k = 0; k < NCH; k++) {
                    const Cv *v = m->c[k];
                    chp[k][P_RES] = curve(&v[P_RES], fu, pos) * (1.0f / 400.0f); chp[k][P_DEC] = exp2x((curve(&v[P_DEC], fu, pos) - 128) * (1.0f / 40.0f));
                    chp[k][P_DRV] = 1 + curve(&v[P_DRV], fu, pos) * (1.0f / 60.0f); chp[k][P_TON] = exp2x((curve(&v[P_TON], fu, pos) - 128) * (1.0f / 64.0f)); chp[k][P_ECHO] = curve(&v[P_ECHO], fu, pos) * (1.0f / 320.0f);
                }
                m_verb = curve(&m->g[G_VERB], fu, pos) * (1.0f / 100.0f); m_hp = curve(&m->g[G_HP], fu, pos); m_lp = curve(&m->g[G_LP], fu, pos); m_wash = curve(&m->g[G_WASH], fu, pos) * 0.01f; m_bits = curve(&m->g[G_BITS], fu, pos) * (1.0f / 255.0f);
            }
            u = curve(&m->g[G_PUMP], fu, pos) * 0.01f; if (eng_hand[H_PUMP] != 50) u = clampf(u * hand(H_PUMP) + (eng_hand[H_PUMP] > 50 ? (f32)(eng_hand[H_PUMP] - 50) * 0.008f : 0.0f), 0, 1);
            if (an_) arp_run(pos, end, c);
            if (roll_.n && roll_.bars && STEM_ != 1) roll_run(pos, end, c);
            if (xl) xadv += end - pos;           /* (what pos really gains: it is rounded, the longer the song the more) */
            apos = end;
            if (playing) pos = end;
            if (loop_n && playing) { int a = loop_a, n = loop_n; if (n && pos >= (f32)((a + n) * TPBAR)) { uint32_t t0 = (uint32_t)(a * TPBAR); pos -= (f32)(n * TPBAR); if (pos >= (f32)((a + n) * TPBAR) || pos < (f32)t0) pos = (f32)t0; evi = imin((int)evi, (int)song.nev); while (evi > 0 && song.ev[evi - 1].t >= t0) evi--; } }
        } else { if (an_) { arp_run(apos, apos + per, c); apos += per; } u = 0; m_hp = 0; m_wash = 0; m_lp = 255; m_bits = 0; for (k = 0; k < NCH; k++) { chl[k][c + 1] = chl[k][c]; chc[k][c + 1] = chc[k][c]; } }
        /* the pump: down with the kick in some ms, up again within three quarters of a beat */
        pt += TSTEP;
        { f32 z = pt / (beat_s * 0.80f), d = z <= 0 ? 0 : z >= 1 ? 0 : 1 - z * z * (3 - 2 * z); if (pt < 0.004f && pt > 0) d *= pt * 250.0f; pump_[c + 1] = 1 - u * d; kick_ = d; }
    }
    pump_[0] = pump_[nc];
    tick_ = (uint32_t)(int32_t)pos;
}

#ifdef EM_EXPORT                         /* (the browser version writes the song's layers and its notes into files) */
void eng_init(void);
void eng_stem(int ch)                                /* from the top, this layer alone (NCH: the roll), as it is swapped and tuned now; without glue and limiter, so that the layers add up */
{
    int i, j, sw[NCH], t = tempo_, se = semi_, w = swing_; static f32 la[NCH], ll;
    if (!stem_) { for (i = 0; i < NCH; i++) la[i] = layer_[i]; ll = live_lev; }
    for (i = 0; i < NCH; i++) sw[i] = swap[i];
    eng_init(); tempo_ = t; semi_ = se; swing_ = w; stem_ = ch == NCH ? 2 : 1; live_lev = ll; live_now = ll * ll;
    for (i = 0; i < NCH; i++) { swap[i] = (int8_t)sw[i]; layer_[i] = i == ch ? la[i] : 0; for (j = 0; j <= MAXC; j++) chl[i][j] = i == ch ? 1.0f : 0.0f; }
    eng_play(1);
}
int eng_semi(void) { return semi_; }
f32 eng_warp(uint32_t t) { return warp((f32)t); }
void eng_cc(int ch, uint32_t t, int *cut, int *res)  /* where the hands are on a layer's filter, as controllers go */
{
    int p = 0; const Auto *m; f32 u, c;
    while (p + 1 < song.npart && t >= (uint32_t)song.part[p + 1].bar * TPBAR) p++;
    m = &song.part[p]; u = clampf((f32)((int32_t)t - m->bar * TPBAR) / (f32)(m->bars * TPBAR), 0, 1);
    c = (curve(&m->c[ch][P_CUT], u, (f32)t) - 128) * (1.0f / 16.0f) + (curve(&m->c[ch][P_WOB], u, (f32)t) - 128) * (1.0f / 24.0f);
    *cut = iclamp(64 + (int)(c * 10.0f), 0, 127); *res = iclamp((int)(curve(&m->c[ch][P_RES], u, (f32)t) * 0.5f), 0, 127);
}
#endif
/* ---- the rack: echo and space at half the rate ---- */
#define EN 16384
static int16_t eb[2][EN] EM_POOL;
static uint32_t ew;
static f32 elp[2], ehp[2], eL, eR, etime = 8000;
#define RL 8
static const uint16_t RN[RL] = {1021, 1237, 1433, 1637, 1847, 2053, 2281, 2531};
#define RSUM 14040
static int16_t rb[RSUM + 8] EM_POOL;
static uint16_t rp[RL];
static f32 rlp[RL], rhp, dcy = 0.8f, rlfo;
static int16_t ap_[3][512] EM_POOL;
static uint32_t apw;
FN int16_t s16(f32 x) { return (int16_t)(x > 32000.0f ? 32000.0f : x < -32000.0f ? -32000.0f : x == x ? x : 0.0f); }
static f32 fs1[2], fs2[2], fl1[2], fl2[2], lpos = 255, fpos, lim = 1, cenv; static f32 fz1[2], fz2[2];
static volatile f32 loud;
#define LDN (3 * CS)
static f32 ldl[2][LDN], lneed[4] = {1, 1, 1, 1};
static int ldn, lheld;
static int (*c_run)(void (*fn)(uint32_t), uint32_t);
static int (*c_wait)(void);
void em_two_cores(int (*run)(void (*fn)(uint32_t), uint32_t), int (*wait)(void)) { c_run = run; c_wait = wait; }
/* chords and fx on one core, the rest shared so that both have about as much to do */
#define CORE_OF(i) ((i) >= NSONG ? (uint32_t)((i) & 1) : WHO[vo[i].ch])
static const uint8_t WHO[NCH] = {0, 0, 0, 0, 1, 0, 1, 1};
EM_HOT static void half_(uint32_t core)
{
    int i;
    for (i = 0; i < nc * CS; i++) bl[core][i] = br[core][i] = be[core][i] = bs[core][i] = 0;
    for (i = 0; i < NV; i++) if (vo[i].on && CORE_OF(i) == core) voice_run(&vo[i], (int)core);
}
static void (*volatile half)(uint32_t) = half_;
static f32 hge = 1, hgs = 1, loc_ = 1;
/* echo and space in one go, N frames */
EM_HOT static void rack_(uint32_t N)
{
    f32 *L = bl[0], *R = br[0], *E = be[0], *S = bs[0], tgt, efb = eng_hand[H_FB] == 50 ? (f32)song.efb * 0.01f : clampf((f32)song.efb * 0.01f * hand(H_FB), 0, 0.90f), dw = 0.35f + 0.65f * pump_[nc];
    static const f32 ET[4] = {0.75f, 0.5f, 0.6667f, 1.0f}, HT[6] = {0.25f, 0.33333f, 0.5f, 0.6667f, 0.75f, 1.0f}; f32 he = hand(H_ECHO), hs = hand(H_SPACE);
    uint32_t i; int j, k;
    tgt = clampf(beat_s * (eng_hand[H_TIME] ? HT[(eng_hand[H_TIME] - 1) % 6] : ET[song.echo & 3]) * (FS / 2), 400, EN - 8);
    hge += (he - hge) * 0.1f; hgs += (hs - hgs) * 0.1f; if (absf(he - hge) < 0.001f) hge = he; if (absf(hs - hgs) < 0.001f) hgs = hs;
    dcy += (clampf(0.70f + 0.24f * (f32)song.room * 0.01f + 0.05f * m_wash * (f32)song.wets * 0.01f + (f32)((int)eng_hand[H_SIZE] - 50) * 0.006f, 0.2f, 0.985f) - dcy) * 0.05f;
    rlfo = fr(rlfo + 0.4f * TSTEP * (f32)nc);
    for (i = 0; i < N; i += 2) {
        f32 in = (E[i] + E[i + 1]) * 0.5f * hge, a, b, f, rv = (S[i] + S[i + 1]) * 0.5f * hgs, o[RL], sum, l, r;
        int32_t d;
        etime += (tgt - etime) * 0.002f; d = (int32_t)etime; f = etime - (f32)d;
        a = (f32)eb[0][(ew - (uint32_t)d) & (EN - 1)]; a += ((f32)eb[0][(ew - (uint32_t)d - 1u) & (EN - 1)] - a) * f; a *= 1.0f / 24000.0f;
        b = (f32)eb[1][(ew - (uint32_t)d) & (EN - 1)]; b += ((f32)eb[1][(ew - (uint32_t)d - 1u) & (EN - 1)] - b) * f; b *= 1.0f / 24000.0f;
        elp[0] += (a - elp[0]) * 0.40f + 1e-20f; ehp[0] += (elp[0] - ehp[0]) * 0.05f + 1e-20f; elp[1] += (b - elp[1]) * 0.40f + 1e-20f; ehp[1] += (elp[1] - ehp[1]) * 0.05f + 1e-20f;
        eb[0][ew & (EN - 1)] = s16((in + (elp[1] - ehp[1]) * efb) * 24000.0f); eb[1][ew & (EN - 1)] = s16((elp[0] - ehp[0]) * 0.92f * 24000.0f);      /* left, then right, then left ... */
        ew++;
        rv += (a + b) * 0.10f; rhp += (rv - rhp) * 0.045f + 1e-20f; rv -= rhp;      /* no lows into the space: they only blur */
        for (j = 0; j < 3; j++) { static const uint16_t AN[3] = {223, 347, 461}; f32 z = (f32)ap_[j][(apw - AN[j]) & 511u] * (1.0f / 16000.0f), y = rv - 0.62f * z; ap_[j][apw & 511u] = s16(y * 16000.0f); rv = z + 0.62f * y; }
        apw++;
        sum = 0;
        for (j = k = 0; j < RL; k += RN[j], j++) { o[j] = (f32)rb[k + rp[j]] * (1.0f / 16000.0f); rlp[j] += (o[j] - rlp[j]) * 0.52f + 1e-20f; sum += rlp[j]; }
        sum *= 2.0f / RL;
        for (j = k = 0; j < RL; k += RN[j], j++) { rb[k + rp[j]] = s16((rv + (rlp[(j + 3) & 7] - sum) * dcy) * 16000.0f); if (++rp[j] >= RN[j]) rp[j] = 0; }
        l = a * dw + (o[0] - o[2] + o[4] - o[6]) * 0.62f * dw; r = b * dw + (o[1] - o[3] + o[5] - o[7]) * 0.62f * dw;
        L[i] += (eL + l) * 0.5f; R[i] += (eR + r) * 0.5f; L[i + 1] += l; R[i + 1] += r; eL = l; eR = r;
    }
}
static void (*volatile rack)(uint32_t) = rack_;

/* ---- punched in: what the fingers hold down changes the whole mix ---- */
#define PN 16384                         /* the tape, 0.37 s: an eighth at the slowest tempo there is */
static int16_t tape[2][PN] EM_POOL;
static uint32_t tw, tbase;               /* where it writes; the piece that goes round */
static int32_t tlen, tpos, twait;        /* its length, the place in it, how long until it starts */
static int tnow = -1;
static f32 stopv, stopp, tfade, pf[2][2][2], pfc[2], gph, gg = 1, crz[2], crm;
static int crn;
static int32_t spn, spd; static f32 spv, spr;      /* the record comes up to speed again: samples left, of how many, from which speed, how far it lags */
void eng_fx(int x, int on)
{
    if (x < 0 || x >= NX_) return;
    if (on) fx_on = fx_on | 1u << x; else fx_on = fx_on & ~(1u << x);
    if (x >= X_L8 && x <= X_STOP) {
        if (on) fx_tape = x;
        else if (fx_tape == x) { int k, o = -1; for (k = X_L8; k <= X_STOP; k++) if (fx_on >> k & 1u) o = k; fx_tape = o; }
    }
}
uint32_t eng_fx_on(void) { return fx_on; }
FN f32 frac_to(f32 p, f32 len) { f32 q = p / len; return q - (f32)(int32_t)q; }
EM_HOT static void punch_(uint32_t n)
{
    f32 *L = bl[0], *R = br[0]; int N = (int)n, i, j, k, want = fx_tape;
    /* the tape */
    if (want != tnow) {
        int was = tnow;
        tnow = want; tfade = 0; spn = 0;
        if (want == X_STOP) { stopp = 0; stopv = 1; tbase = tw; }
        else if (want < 0 && was == X_STOP) {        /* let go: from the speed it has up to its own, and there, on an eighth, the song is where it would have been */
            f32 e = 24.0f * spt, d = playing ? (1 - frac_to(maxf(pos - (f32)N / spt, 0), 24.0f)) * e : e, lag; const f32 most = PN - 300;
            while (d < 10000.0f) d += e;
            d = minf(d, 2 * most); spv = maxf(stopv, 0); lag = spv > 0 ? (f32)(int32_t)(tw - tbase) - stopp : 0;
            lag = minf(lag, most - d * (1 - spv) * 0.5f); if (lag < 0) lag = 0;
            spr = lag; spn = spd = (int32_t)d; tfade = 1;
        }
        else if (want >= 0) {                        /* the piece begins on the grid, and comes round as soon as it is over */
            f32 tk = want == X_L8 || want == X_REV ? 24.0f : 12.0f; int32_t in;
            tlen = imin((int32_t)(tk * spt), PN - 64); in = playing ? (int32_t)(frac_to(pos, tk) * tk * spt) : 0; in -= N;      /* (pos is this block's end) */
            if (in < 0) in = 0;
            tbase = tw - (uint32_t)in; twait = tlen - in; tpos = 0;
        }
    }
    for (i = 0; i < N; i++) {
        f32 l = L[i], q = R[i];
        if (tnow < 0 || tnow == X_STOP || twait > 0) { tape[0][tw & (PN - 1)] = s16(l * 12000.0f); tape[1][tw & (PN - 1)] = s16(q * 12000.0f); tw++; }
        if (tnow == X_STOP) {                        /* slower and slower over a beat, then nothing */
            f32 f = stopp - (f32)(int32_t)stopp; uint32_t a = tbase + (uint32_t)(int32_t)stopp;
            if (stopv > 0) { l = mixf((f32)tape[0][a & (PN - 1)], (f32)tape[0][(a + 1) & (PN - 1)], f) * (1.0f / 12000.0f); q = mixf((f32)tape[1][a & (PN - 1)], (f32)tape[1][(a + 1) & (PN - 1)], f) * (1.0f / 12000.0f); l *= minf(1, stopv * 6); q *= minf(1, stopv * 6); stopp += stopv; stopv -= 1.0f / minf(48.0f * spt, 31000.0f); }
            else l = q = 0;
        } else if (tnow >= 0) {
            if (twait > 0) twait--;
            else {
                int32_t e = imin(tpos, tlen - 1 - tpos); f32 w = e < 90 ? (f32)e * (1.0f / 90.0f) : 1.0f; uint32_t a = tbase + (uint32_t)(tnow == X_REV ? tlen - 1 - tpos : tpos);
                l = (f32)tape[0][a & (PN - 1)] * (w * (1.0f / 12000.0f)); q = (f32)tape[1][a & (PN - 1)] * (w * (1.0f / 12000.0f));
                if (++tpos >= tlen) tpos = 0;
            }
        }
        if (spn > 0) {
            f32 v = 1 - (1 - spv) * (f32)spn / (f32)spd, w = minf(1, v * 6), u = spn < 256 ? (f32)spn * (1.0f / 256.0f) : 1.0f, z, f; int32_t g = (int32_t)spr; uint32_t a;
            f = spr - (f32)g; a = tw - 1u - (uint32_t)g; z = 1 - f;      /* (between one sample and the one before it) */
            l = l * (1 - u) + (z * (f32)tape[0][a & (PN - 1)] + f * (f32)tape[0][(a - 1u) & (PN - 1)]) * (1.0f / 12000.0f) * w * u; q = q * (1 - u) + (z * (f32)tape[1][a & (PN - 1)] + f * (f32)tape[1][(a - 1u) & (PN - 1)]) * (1.0f / 12000.0f) * w * u;
            spr += 1 - v; spn--;
        }
        if (tfade < 1) { tfade += 1.0f / 200.0f; if (tnow < 0) { l *= tfade; q *= tfade; } }
        L[i] = l; R[i] = q;
    }
    /* coarser */
    crm += ((m_bits) - crm) * 0.4f; if (crm < 1e-4f) crm = 0;
    if (crm > 0.01f) for (i = 0; i < N; i++) { if (--crn <= 0) { crn = 9; crz[0] = (f32)(int32_t)(L[i] * 20.0f) * 0.05f; crz[1] = (f32)(int32_t)(R[i] * 20.0f) * 0.05f; } L[i] += (crz[0] * 0.8f - L[i]) * crm; R[i] += (crz[1] * 0.8f - R[i]) * crm; }
    /* two filters that glide in and out: 0 low pass, 1 high pass */
    for (k = 0; k < 2; k++) {
        int on = (int)(fx_on >> (X_LOW + k) & 1u), hp = k == 1;
        f32 open = hp ? -1.0f : 9.0f, to = on ? hp ? 5.0f : 2.9f : open, fg, kq = hp ? 0.9f : 0.55f, r1, b0;
        pfc[k] += (to - pfc[k]) * (on ? 0.12f : 0.25f);
        if (!on && absf(pfc[k] - open) < 0.3f) { pfc[k] = open; pf[k][0][0] = pf[k][0][1] = pf[k][1][0] = pf[k][1][1] = 0; continue; }
        fg = tanx(PI * clampf(40 * exp2x(pfc[k]), 20, 16000) / FS); r1 = fg + kq; b0 = fg / (1 + fg * r1);
        for (j = 0; j < 2; j++) {
            f32 *O = j ? R : L, s1 = pf[k][j][0], s2 = pf[k][j][1], v, w, z;
            for (i = 0; i < N; i++) { f32 u = O[i] + 1e-9f; z = (u - s2 - s1 * r1) * b0; v = s1 + z; s1 = v + z + 1e-18f; z = v * fg; w = s2 + z; s2 = w + z; O[i] = hp ? u - kq * v - w : w; }
            if (!(absf(s1) + absf(s2) < 1e6f)) s1 = s2 = 0;
            pf[k][j][0] = s1; pf[k][j][1] = s2;
        }
    }
    /* open and shut in sixteenths */
    if ((fx_on >> X_GATE & 1u) || gg < 0.999f) {
        f32 st = 1.0f / (12.0f * spt);
        if (playing) gph = frac_to(maxf(pos - (f32)N / spt, 0), 12.0f);
        for (i = 0; i < N; i++) { f32 to = (fx_on >> X_GATE & 1u) && gph > 0.5f ? 0.0f : 1.0f; gg += (to - gg) * 0.02f; L[i] *= gg; R[i] *= gg; gph += st; if (gph >= 1) gph -= 1; }
    } else gg = 1;
}
static void (*volatile punch)(uint32_t) = punch_;

void em_render(int32_t *lr, uint32_t n)
{
    int i, j, k, N, two = 0;
    f32 *L = bl[0], *R = br[0], pk;
    nc = iclamp((int)n / CS, 1, MAXC); N = nc * CS;
    prepare();
    if (c_run) two = c_run(half, 1);
    half(0);
    if (!two || c_wait() != 0) half(1);
    for (i = 0; i < N; i++) { L[i] += bl[1][i] + 1e-12f; R[i] += br[1][i] + 1e-12f; be[0][i] += be[1][i]; bs[0][i] += bs[1][i]; }
    rack((uint32_t)N);
    punch((uint32_t)N);
    /* the low end is taken out while it builds up, and comes back with the drop */
    fpos += (m_hp - fpos) * (m_hp < fpos ? 1.0f : 0.25f);
    if (fpos > 1) {
        f32 fc = 20 * exp2x(fpos * (1.0f / 24.0f)), g = tanx(PI * fc / FS), kq = 1.2f, a1 = 1 / (1 + g * (g + kq)), a2 = g * a1, a3 = g * a2;
        for (j = 0; j < 2; j++) {
            f32 *O = j ? R : L, s1 = fs1[j], s2 = fs2[j], v1, v2, v3;
            for (i = 0; i < N; i++) { v3 = O[i] - s2; v1 = a1 * s1 + a2 * v3; v2 = s2 + a2 * s1 + a3 * v3; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; O[i] = O[i] - kq * v1 - v2; }
            if (!(absf(s1) + absf(s2) < 1e6f)) s1 = s2 = 0;
            fs1[j] = s1; fs2[j] = s2;
        }
    } else fs1[0] = fs1[1] = fs2[0] = fs2[1] = 0;
    /* and the highs, when the whole song goes under water */
    lpos += (m_lp - lpos) * 0.3f;
    if (lpos < 248) {
        f32 fc = clampf(40 * exp2x(lpos * (1.0f / 28.0f)), 60, 17000), g = tanx(PI * fc / FS), kq = 0.75f, a1 = 1 / (1 + g * (g + kq)), a2 = g * a1, a3 = g * a2;
        for (j = 0; j < 2; j++) {
            f32 *O = j ? R : L, s1 = fl1[j], s2 = fl2[j], v1, v2, v3;
            for (i = 0; i < N; i++) { v3 = O[i] - s2 + 1e-12f; v1 = a1 * s1 + a2 * v3; v2 = s2 + a2 * s1 + a3 * v3; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; O[i] = v2; }
            if (!(absf(s1) + absf(s2) < 1e6f)) s1 = s2 = 0;
            fl1[j] = s1; fl2[j] = s2;
        }
    } else fl1[0] = fl1[1] = fl2[0] = fl2[1] = 0;
    /* the kind NOISE goes through a fuzz: the lows held back, what is left driven flat against the rails */
    if (song.dry == 2) for (j = 0; j < 2; j++) {
        f32 *O = j ? R : L, z = fz1[j], y = fz2[j];
        for (i = 0; i < N; i++) { f32 x = O[i]; z += (x - z) * 0.035f; x = clip((x - 0.80f * z) * 5.0f); O[i] = x * 0.42f + (x - y) * 0.34f + 1e-12f; y = x; }
        fz1[j] = absf(z) < 1e6f ? z : 0; fz2[j] = y;
    } else fz1[0] = fz1[1] = fz2[0] = fz2[1] = 0;
    /* glue, then the limiter: what comes out is 2.2 ms old, so it sees a peak coming and is down in time by an even slope */
    for (k = 0; k < nc; k++) {
        f32 g, d, *l = L + k * CS, *r = R + k * CS, q = 0, gc;
        for (i = 0; i < CS; i++) q += l[i] * l[i] + r[i] * r[i];
        q *= 0.5f / CS; if (!(q < 1e6f)) { q = 0; for (i = 0; i < CS; i++) l[i] = r[i] = 0; for (i = 0; i < NV; i++) vo[i].on = 0; }
        cenv += 1e-12f + (q - cenv) * (q > cenv ? 0.05f : 0.006f);
        gc = MASTER / (1 + (f32)song.glue * 0.045f * cenv);
#ifdef EM_EXPORT
        if (stem_) { for (i = 0; i < CS; i++) { lr[2 * (k * CS + i)] = (int32_t)(clip(l[i] * 0.6f) * 8300000.0f); lr[2 * (k * CS + i) + 1] = (int32_t)(clip(r[i] * 0.6f) * 8300000.0f); } continue; }
#endif
        pk = 0;
        for (i = 0; i < CS; i++) {                   /* the tips of the drums go into a soft knee: louder without the pumping of a limiter that works too hard */
            f32 a = l[i] * gc, b = r[i] * gc, u;
#ifndef EM_NOLIMIT
            u = absf(a); if (u > 0.62f) { u = 0.62f + 0.30f * clip((u - 0.62f) * 2.6f); a = a > 0 ? u : -u; }
            u = absf(b); if (u > 0.62f) { u = 0.62f + 0.30f * clip((u - 0.62f) * 2.6f); b = b > 0 ? u : -u; }
#else
            (void)u;
#endif
            l[i] = a; r[i] = b; pk = maxf(pk, maxf(absf(a), absf(b)));
        }
        lneed[0] = lneed[1]; lneed[1] = lneed[2]; lneed[2] = lneed[3]; lneed[3] = pk > 0.90f ? 0.90f / pk : 1.0f;
        g = lheld ? lim : lim + (1 - lim) * 0.006f;
        if (lheld) lheld--;
        for (j = 1; j < 4; j++) { f32 z = lim + (lneed[j] - lim) / (f32)j; if (lneed[j] < g) { lheld = 24; g = minf(g, z); } }
        g = minf(g, lneed[0]);
        d = (g - lim) / CS;
        for (i = 0; i < CS; i++) {
            f32 a = ldl[0][ldn + i], b = ldl[1][ldn + i];
            ldl[0][ldn + i] = l[i]; ldl[1][ldn + i] = r[i];
            lim += d; a *= lim; b *= lim;
            if (absf(a) > 0.92f) a = (a > 0 ? 1.0f : -1.0f) * (0.92f + 0.07f * clip((absf(a) - 0.92f) * 5.0f));
            if (absf(b) > 0.92f) b = (b > 0 ? 1.0f : -1.0f) * (0.92f + 0.07f * clip((absf(b) - 0.92f) * 5.0f));
            lr[2 * (k * CS + i)] = (int32_t)(a * 8300000.0f); lr[2 * (k * CS + i) + 1] = (int32_t)(b * 8300000.0f);
        }
        ldn = ldn + CS < LDN ? ldn + CS : 0;
        lim = g; loud = maxf(pk, loud * 0.98f + 1e-12f);
    }
    if (!STEM_ && (!eng_local || loc_ < 1)) for (i = 0; i < N; i++) { loc_ = clampf(loc_ + (eng_local ? 0.001f : -0.001f), 0, 1); lr[2 * i] = (int32_t)((f32)lr[2 * i] * loc_); lr[2 * i + 1] = (int32_t)((f32)lr[2 * i + 1] * loc_); }
    if (want_play < 0) { for (i = j = 0; i < NSONG; i++) j += vo[i].on; if (!playing && !j) busy = 0; }
}
void eng_init(void)
{
    int i, j; uint8_t *z = (uint8_t *)vo;
    for (i = 0; i < (int)sizeof vo; i++) z[i] = 0;
    for (i = 0; i < EN; i++) eb[0][i] = eb[1][i] = 0;
    for (i = 0; i < RSUM; i++) rb[i] = 0;
    for (i = 0; i < RL; i++) { rp[i] = 0; rlp[i] = 0; }
    for (j = 0; j < 3; j++) for (i = 0; i < 512; i++) ap_[j][i] = 0;
    for (i = 0; i < LDN; i++) ldl[0][i] = ldl[1][i] = 0;
    for (i = 0; i < 4; i++) lneed[i] = 1;
    for (i = 0; i < NCH; i++) for (j = 0; j <= MAXC; j++) { chl[i][j] = 1; chc[i][j] = 0; }
    ew = apw = 0; elp[0] = elp[1] = ehp[0] = ehp[1] = eL = eR = rhp = 0; etime = 8000; fpos = m_hp = 0; lim = 1; cenv = 0; ldn = lheld = 0; loud = 0; playing = busy = ended = 0; want_play = -1; pt = 9; tick_ = 0; m_verb = 1; dcy = 0.8f; rlfo = 0; level = lavg = lrest = 0; m_wash = 0; for (i = 0; i <= MAXC; i++) pump_[i] = 1;
    for (i = 0; i < 2; i++) fl1[i] = fl2[i] = fs1[i] = fs2[i] = 0;
    fz1[0] = fz1[1] = fz2[0] = fz2[1] = 0; pi_ = 0; m_lp = lpos = 255; m_bits = 0;
    for (i = 0; i <= NCH; i++) { for (j = 0; j < NPAR; j++) chp[i][j] = 0; chp[i][P_DEC] = chp[i][P_DRV] = chp[i][P_TON] = 1; if (i < NCH) { cuts[i] = 0; swap[i] = -1; layer_[i] = 1; } }
    for (i = 0; i < NMO; i++) mo[i].on = 0;
    mclk = 0; mplay = mo_quiet = 0; xgood = xarm = xl = xon = want_off = 0; xspp = -1; hge = hand(H_ECHO); hgs = hand(H_SPACE); loc_ = 1;
    tempo_ = semi_ = loop_n = arp_m = 0; swing_ = -1; an_ = 0; aoff = -1; apos = 0;
    pos = 0; evi = 0; spt = FS * 60.0f / (125.0f * (f32)TPQ); beat_s = 0.48f; want_seek = -1; want_quiet = 0; qi_r = qi_w; live_now = live_lev = 1; for (i = 0; i <= MAXC; i++) you_[i] = 1; for (i = 0; i <= NCH; i++) trk_[i] = 1; off_ = was_off = 0; spn = 0; fx_on = 0; fx_tape = tnow = -1; tw = 0; tfade = 1; gph = 0; gg = 1; crm = 0; crn = 0; next_line = 0;
    for (i = 0; i < 2; i++) { pfc[i] = i == 1 ? -1.0f : 9.0f; pf[i][0][0] = pf[i][0][1] = pf[i][1][0] = pf[i][1][1] = 0; }
    for (i = 0; i < PN; i++) tape[0][i] = tape[1][i] = 0;
}
