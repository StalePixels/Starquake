/* The state of the game, and the random numbers. They are in main memory: the
 * other banks use them too. */
#include "../game.h"

being_t being[BEINGS];
blob_t blob;
uint16_t room;
uint8_t lives, power[3];
held_t held[6];
uint8_t core[9];
uint8_t missing, guardians;
uint8_t digit[6], bonus[6];
uint8_t percent;
uint16_t frames;
uint8_t won;
uint8_t cell[832];
object_t object[OBJECTS + 1];
uint8_t nobjects;
zap_t zap[ZAPS];
uint8_t nzaps;
step_t steps[STEPS];
item_t item[ITEMS];
uint8_t gift_col, gift_row, gift, gift_colour;
uint8_t broken_col, broken_row;
uint8_t door_col, door_row, door_open, door_shown;
uint8_t room_colour[4];
uint8_t flick_at, flick_colour, flick[96];
uint8_t beings_n;
uint8_t npipes, pipe_col[8], pipe_row[8];
uint8_t pad_x, pad_y;
tile_t tile[TILES];
voice_t voice;
uint8_t rnd[6];
panel_t panel;
uint8_t tint;
uint8_t core_colour[9];

/* ---- the random numbers ---- */

static uint8_t slow, slower;            /* when the slow ones go on */

void random_restart(void)
{
    slow = slower = 3;
}

/* Three numbers of 16 bits. The first changes each time, the second each 5
 * times, the third each 11 times of the second. */
void random_next(void)
{
    uint16_t a = rnd[0] | (uint16_t)rnd[1] << 8, b = rnd[2] | (uint16_t)rnd[3] << 8, c, d;
    a = a + (a << 8 | a >> 8) + 0x29 + b;
    rnd[0] = a;
    rnd[1] = a >> 8;
    if (--slow)
        return;
    slow = 5;
    c = rnd[4] | (uint16_t)rnd[5] << 8;
    d = b * 17 + 0xC5 + c;
    rnd[2] = d;
    rnd[3] = d >> 8;
    if (--slower)
        return;
    slower = 11;
    c = ((c << 1) + a) * 2 + 0x4BBB;
    rnd[4] = c;
    rnd[5] = c >> 8;
}
