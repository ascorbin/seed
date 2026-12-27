/* SEED: what the firmware (app/), the browser version and the tests see of it. */
#pragma once
#include <stdint.h>
#define EM_VERSION "0.071"
enum { B_FX_, B_SEL_, B_ENV_, B_LFO_, B_EDIT_, B_GLO_, B_HOME_, B_SAVE_, B_ARP_, B_SEQ_, B_PLAY_, B_REC_, B_OCTDN_, B_OCTUP_, NBTN };
enum { E_SELECT, E_ALGO, E_PRESET, E_K1, E_K2, E_K3, E_K4, NENC };
void em_init(void);
void em_button(int b, int down);
void em_encoder(int e, int steps);
void em_key(int k, int down, int vel);   /* k 0..26, F3 to G5 */
int em_frame(uint32_t ms, int *y0, int *y1);     /* works on: a slice of composing, the picture. 1: rows y0..y1 are new */
void em_rows(uint16_t *d, int y, int n);     /* n rows of the picture from y on: 240 x RGB565, high byte first */
uint32_t em_button_leds(void);
uint32_t em_key_leds(void);
void em_render(int32_t *lr, uint32_t n); /* n a multiple of 32, 256 at most; 24 bit */
void em_two_cores(int (*run)(void (*fn)(uint32_t), uint32_t), int (*wait)(void));
void em_load(int pct);
void em_panic(void);
void em_all_new(void);                   /* the picture was borrowed: draw it whole */
void *em_scratch(void);                  /* the picture's memory, 57600 bytes, to borrow within a frame */
uint32_t em_number(void);                /* the number of the song that is there */
void em_set_number(uint32_t n);          /* before the first frame: the song from last time */
/* what outlives the power: songs composed (0), favorites (1 liked, 2 no longer), how it goes on after a song (3). A record is what it is
 * << 30 | the number. em_restore them in the order they were made, before em_set_number; em_take hands out each new one once; em_rec
 * tells the whole state as records, for hosts that keep it in one piece (em_version changes with it) */
void em_restore(uint32_t rec);
int em_take(uint32_t *rec);
int em_recs(void);
uint32_t em_rec(int i);
uint32_t em_version(void);
uint32_t em_last(void);                  /* the last song composed, 0xFFFFFFFF: none */
void em_intro(void);                    /* the next pictures: the name, and how it becomes the number. Any key, button or knob ends it */
int em_playing(void);
int em_composing(void);
