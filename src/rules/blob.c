/* BLOB: how it walks, falls, rides, shoots, and what it does with the things in a room. */
#include <string.h>
#include "rules.h"

static uint8_t foot = 0x14;

void shot_off(void)
{
    shot.x = 0;
    shot.y = 15;
    shot.pic = PIC_NONE;
    blob.shot_dir = blob.pad_shot = blob.bounces = 0;
}

static uint8_t row_line(uint8_t y)      /* the line of the row of cells that y is in */
{
    return ((y + 1) & 0xF8) - 1;
}

static void step_sound(void)
{
    foot ^= 1;
    noise(foot);
}

static void walk(uint8_t left_side)
{
    uint8_t end = left_side ? 4 : 0;
    if (!(blocked_x(blob.x, blob.y) & (left_side ? 2 : 1)))
        blob.x += left_side ? -2 : 2;
    if (++blob.tick < 3)
        return;
    blob.tick = 0;
    if (blob.turn != end) {
        blob.turn += left_side ? 1 : -1;
        blob.walk = 0;
        if (blob.turn != end) {
            blob.pic = PIC_TURN + (blob.turn - 1) * PIC_STEP;
            return;
        }
    }
    step_sound();
    blob.walk = (blob.walk + 1) & 3;
    blob.pic = (left_side ? PIC_LEFT : PIC_RIGHT) + blob.walk * PIC_STEP;
}

static void lift(void)
{
    blob.keys &= ~KEY_UP;
    if (!(blocked_y(blob.x, blob.y) & 8))
        blob.y += 2;
    blob.pic = PIC_LIFT;
    if (blocked_x(blob.x, blob.y) == 3)
        return;
    blob.mode = 0;
    blob.tick = 2;
}

/* A platform under BLOB, which moves it up a row when there is no room for one. */
static void platform(void)
{
    uint8_t up = blocked_y(blob.x, blob.y) & 8, i;
    uint8_t *c = cell + cell_at(blob.x, blob.y) + 64;
    step_t *s = steps;
    if ((blob.y + 1) & 7)
        c += 32;
    if (blob.y < 0x17) {
        blob.y = 15;
        i = 0;
    } else {
        for (i = 0; i < 2 && *c & 0x40; ++i)
            ++c;
        i = i == 2 && *c & 0x40;
    }
    if (!i) {
        if (up)
            return;
        blob.y = row_line(blob.y) + 8;
    }
    if ((*c & 0x7F) == 0x64)
        return;
    for (i = STEPS; s->row; ++s)
        if (!--i)
            return;
    s->col = (uint8_t)(blob.x + 4) >> 3;
    s->row = (uint8_t)(0xD6 - blob.y) >> 3;
    s->stage = 0;
    s->wait = (RND0 & 3) + 5;
    c = cell + ((uint16_t)s->row << 5) + s->col;
    c[0] &= 0xBF;
    c[1] &= 0xBF;
    spend(1, 2);
    voice.now = 8;
}

static uint8_t can_shoot(void)
{
    if (!blob.fire || !power[2] || (voice.left && voice.step == 0xF7))
        return 0;
    voice.now = 5;
    spend(2, 1);
    return 1;
}

static void shot_move(void)
{
    uint8_t i;
    if (!blob.shot_dir) {
        if (!can_shoot())
            return;
        blob.shot_dir = blob.side;
        shot.pic = blob.side & 1 ? PIC_BOLT_R : PIC_BOLT_L;
        shot.x = blob.x;
        shot.y = blob.y;
    }
    for (i = 3; i; --i) {
        if (blocked_x(shot.x, shot.y) & blob.shot_dir) {
            shot_off();
            return;
        }
        shot.x += blob.shot_dir == 1 ? 2 : -2;
        if (shot.x >= 0xF2) {
            shot_off();
            return;
        }
    }
}

/* The shot of the pad goes by whole cells, and comes back from one wall. */
static void pad_shot_move(void)
{
    uint8_t d, hits = 0;
    if (!blob.pad_shot) {
        if (!can_shoot())
            return;
        shot.x = blob.x & 0xF8;
        shot.y = row_line(blob.y);
        blob.pad_shot = blob.last_keys;
    }
    d = blob.pad_shot;
    if (d & 3 & blocked_x(shot.x, shot.y)) {
        hits = 1;
        d ^= 3;
        if (!(d & 12))
            d ^= RND0 & 1 ? 4 : 8;
    } else {
        if (d & 1) shot.x += 8;
        if (d & 2) shot.x -= 8;
    }
    if (d & 12 & blocked_y(shot.x, shot.y)) {
        ++hits;
        d ^= 12;
        if (!(d & 3))
            d ^= RND1 & 1 ? 2 : 1;
        if (hits == 2) {
            hits = 1;
            d &= RND0 & 32 ? 3 : 12;
        }
    } else {
        if (d & 4) shot.y -= 8;
        if (d & 8) shot.y += 8;
    }
    blob.pad_shot = d;
    if (blob.bounces + hits >= 2) {
        shot_off();
        return;
    }
    blob.bounces += hits;
    if (shot.x >= 0xF2 || shot.y < 15 || shot.y >= 0x91) {
        shot_off();
        return;
    }
    blob.shot_tick = (blob.shot_tick + 1) & 3;
    shot.pic = PIC_SHOT + blob.shot_tick * 48;
}

