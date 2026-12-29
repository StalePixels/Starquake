/* The creatures of a room, the pad under BLOB, and the guardians of the core. */
#include <string.h>
#include "rules.h"
#include "../bank.h"

BANK_ARRAY(being_t, before, 4);               /* those of the room before this one */
static uint16_t room_last, room_older;
static uint8_t count_older, still_there;    /* passes for which they wait */
BANK_ARRAY(uint8_t, mask, 4);
BANK_ARRAY(uint8_t, value, 4);
static uint8_t calm;

/* A creature without its place, from 19 bytes of the original. */
static void being_read(being_t *b, uint16_t a)
{
    b->pic = o8(a) | (uint16_t)o8(a + 1) << 8;
    b->colour = o8(a + 2);
    b->home_x = o8(a + 3);
    b->home_y = o8(a + 4);
    b->dir = o8(a + 6);
    b->own = o8(a + 7) | (uint16_t)o8(a + 8) << 8;
    b->dx = o8(a + 10);
    b->dy = o8(a + 11);
    b->period = o8(a + 12);
    b->wait = o8(a + 13);
    b->state = o8(a + 14);
    b->t = o8(a + 15);
    b->turn = o8(a + 16);
    b->turn_wait = o8(a + 17);
    b->kind = o8(a + 18);
}

/* The original starts with creatures that were in its memory when it was saved. */
void beings_boot(void)
{
    uint8_t i;
    for (i = 0; i < 4; ++i) {
        uint16_t a = 0x959C + 21 * i;
        being_t *b = before + i;
        b->x = o8(a);
        b->y = o8(a + 1);
        being_read(b, a + 2);
    }
    still_there = o8(0x9C40);
    room_last = o8(0x9C41) | (uint16_t)o8(0x9C42) << 8;
    beings_n = o8(0x9C43);
    room_older = o8(0x9C44) | (uint16_t)o8(0x9C45) << 8;
    count_older = o8(0x9C46);
    calm = o8(0x9DB9);
    for (i = 0; i < 4; ++i) {
        mask[i] = o8(0x9DBA + i);
        value[i] = o8(0x9DBE + i);
    }
}

void beings_hide(uint8_t n)
{
    being_t *b = being + 1;
    for (; n; --n, ++b) {
        b->x = b->y = 0;
        b->pic = PIC_NONE;
    }
}

/* A new creature: four bytes that are random, but as much alike in one room as
 * the masks say. */
static void being_new(being_t *b)
{
    uint8_t i, kind, v;
    for (i = 0; i < 4; ++i) {
        random_next();
        value[i] ^= RND0 & mask[i];
    }
    kind = value[0] & 31;
    if (mask[0] & 31)
        kind = modulo(RND1, 15) + 2;
    b->own = PIC_BEING + kind * PIC_STEP;
    v = value[0] >> 5;
    if (mask[0] & 128) {
        random_next();
        v = modulo(RND0, 5) + 2;
    }
    b->colour = v;
    b->wait = value[1];
    b->period = modulo(value[2] >> 4, 5) + 4;
    v = value[2] & 15;
    b->turn = v ? 2 << modulo(v, 5) : 0x64;
    b->turn_wait = 8;
    b->kind = kind == 2 ? 5 : modulo(value[3] & 15, 5);
    b->dir = value[3] & 1 ? 0xAA : 0x55;
    b->x = 0;
    b->y = 15;
    b->pic = PIC_NONE;
    b->dx = b->dy = 2;
    b->state = b->t = 0;
    /* a place to be born: 2 x 2 cells of air */
    for (i = 1; i != 0x64; ++i) {
        uint8_t x, y;
        uint16_t at;
        random_next();
        v = RND0;
        if (!(v & 1)) {
            x = (modulo(v >> 1, 23) + 4) << 3;
            y = RND1 & 1 ? 0x11 : 0x8D;
        } else {
            y = ((modulo(v >> 1 | 128, 9) + 6) << 3) - 1;
            x = RND1 & 128 ? 2 : 0xEE;
        }
        at = cell_at(x, y);
        if ((cell[at] & 0x60) != 0x40 || !(cell[at + 1] & 0x40) || !(cell[at + 33] & 0x40) || !(cell[at + 32] & 0x40))
            continue;
        b->home_x = x;
        b->home_y = y;
        return;
    }
    b->y = 0;
}

static void beings_new4(void)
{
    uint8_t i;
    for (i = 4; i; --i)
        being_new(being + i);
}

