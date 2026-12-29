/* Inside the rules. */
#ifndef RULES_H
#define RULES_H
#include "../game.h"

/* Where the original has its tables. */
#define T_ROOMS   0x7530        /* 12 a room */
#define T_BLOCKS  0x9840        /* 4 tiles each */
#define T_KINDS   0x9740
#define T_TILES   0xEB23
#define T_VOICES  0xA607
#define T_FALL    0xC751
#define T_GIFTS   0xCCBC
#define T_WAYS    0xA2B9
#define T_GUARDS  0x9FB2
#define T_GUARD   0x9FC0        /* 19 bytes: all of a guardian after its place */
#define T_BURST   0xC498        /* for each of 4: a direction, and when it starts */
#define T_LOOKS   0xCA0B        /* a picture for each turn of BLOB on the pad */
#define T_PORTS   0xD036
#define T_DOORS   0x95F0

/* How a way out of the room was taken. */
enum { OUT_EDGE = 0, OUT_DEAD_ENTRY = 1, OUT_BACK = 3, OUT_PORT = 4, OUT_PASSAGE = 5, OUT_END = 0xFE, OUT_NONE = 0xFF };
/* What kills. */
enum { DEAD_NOT = 0xFF, DEAD_ZAP = 0x00, DEAD_TOUCH = 0x01, DEAD_TIRED = 0x02, DEAD_PIPE = 0x11, DEAD_SPIKE = 0x10 };

extern uint8_t way_out;                    /* how the last room was left */
extern uint8_t world_seed[2];
extern uint8_t *gift_there, *unseen;
extern uint8_t door_id;
extern uint8_t dead;                    /* what killed, or DEAD_NOT */
extern uint8_t things;                  /* the gift and the items in the room */

/* room.c */
void room_build(void);
uint8_t bit_get(uint8_t *bits);
uint8_t bit_take(uint8_t *bits);
void object_add(uint8_t col, uint8_t row, uint8_t type);
uint16_t cell_at(uint8_t x, uint8_t y);
void cells_put(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t v);
uint8_t blocked_x(uint8_t x, uint8_t y);
uint8_t blocked_y(uint8_t x, uint8_t y);
uint8_t modulo(uint8_t v, uint8_t n);
void door_clear(void);
item_t *item_in(uint8_t row);
void random_restart(void);

/* beings.c */
void beings_enter(void);
void beings_hide(uint8_t n);
void beings_pads(void);
uint8_t beings_pass(void);              /* 0, or what killed */
void beings_boot(void);

/* blob.c */
uint8_t blob_pass(void);
void shot_off(void);
void pad_follow(void);

/* scenes.c */
uint8_t panel_door(void);
uint8_t panel_swap(void);
uint8_t panel_port(void);
void core_room(void);

/* rules.c. The calls from main memory have a result that nobody uses. */
void pass_end(void);
void noise(uint8_t n);
void spend(uint8_t which, uint8_t n);
void score_add(void);
void show_state(void);
void score_final(void);
#ifdef HOST
extern void (*rules_game_hook)(void);   /* a test can change the start */
#endif
#endif