static void ride(void)
{
    uint8_t go;
    go = blob.keys & ~(blocked_y(blob.x, blob.y) | blocked_y(blob.x, blob.y - 8));
    if (go & KEY_UP) blob.y += 2;
    if (go & KEY_DOWN) blob.y -= 2;
    pad_follow();
    go = blob.keys & ~(blocked_x(blob.x, blob.y) | blocked_x(blob.x, blob.y - 8));
    if (go & KEY_RIGHT) blob.x += 2;
    if (go & KEY_LEFT) blob.x -= 2;
    if (++blob.tick >= 3) {
        blob.tick = 0;
        if (blob.keys & KEY_RIGHT && blob.turn) --blob.turn;
        if (blob.keys & KEY_LEFT && blob.turn < 4) ++blob.turn;
        blob.pic = o8(T_LOOKS + (blob.turn << 1)) | (uint16_t)o8(T_LOOKS + 1 + (blob.turn << 1)) << 8;
    }
    pad_shot_move();
    blob.keys &= ~KEY_UP;
}

static void leave(int8_t by)
{
    room += by;
    blob.y = row_line(blob.y);
    shot_off();
}

static uint8_t edges(void)
{
    uint8_t low = 14, high = 15;
    if (blob.mode == 2) {
        low = 0x16;
        high = 0x17;
        if (blob.y < low) { blob.y = 0x8F; leave(16); return 1; }
        if (blob.y >= 0x90) { blob.y = high; leave(-16); return 1; }
    }
    if (blob.x >= 0xF0 && blob.x < 0xF4 && blob.keys & KEY_RIGHT) { blob.x = 0; leave(1); return 1; }
    if ((uint8_t)(blob.x + 2) < 4 && blob.keys & KEY_LEFT) { blob.x = 0xF0; leave(-1); return 1; }
    if (blob.y < 14) { blob.y = 0x8F; leave(16); return 1; }
    if (blob.y >= 0x90) { blob.y = 15; leave(-16); return 1; }
    return 0;
}

static uint8_t near(uint8_t a, uint8_t b)
{
    return (uint8_t)(a < b ? b - a : a - b) < 15;
}

static void gift_take(uint8_t n)
{
    uint8_t which, i, least, at = 0;
    if (n == 0x17) {                    /* what BLOB needs most */
        if (!lives)
            n = 0x18;
        else {
            for (i = 0, least = 255; i < 3; ++i)
                if (power[i] <= least) {
                    least = power[i];
                    at = i;
                }
            n = 0x12 + (at << 1);
        }
    }
    n = (n - 0x11) << 1;
    which = o8(T_GIFTS + n);
    n = o8(T_GIFTS + 1 + n);
    noise(which);
    if (which)
        power[which - 1] += n;
    else
        lives += n;
    show_state();
}

/* BLOB comes down on a weak floor: it breaks, and falls away in stages. */
static void floor_break(object_t *o)
{
    uint8_t col = ((o->x >> 3) - 1) & 31, row = (((uint8_t)(191 - o->y) >> 3) + 2) & 31, k, i;
    uint8_t *c = cell + ((uint16_t)row << 5) + col;
    o->type = 5;
    memset(c, 0x47, 4);
    broken_col = col;
    broken_row = row;
    noise(16);
    for (k = 0; k < 2; ++k, col += 2, c += 2) {
        step_t *s = steps;
        for (i = STEPS; s->row; ++s)
            if (!--i)
                return;
        s->col = col;
        s->row = row;
        s->stage = 2;
        s->wait = 2;
        c[0] &= 0xBF;
        c[1] &= 0xBF;
    }
}

static void item_take(uint8_t i)
{
    item_t *t = item + object[i].type - 20;
    blob.take = 2;
    --things;
    held[0].id = t->id;
    held[0].colour = t->col >> 5;
    cells_put(t->col & 31, t->row & 31, 2, 2, 0x47);
    t->row = 1;
    --nobjects;
    for (; i < nobjects; ++i)
        object[i] = object[i + 1];
}

static uint8_t is_air(uint8_t col, uint8_t row)
{
    const uint8_t *c = cell + ((uint16_t)row << 5) + col;
    return c[0] & 0x40 && c[0] != 0x64 && c[1] & 0x40 && c[1] != 0x64 && c[33] & 0x40 && c[33] != 0x64
        && c[32] & 0x40 && c[32] != 0x64;
}