static void beings_make(void)
{
    uint8_t c, i;
    beings_n = 4;
    random_next();
    calm = RND1;
    if (RND0 & 128) {
        memset(mask, 0xFF, 4);
        beings_new4();
    } else {
        random_next();
        value[0] = modulo(RND0, 15) + 2;
        mask[0] = 0xE0;
        mask[1] = mask[2] = mask[3] = 0xFF;
        c = RND1;
        if (c & 1) {
            random_next();
            value[0] |= (uint8_t)((modulo(RND0, 5) + 2) << 5);
            mask[0] = 0;
        }
        random_next();
        value[2] = RND0;
        if (c & 2) mask[2] &= 0x0F;
        if (c & 4) value[2] &= 0xF0;
        if (c & 8) mask[2] &= 0xF0;
        value[3] = RND1;
        if (c & 16) mask[3] = 0;
        beings_new4();
        if ((c & 0x60) == 0x60) {
            memset(mask, 0xFF, 4);
        }
    }
    /* The pipes: a thing goes from side to side on each. */
    for (i = npipes; i; --i) {
        being_t *b = being + i;
        uint8_t k = npipes - i;
        if (i > 4)
            continue;
        b->x = pipe_col[k] << 3;
        b->y = ((24 - pipe_row[k]) << 3) - 1;
        b->pic = PIC_PIPE;
        b->dir = 1;
        b->period |= 8;
        b->wait = b->state = 1;
        b->kind = 6;
    }
}

static void pad_put(uint8_t x, uint8_t y)
{
    pad.x = x;
    pad.y = y - 8;
    pad.pic = PIC_PAD;
    pad.colour = 7;
}

void pad_follow(void)
{
    pad_put(blob.x, blob.y);
}

/* The pad of the room, or the one that BLOB is on, takes the place of a creature. */
void beings_pads(void)
{
    if (pad_x | pad_y) {
        pad_put(pad_x, pad_y);
        beings_n = 3;
    }
    if (blob.mode == 2) {
        pad_follow();
        beings_n = 3;
    }
}

static void guardians_make(void)
{
    uint8_t i, at;
    beings_n = 4;
    for (i = 1; i < 5; ++i) {
        being[i].x = being[i].y = 0;
        being[i].pic = PIC_NONE;
        being[i].colour = 0;
    }
    random_next();
    at = RND0 & 6;
    for (i = 1; i <= guardians; ++i, at += 2) {
        being_t *b = being + i;
        b->x = o8(T_GUARDS + at);
        b->y = o8(T_GUARDS + 1 + at);
        being_read(b, T_GUARD);
    }
}

void beings_enter(void)
{
    uint8_t i, count;
    uint16_t older;
    if (room == ROOM_CORE) {
        guardians_make();
        return;
    }
    if (room == ROOM_BEFORE) {
        room_older = room;
        count_older = 4;
        still_there = 4;
        memset(before, 0, 4 * sizeof(being_t));
    }
    for (i = 0; i < 4; ++i) {
        being_t t = being[i + 1];
        being[i + 1] = before[i];
        before[i] = t;
    }
    older = room_older;
    count = count_older;
    room_older = room_last;
    count_older = beings_n;
    room_last = room;
    i = still_there;
    still_there = 0xB4;
    if (i && room == older) {
        if (count == 3)
            being_new(being + 4);
        beings_n = 4;
    } else
        beings_make();
    beings_pads();
}

static uint8_t near(uint8_t a, uint8_t b, uint8_t n)
{
    return (uint8_t)(a < b ? b - a : a - b) < n;
}

/* Random bits that are other ones for each creature. */
static uint8_t bits_of(uint8_t i)
{
    i &= 7;
    return RND0 << i | RND0 >> (8 - i);
}

static void turn_chase(being_t *b)
{
    b->dir = (b->x < blob.x ? KEY_RIGHT : KEY_LEFT) | (b->y < blob.y ? KEY_UP : KEY_DOWN);
}

static void turn_slope(being_t *b, uint8_t i)
{
    uint8_t v;
    b->dx = b->dy = 2;
    b->dir = v = o8(T_WAYS + (bits_of(i) & 7));
    if (v == 1 || v == 2 || v == 4 || v == 8)
        return;
    v = bits_of(i);
    if (v & 128)
        return;
    b->dx = v & 64 ? 2 : 1;
    b->dy = v & 64 ? 1 : 2;
}

/* A new direction. Returns 1 when the pass ends here for all creatures: a fault
 * of the original, when it is the turn of the thing on a pipe. */
