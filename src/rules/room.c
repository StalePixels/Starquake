/* A room: what it has, and where it is solid. */
#include <string.h>
#include "rules.h"
#include "../bank.h"

BANK_ARRAY(uint8_t, place_col, 24);     /* where the room can have things */
BANK_ARRAY(uint8_t, place_row, 24);
static uint8_t place_n, place_used;

uint8_t modulo(uint8_t v, uint8_t n)
{
    while (v >= n)
        v -= n;
    return v;
}

/* The same, but it takes n away once before it compares. */
static uint8_t modulo_first(uint8_t v, uint8_t n)
{
    return modulo(v - n, n);
}

static uint8_t *bit_find(uint8_t *bits, uint8_t *mask)
{
    static const uint8_t bit[8] = { 128, 64, 32, 16, 8, 4, 2, 1 };
    *mask = bit[room & 7];
    return bits + (room >> 3);
}

uint8_t bit_get(uint8_t *bits)
{
    uint8_t mask;
    bits = bit_find(bits, &mask);
    return *bits & mask;
}

uint8_t bit_take(uint8_t *bits)
{
    uint8_t mask, was;
    bits = bit_find(bits, &mask);
    was = *bits & mask;
    *bits &= ~mask;
    return was;
}

void object_add(uint8_t col, uint8_t row, uint8_t type)
{
    object_t *o;
    if (nobjects >= OBJECTS)
        return;
    o = object + nobjects++;
    o->x = col << 3;
    o->y = ((24 - row) << 3) - 1;
    o->type = type;
    if (type == 12) {
        pad_x = o->x;
        pad_y = o->y;
    }
}

uint16_t cell_at(uint8_t x, uint8_t y)
{
    return (uint16_t)((uint8_t)(191 - y) & 0xF8) << 2 | x >> 3;
}

void cells_put(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t v)
{
    uint8_t *p = cell + ((uint16_t)row << 5) + col, i;
    for (; h; --h, p += 32)
        for (i = 0; i < w; ++i)
            if (p + i < cell + 768)
                p[i] = v;
}

#define SOLID(n) (cell[at + (n)] < 0x40)

/* Bit 1: solid on the left. Bit 0: on the right. Only on a column of cells. */
uint8_t blocked_x(uint8_t x, uint8_t y)
{
    uint16_t at;
    uint8_t r = 0, rows = (y + 1) & 7 ? 3 : 2;
    if (x & 7)
        return 0;
    at = cell_at(x, y);
    if (SOLID(-1) || SOLID(31) || (rows == 3 && SOLID(63)))
        r = 2;
    if (SOLID(2) || SOLID(34) || (rows == 3 && SOLID(66)))
        r |= 1;
    return r;
}

/* Bit 3: solid above. Bit 2: below. Only on a row of cells. */
uint8_t blocked_y(uint8_t x, uint8_t y)
{
    uint16_t at;
    uint8_t r = 0, wide = x & 7;
    if ((y + 1) & 7)
        return 0;
    at = cell_at(x, y);
    if (SOLID(-32) || SOLID(-31) || (wide && SOLID(-30)))
        r = 8;
    if (SOLID(64) || SOLID(65) || (wide && SOLID(66)))
        r |= 4;
    return r;
}

/* The attributes of a tile, for each cell that it has. */
static void tile_cells(tile_t *t)
{
    uint16_t p, a;
    uint8_t bits, r, c, v, *to;
    p = T_TILES + ((uint16_t)t->id << 1);
    p = o8(p) | (uint16_t)o8(p + 1) << 8;
    a = p;
    for (r = 0; r < 6; ++r, ++p) {
        to = cell + ((uint16_t)(t->row + r) << 5) + t->col;
        for (bits = o8(p), c = 0; bits; bits <<= 1, ++c) {
            if (!(bits & 0x80))
                continue;
            v = o8(--a);
            if ((v & 0x3F) == 0x36)
                v = (v & 0xC0) | t->colour;
            else if (!(v & 0x3F))
                v = (v & 0xF8) | t->ink;
            if (to + c < cell + 768)
                to[c] = v;
        }
    }
}


static void tile_kind(uint8_t id, uint8_t col, uint8_t row, uint8_t *colour)
{
    uint8_t kind = o8(T_KINDS + id), high = kind & 0xF0, i;
    zap_t *z;
    if (!kind)
        return;
    if (high && high < 0x50) {
        *colour = room_colour[(high >> 4) - 1];
        return;
    }
    col += kind & 3;
    row += kind >> 2 & 3;
    switch (high) {
    case 0x50:
        /* An arrow in a lift. The light goes from arrow to arrow in this order. */
        i = col - 1;
        i += (uint8_t)(i >> 1 | i << 7);
        i += (uint8_t)(23 - row) / 3;
        if (i < 48) {
            flick[i << 1] = col;
            flick[(i << 1) + 1] = row;
        }
        return;
    case 0x70:
        if (nzaps == ZAPS)
            return;
        z = zap + nzaps++;
        z->col = col;
        z->row = row;
        z->wait = z->time = (RND0 & 12) + 8;
        z->on = 0;
        return;
    case 0x80:
        if (npipes < 8) {
            pipe_col[npipes] = col;
            pipe_row[npipes++] = row;
        }
        return;
    case 0x90:
        if (place_n < 24) {
            place_col[place_n] = col;
            place_row[place_n++] = row;
        }
        return;
    case 0xB0:
        door_col = col;
        door_row = row;
        for (door_id = 0; door_id < DOORS - 1; ++door_id)
            if (o8(T_DOORS + (door_id << 1)) == (uint8_t)room && o8(T_DOORS + 1 + (door_id << 1)) >> 7 == room >> 8)
                break;
    }
    object_add(col, row, high >> 4);
}