/* The held things move up by one place, and the last one falls out. */
static void held_shift(void)
{
    uint8_t i, col, row;
    item_t *t;
    if (held[5].colour && things >= 4)
        return;
    noise(12);
    for (i = 5; i; --i)
        held[i] = held[i - 1];
    held[0].id = held[0].colour = 0;
    for (i = 5; i; --i) {
        t = item_in(i);
        if (t)
            t->row = i == 5 ? 0x32 : i + 1;
    }
    show_state();
    if (!held[5].colour)
        return;
    ++things;
    col = blob.x >> 3;
    row = (uint8_t)(191 - blob.y) >> 3;
    if (col && is_air(col - 1, row))
        --col;
    else if (col < 0x1D && is_air(col + 2, row))
        col += 2;
    t = item_in(0x32);
    if (!t)
        return;
    t->col = (t->col & 0xE0) | col;
    t->row = (room >> 8 ? 128 : 0) | row;
    t->room = room;
    t->id = held[5].id;
    cells_put(col, row, 2, 2, held[5].colour | 0x40);
    object_add(col, row, 20 + (t - item));
}

static uint8_t objects_do(void)
{
    uint8_t i = 0, type, r;
    while (i < nobjects) {
        object_t *o = object + i++;
        type = o->type;
        if (type == 0 || (type >= 12 && type < 20 && type != 14)) {
            if (o->x != blob.x || o->y != blob.y)
                continue;
        } else if (!near(o->y, blob.y) || !near(o->x, blob.x))
            continue;
        switch (type) {
        case 0:
            if (!(blob.keys & 3))
                break;
            if (!panel_door())
                blob.x += blob.keys & KEY_RIGHT ? 48 : -48;
            blob.y = row_line(blob.y);
            return OUT_BACK;
        case 1:
            if (gift == 0x19) {
                if (!(blob.keys & KEY_UP))
                    break;
                panel_swap();
                blob.y = row_line(blob.y);
                return OUT_BACK;
            }
            cells_put(gift_col, gift_row, 2, 2, 0x47);
            o->type = 5;
            --things;
            bit_take(gift_there);
            r = gift;
            gift = 0;
            gift_take(r);
            break;
        case 6:
            dead = DEAD_SPIKE;
            return OUT_NONE;
        case 11:
            for (r = 1; r < 5 && held[r].id != 16; ++r)
                ;
            if (r < 5 && door_shown) {
                door_open |= 1 << door_id;
                door_clear();
                noise(8);
            }
            break;
        case 12:
            shot_off();
            blob.mode = blob.last_keys & KEY_UP ? 2 : 0;
            break;
        case 13:
            if (!(blob.keys & 3))
                break;
            if (panel_port())
                return OUT_PORT;
            blob.y = row_line(blob.y);
            return OUT_BACK;
        case 14:
            if (blob.fall == 16 && blob.y == o->y)
                floor_break(o);
            break;
        case 15:
            if (!(blob.keys & 3))
                break;
            room += blob.keys & KEY_RIGHT ? 1 : -1;
            noise(4);
            return OUT_PASSAGE;
        default:
            if (type >= 20 && blob.take == 1)
                item_take(--i);
        }
    }
    if (blob.take)
        held_shift();
    return OUT_NONE;
}

uint8_t blob_pass(void)
{
    uint8_t k = keys_read(), below;
    blob.fire = k >> 4 & 1;
    if (k & KEY_QUIT)
        return OUT_END;
    k &= 15;
    if ((k & 3) == 3)
        k &= 12;
    if ((k & 12) == 12)
        k &= 3;
    blob.keys = k;
    if (k)
        blob.last_keys = k;
    if (k & 3)
        blob.side = k & 3;
    if (blob.mode == 2)
        ride();
    else {
        if (blob.mode == 1)
            lift();
        else {
            if (k & 3)
                walk(!(k & 1));
            if (pad_y && blob.y == pad_y && blob.x == pad_x)
                blob.keys &= ~KEY_UP;
            else {
                below = blocked_y(blob.x, blob.y) & 4;
                if (!((blob.x - 8) & 31) && !(blob.y % 3) && cell[cell_at(blob.x, blob.y) + 33] == 0x64) {
                    blob.mode = 1;
                    lift();
                } else {
                    if (!below) {
                        if (!blob.fall)
                            voice.now = 6;
                        if (blob.fall < 16)
                            ++blob.fall;
                        blob.y -= o8(T_FALL - 1 + blob.fall);
                    } else if (blob.fall) {
                        voice.now = 7;
                        blob.fall = 0;
                    }
                    if (blob.keys != KEY_DOWN)
                        blob.laid = 0;
                    else if (!blob.laid && power[1]) {
                        blob.laid = 1;
                        platform();
                    }
                }
            }
        }
        shot_move();
    }
    if (edges())
        return OUT_EDGE;
    if (++blob.tired >= 0x78) {
        blob.tired = 0;
        spend(0, 4);
    }
    if (blob.keys == KEY_UP) {
        blob.take = !blob.took;
        blob.took = 1;
    } else
        blob.take = blob.took = 0;
    return objects_do();
}