static uint8_t turn(being_t *b, uint8_t i)
{
    uint8_t v;
    switch (b->kind) {
    case 0:
        b->dx = b->dy = 2;
        if (!(b->dir & 11))
            b->dir |= 2;
        if (!(b->dir & 12))
            b->dir |= 8;
        return 0;
    case 1:
        b->dx = b->dy = 2;
        b->dir = o8(T_WAYS + ((bits_of(i) & 3) << 1));
        break;
    case 2:
        b->dx = b->dy = 2;
        b->dir = o8(T_WAYS + (bits_of(i) & 7));
        break;
    case 3:
        turn_slope(b, i);
        break;
    case 4:
        turn_chase(b);
        break;
    case 5:
        b->dir = 0;
        v = bits_of(i);
        if (v & 1)
            return 0;
        if (v >> 1 < 0x46)
            turn_chase(b);
        else
            turn_slope(b, i);
        break;
    default:
        if (b->kind != 6)
            return 0;
        b->dir &= 3;
        if (!b->dir)
            b->dir = 1;
        b->dx = b->dy = 2;
        return 1;
    }
    if (b->turn == 0x64)
        b->turn_wait = ((RND1 & 3) + 1) << 1;
    return 0;
}

static void move(being_t *b)
{
    uint8_t v;
    if (b->x < 3)
        b->dir = (b->dir & 0xFC) | 1;
    else if (b->x >= 0xEE)
        b->dir = (b->dir & 0xFC) | 2;
    else if ((v = blocked_x(b->x, b->y) & 3) != 0)
        b->dir = (b->dir & 0xFC) | (v ^ 3);
    if (b->dir & 1)
        b->x += b->dx;
    if (b->dir & 2)
        b->x -= b->dx;
    if (!((b->x | (b->y + 1)) & 7)) {
        /* It does not go up or down at the cells of a lift, and looks a row too high. */
        const uint8_t *c = cell + cell_at(b->x, b->y + 1);
        if (c[0] == 0x64 || c[1] == 0x64 || c[32] == 0x64 || c[33] == 0x64)
            return;
    }
    if (b->y < 0x12)
        b->dir = (b->dir & 0xF3) | 8;
    else if (b->y >= 0x8D)
        b->dir = (b->dir & 0xF3) | 4;
    else if (b->kind != 6 && (v = blocked_y(b->x, b->y) & 12) != 0)
        b->dir = (b->dir & 0xF3) | (v ^ 12);
    if (b->dir & 4)
        b->y -= b->dy;
    if (b->dir & 8)
        b->y += b->dy;
}

uint8_t beings_pass(void)
{
    uint8_t i, k;
    if (still_there)
        --still_there;
    random_next();
    for (i = beings_n; i; --i) {
        being_t *b = being + i;
        if (!b->y)
            continue;
        for (k = 4; k; --k) {
            if (b->state != 2 && (b->state || b->t)) {
                if (near(b->x, shot.x, 14) && near(b->y, shot.y, 14)) {
                    bonus[4] = (uint8_t)((b->pic >> 8) - 0xAE) << 1;
                    score_add();
                    shot_off();
                    noise(18);
                    voice.next = 11;
                    b->pic = PIC_BURST;
                    b->colour = 7;
                    b->state = 2;
                    b->t = 0;
                }
                if (b->state == 1 && near(b->x, blob.x, 14) && near(b->y, blob.y, 11)) {
                    if (b->pic < 0xB400) {
                        blob.pic = b->pic;
                        blob.colour = b->colour;
                        return (uint8_t)b->pic == 0xC8 ? DEAD_PIPE : DEAD_TOUCH;
                    }
                    blob.tired += 10;
                }
            }
            if (--b->wait)
                continue;
            b->wait = b->period;
            if (b->state == 0) {
                if (!b->t++) {
                    b->pic = PIC_BIRTH;
                    b->x = b->home_x;
                    b->y = b->home_y;
                    voice.next = (RND0 & 3) + 1;
                } else if (b->t == 0x11) {
                    b->state = 1;
                    b->t = 0;
                    b->pic = b->own;
                }
            } else if (b->state == 2) {
                if (++b->t == 8) {
                    b->x = b->y = 0;
                    b->pic = PIC_NONE;
                    if ((RND0 & 0xE0) >= calm) {
                        b->y = 15;
                        being_new(b);
                    }
                    break;
                }
            }
            if (!--b->turn_wait) {
                b->turn_wait = b->turn;
                if (turn(b, i))
                    return 0;
            }
            move(b);
        }
    }
    return 0;
}
