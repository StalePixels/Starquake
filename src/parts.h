/* The parts of the program around the rules: pages, main memory, and the calls
 * into the banks. */
#ifndef PARTS_H
#define PARTS_H

#include <stdint.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "game.h"

/* --- pages. gfx/pictures.json gives out 50 to 69. --- */
#define PAGE_LOW     43         /* at 0x2000 after the start-up: arrays */
#define PAGE_SECOND  44         /* to 49: the second Layer 2 screen, bank 22 */
#define PAGE_ORIG    DATA_GAME  /* 50: the original's memory from 0x4000 */
#define PAGE_BACK    70         /* to 92: what is behind the rooms, 5 pictures of 36864 */
#define BANK_RULES   16
#define BANK_VIEW    17
#define BANK_FRONT   18
#define RULES        SP_BANK16(BANK_RULES)
#define VIEW         SP_BANK16(BANK_VIEW)
#define FRONT        SP_BANK16(BANK_FRONT)

/* Two windows. A function maps what it uses and does not put it back. o8 uses
 * WIN_B. The interrupt uses neither. */
#define WIN_A        0x4000     /* MMU2: what is read */
#define WIN_B        0x6000     /* MMU3: what is written, and bytes of the original */

#define LOW(address) __at (address)
#define LOW_WAVE     0x2000     /* 1024 */
#define LOW_LUT      0x2400     /* 8 of 256: a colour for a shade */
#define LOW_SPRITES  0x2C00     /* 640 */
#define LOW_ZONES    0x2E80     /* 320 */
#define LOW_TILES    0x3000     /* 152 of 3 */
#define LOW_FREE     0x3200

/* --- sys.c --- */
extern volatile uint8_t ticks;
extern uint8_t hz60;
void sys_start(void);
void tick_wait(void);                   /* to the next 1/50 s */
void ticks_wait(uint16_t n);
#define SPRITES_MAX 100
#define SPRITE_LIST  SP_PTR(LOW_SPRITES)     /* 5 bytes each */
extern uint8_t sprite_n;                /* as many as the interrupt sends */
extern volatile uint8_t sprites_ready;

/* --- keys.c --- */
enum { BY_KEMPSTON, BY_CURSOR, BY_SINCLAIR, BY_KEYS, BY_OWN };
extern uint8_t control;
extern uint8_t keys_given;              /* main.c: the last answer of keys_read */
extern uint8_t own_keys[6];
uint8_t key_now(void);                  /* the letter of the only key that is down, or 0 */
void key_up(void);
void keys_choose(void);                 /* after a change of control */

/* --- draw.c: Layer 2, in cells of 8 x 8 --- */
extern uint8_t screen_page;             /* the first page of the screen to draw on */
extern uint8_t zone;
void draw_start(void);
void tile_draw(uint8_t id, uint8_t col, uint8_t row, uint8_t colour, uint8_t ink);
void char_draw(uint8_t c, uint8_t col, uint8_t row, uint8_t colour);
void box_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t index);    /* in pixels, 0 is 256 */
void back_put(uint8_t col, uint8_t row, uint8_t w, uint8_t h);  /* what is behind the room */
void screen_hidden(void);               /* draw on the screen that does not show */
uint8_t screen_is_hidden(void);
void screen_show(void);                 /* shows the one that was drawn on. More goes on it */
void screen_copy(uint8_t y, uint8_t h); /* lines of the screen that shows, in 16s */

/* --- sound.c --- */
void sound_start(void);
void sound_frame(void);                 /* in the interrupt */
void sound_fill(void);
void sound_noise(uint8_t n);
void sound_tone(uint8_t tone);          /* the voice of a pass */
void sound_tune(uint8_t n);             /* 1 to 5 */
uint8_t sound_busy(void);
void sound_stop(void);
extern const uint16_t noise_time[];     /* in 1/256 of 1/50 s */

/* --- text.c: the texts of the original --- */
void text_draw(uint16_t at, uint8_t colour);    /* 0: the colours that it has */
void text_place(uint8_t row, uint8_t col, uint8_t colour);
void text_char(uint8_t c);
extern uint8_t text_row, text_col, text_ink;

extern uint8_t core_colour[9];
extern uint16_t clock_seconds;          /* since the start of the game */

/* --- bank view --- */
void *view_start(void);
void *view_room(void);
void *view_frame(void);
void *view_sprites(void);
void *view_panel(void);
void *view_panel_all(void);
void *view_scene(void *what);           /* what, and n in the high byte */
void *view_core(void *at);
void *view_zone(void);                  /* the colours of `zone` */
void *sprites_none(void);

/* --- bank front --- */
void *front_start(void);
void *front_menu(void);                 /* returns when a game starts */
void *front_report(void);
void *front_over(void);

#endif