/* The four colours of a room: two of 2, 3, 5 and 6, and so on, all different. */
static void room_colours(void)
{
    uint8_t n = 4, c, i;
    memset(room_colour, 0, 4);
    while (n) {
        random_next();
        if (n == 1)
            c = modulo(RND1 & 63, 5);
        else
            c = RND0 & 3;
        if (c >= 2)
            ++c;
        c += 2;
        for (i = 0; i < 4 && room_colour[i] != c; ++i)
            ;
        if (i < 4)
            continue;
        room_colour[4 - n] = c;
        --n;
    }
}

static void room_tiles(void)
{
    static uint8_t colour;              /* it stays from tile to tile, and from room to room */
    uint16_t at = T_ROOMS + room * 12, b;
    uint8_t row, col, k, r;
    tile_t *t = tile;
    for (row = 6; row < 24; row += 6)
        for (col = 0; col < 32; col += 8) {
            b = T_BLOCKS + ((uint16_t)o8(at++) << 2);
            for (k = 0; k < 4; ++k, ++t) {
                t->id = o8(b++);
                t->col = k & 1 ? col : col + 4;
                t->row = k & 2 ? row : row + 3;
                tile_kind(t->id, t->col, t->row, &colour);
                random_next();
                t->colour = colour;
                r = RND0 & 7;
                t->ink = r < 2 ? (t->row & 7) | 2 : r;
                tile_cells(t);
            }
        }
}

/* A thing that waits for this room gets its place. */
static void room_first(void)
{
    uint8_t i;
    item_t *t;
    place_used = modulo_first((world_seed[1] ^ RND1) & 127, place_n);
    for (i = 0, t = item; i < ITEMS; ++i, ++t)
        if (!(t->row & 127) && t->row >> 7 == room >> 8 && t->room == (uint8_t)room) {
            t->col = (uint8_t)(modulo_first((world_seed[0] ^ rnd[2]) & 63, 6) + 2) << 5 | place_col[place_used];
            t->row |= place_row[place_used];
            return;
        }
}

/* Something that gives energy, platforms, laser or a life, in two of three rooms. */
static void room_gift(void)
{
    uint8_t i, k;
    if (!bit_get(gift_there))
        return;
    for (i = 0; i < 20; ++i)
        random_next();
    if (RND0 < 0x55)
        return;
    do {
        random_next();
        if (place_n == 1)
            return;
        i = modulo_first(RND0 & 127, place_n);
    } while (i == place_used);
    gift_col = place_col[i];
    gift_row = place_row[i];
    do {
        random_next();
        k = modulo_first(RND0, 9);
    } while (k == 8 && RND1 >= 0x7F);
    gift = k + 0x11;
    random_next();
    gift_colour = (modulo_first(RND1 & 63, 6) + 2) | 0x40;
    cells_put(gift_col, gift_row, 2, 2, gift_colour);
    object_add(gift_col, gift_row, 1);
    ++things;
}

static void room_items(void)
{
    uint8_t i, row;
    item_t *t;
    for (i = 0, t = item; i < ITEMS; ++i, ++t) {
        row = t->row & 127;
        if (t->row >> 7 != room >> 8 || t->room != (uint8_t)room || row < 6)
            continue;
        cells_put(t->col & 31, row, 2, 2, t->col >> 5 | 0x40);
        object_add(t->col & 31, row, 20 + i);
        ++things;
    }
}

void door_clear(void)
{
    door_shown = 0;
    cells_put((door_col & 0xFC) | 1, door_row, 1, 3, 0x47);
}

void room_build(void)
{
    uint16_t at = T_ROOMS + room * 12;
    memset(cell, 0x47, 768);
    memset(cell + 768, 0x40, 64);
    memset(flick, 0, sizeof flick);
    flick_at = 0;
    flick_colour = 0x67;
    nzaps = npipes = place_n = nobjects = things = 0;
    pad_x = pad_y = gift = 0;
    door_shown = 0;
    door_col = door_row = 0;
    RND0 = at;
    RND1 = at >> 8;
    rnd[2] = o8(at);
    rnd[3] = rnd[2] ^ 0x5F;
    rnd[4] = at;
    rnd[5] = at >> 8;
    random_restart();
    random_next();
    room_colours();
    room_tiles();
    if (room == ROOM_CORE)
        return;
    room_first();
    rnd[2] = world_seed[0];
    rnd[3] = world_seed[1];
    gift_col = gift_row = 0;
    room_gift();
    room_items();
    if (door_row) {
        door_shown = 1;
        if (door_open & 1 << door_id)
            door_clear();
    }
}

/* The item with this row, which says where it is when it is not in a room. */
item_t *item_in(uint8_t row)
{
    uint8_t i;
    item_t *t;
    for (i = 0, t = item; i < ITEMS; ++i, ++t)
        if ((t->row & 127) == row)
            return t;
    return 0;
}
