/* The state of the game, and the calls between its parts. docs/map.md has the
 * rules of the original; the names here are the map's. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#ifdef HOST
#define FAR_CODE
#else
#define FAR_CODE
#endif

/* Addresses in the original. A picture's name is its address there. */
#define PIC_NONE    0xDF40
#define PIC_PAD     0xAFC8
#define PIC_SHOT    0xB088      /* 4 pictures of 48 bytes: the shot of the pad */
#define PIC_BIRTH   0xB148
#define PIC_BEING   0xB208      /* 17 of 192 bytes: guardian, pipe, 15 creatures */
#define PIC_PIPE    0xB2C8
#define PIC_BURST   0xBEC8
#define PIC_LIFT    0xBF88
#define PIC_RIGHT   0xE074      /* BLOB: 4 pictures */
#define PIC_LEFT    0xE374
#define PIC_TURN    0xE674      /* 3 pictures */
#define PIC_BOLT_R  0xE8B4
#define PIC_BOLT_L  0xE974
#define PIC_STEP    0xC0

#define KEY_RIGHT 1
#define KEY_LEFT  2
#define KEY_DOWN  4
#define KEY_UP    8
#define KEY_FIRE  16
#define KEY_QUIT  32

#define ROOM_CORE   0xC7
#define ROOM_BEFORE 0xC6

/* A thing that moves. x is from the left, y from the bottom: the top row of the
 * picture is line 191 - y. y = 0 is no thing. */
typedef struct {
    uint8_t x, y;
    uint16_t pic;
    uint8_t colour;
    uint8_t home_x, home_y;
    uint8_t dir;                /* the bits of KEY_ */
    uint16_t own;               /* its picture when it is there */
    uint8_t dx, dy;
    uint8_t period, wait;       /* quarter passes from move to move */
    uint8_t state, t;           /* 0 birth, 1 there, 2 burst */
    uint8_t turn, turn_wait, kind;
} being_t;

typedef struct { uint8_t x, y, type; } object_t;            /* a thing in the room that does something */
typedef struct { uint8_t col, row, wait, time, on; } zap_t;
typedef struct { uint8_t col, row, stage, wait; } step_t;   /* a platform; row 0 is free */
typedef struct { uint8_t col, row, room, id; } item_t;      /* col has the colour in bits 5 to 7, row has bit 8 of the room in bit 7 */
typedef struct { uint8_t id, colour; } held_t;

#define BEINGS  6               /* 0 BLOB (not used), 1 to 4, 5 the shot */
#define ITEMS   45
#define OBJECTS 21
#define STEPS   12
#define ZAPS    6
#define DOORS   8

extern being_t being[BEINGS];
#define shot being[5]
#define pad  being[4]

typedef struct {
    uint8_t x, y;
    uint16_t pic;
    uint8_t colour;
    uint8_t mode;               /* 0 walks, 1 in a lift, 2 on the pad */
    uint8_t keys, last_keys;
    uint8_t walk, turn, fire, tick, fall;
    uint8_t shot_dir, side, laid;
    uint8_t pad_shot, bounces, shot_tick;
    uint8_t tired;              /* takes energy at 120 */
    uint8_t take, took;
} blob_t;
extern blob_t blob;

extern uint16_t room;
extern uint8_t lives, power[3];         /* energy, platforms, laser: 0 to 127 */
extern held_t held[6];                  /* 0 just taken, 1 to 4 carried, 5 just dropped */
extern uint8_t core[9];                 /* the piece in each place, with bit 7 while it is missing */
extern uint8_t missing, guardians;
extern uint8_t digit[6], bonus[6];      /* the score, and what comes to it */
extern uint8_t percent;
extern uint16_t frames;                 /* since the start of the game, 50 a second */
extern uint8_t won;

extern uint8_t cell[832];               /* attributes: bit 6 clear is solid, 0x64 a lift. The rows under the screen are free */
extern object_t object[OBJECTS + 1];
extern uint8_t nobjects;
extern zap_t zap[ZAPS];
extern uint8_t nzaps;
extern step_t steps[STEPS];
extern item_t item[ITEMS];
extern uint8_t gift_col, gift_row, gift, gift_colour;
extern uint8_t broken_col, broken_row;   /* a floor that broke: 4 cells */
extern uint8_t door_col, door_row, door_open, door_shown;
extern uint8_t room_colour[4];
extern uint8_t flick_at, flick_colour, flick[96];
extern uint8_t beings_n;
extern uint8_t npipes, pipe_col[8], pipe_row[8];
extern uint8_t pad_x, pad_y;            /* where the room has a pad; both 0: none */

/* A tile of the room, in the order in which they are drawn. */
typedef struct { uint8_t id, col, row, colour, ink; } tile_t;
extern tile_t tile[48];
#define TILES 48

/* The sound that goes on during play, one tone for each frame. */
typedef struct { uint8_t now, next, left, pitch, step, twist, wait, time; uint8_t tone; } voice_t;
extern voice_t voice;                   /* tone: 0 is silence, else half a period less one */

extern uint8_t rnd[6];                  /* the random numbers, as the original's bytes */
#define RND0 rnd[0]
#define RND1 rnd[1]
void random_next(void);

/* The rules. */
void rules_boot(void);                  /* once */
void rules_game(void);                  /* a game, from its start to its end */

/* The panels with a code, a choice or a name. */
typedef struct {
    uint8_t count, col, row;
    uint8_t want[3], got[3];
    uint8_t offer[5];
    uint8_t name[5];
} panel_t;
extern panel_t panel;
extern uint8_t tint;                    /* the colour for the texts of a panel */

/* What the rules ask from the rest of the program. */
uint8_t o8(uint16_t a);                 /* a byte of the original's memory */
uint8_t keys_read(void);
uint16_t clock_now(void);
void show_room(void);                   /* a new room */
void show_frame(void);                  /* one pass, 1/50 s */
void show_wait(uint8_t n);              /* frames with no pass */
void show_panel(void);                  /* score, lives, powers, things held */
void show_noise(uint8_t n);             /* the game waits for this sound */
enum { SCENE_DOOR, SCENE_DOOR_TRY, SCENE_DOOR_HIT, SCENE_DOOR_END, SCENE_SWAP, SCENE_SWAP_PICK, SCENE_PORT, SCENE_PORT_KEY,
    SCENE_PORT_GO, SCENE_PORT_BAD, SCENE_CORE, SCENE_CORE_FIT, SCENE_CORE_FLASH, SCENE_DYING };
void show_scene(uint8_t what, uint8_t n);
uint8_t key_typed(uint8_t low, uint8_t high);   /* waits for a key between the two */

#endif
