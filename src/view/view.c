/* What the player sees during play: the room on Layer 2, and all that moves or can
 * be taken as hardware sprites. It reads the state and never changes it. */
#include <stdint.h>
#include <string.h>
#include <intrinsic.h>
#include "dma/dma.h"
#include "sprite/sprite.h"
#include "parts.h"
#include "bank.h"

/* ---- the patterns of the sprites ----
 * 128 of 4 bits a pixel fit in the hardware, and there are fewer, so all are there
 * from the start. A picture that is more than 16 wide has a second one. */
#define PICS_CAST    PIC_CAST_PAD
#define PICS_THINGS  PIC_THINGS_ATOM0
#define ALL_MOVING   PICS_MOVING_COUNT       /* the cast, the things, the bits */

BANK_ARRAY(uint8_t, pattern_of, 96);
BANK_ARRAY(uint8_t, wide_of, 96);           /* 0xFF: none */
BANK_ARRAY(uint8_t, square, 256);
static uint8_t patterns;

/* The square in 4 bits a pixel to the next pattern. */
static uint8_t pattern_put(void)
{
    uint8_t n, *p = square;

    IO_SPRITE_SLOT = patterns >> 1 | (patterns & 1) << 7;
    for (n = 128; n; --n, p += 2)
        IO_SPRITE_PATTERN = p[0] << 4 | p[1] & 15;
    return patterns++;
}

static void patterns_make(void)
{
    uint8_t n, x, y, any, half;
    const uint8_t *from;
    uint8_t *to;
    pic_t pic;

    patterns = 0;
    for (n = 0; n != ALL_MOVING; ++n) {
        pic_get(PICS_CAST + n, &pic);
        ZXN_WRITE_MMU2(pic.page);
        wide_of[n] = 0xFF;
        for (half = 0; half != 2; ++half) {
            memset(square, PIC_TRANSPARENT, 256);
            any = !half;
            from = SP_PTR(WIN_A + pic.off);
            for (y = 0; y != (uint8_t)pic.h; ++y)
                for (x = 0; x != (uint8_t)pic.w; ++x, ++from) {
                    if (pic.w == 8) {       /* cells: two across */
                        if (half)
                            continue;
                        to = square + ((uint16_t)((y & 7) + (y >> 4 << 3)) << 4) + x + (y & 8);
                    } else if (x >> 4 != half)
                        continue;
                    else
                        to = square + ((uint16_t)y << 4) + (x & 15);
                    *to = *from;
                    if (*from != PIC_TRANSPARENT)
                        any = 1;
                }
            if (!any)
                continue;
            if (half)
                wide_of[n] = pattern_put();
            else
                pattern_of[n] = pattern_put();
        }
    }
}

/* ---- the list of sprites ---- */

static uint8_t *to;
static uint8_t made, last_made;

static void sprite_add(uint8_t x, uint8_t y, uint8_t pattern, uint8_t group)
{
    uint16_t sx = x + 32;

    if (made == SPRITES_MAX)
        return;
    to[0] = (uint8_t)sx;
    to[1] = y + 32;
    to[2] = group << 4 | (uint8_t)(sx >> 8);
    to[3] = 0xC0 | pattern >> 1;
    to[4] = 0x80 | (pattern & 1) << 6;
    to += 5;
    ++made;
}

/* A picture by its number from the first of the cast, with its corner at x, y. */
static void picture_add(uint8_t x, uint8_t y, uint8_t n, uint8_t group)
{
    sprite_add(x, y, pattern_of[n], group);
    if (wide_of[n] != 0xFF && x < 240)
        sprite_add(x + 16, y, wide_of[n], group);
}

#define CAST(name)   (PIC_CAST_##name - PICS_CAST)

/* The picture of an address of the original. */
static uint8_t cast_of(uint16_t a)
{
    if (a >= PIC_BOLT_L)
        return CAST(BOLT_L);
    if (a >= PIC_BOLT_R)
        return CAST(BOLT_R);
    if (a >= PIC_RIGHT)
        return CAST(RIGHT0) + (a - PIC_RIGHT) / PIC_STEP;
    if (a == PIC_LIFT)
        return CAST(LIFT);
    if (a >= PIC_BIRTH)
        return CAST(BIRTH) + (a - PIC_BIRTH) / PIC_STEP;
    if (a >= PIC_SHOT)
        return CAST(SHOT0) + (uint8_t)(a - PIC_SHOT) / 48;
    return CAST(PAD);
}

static void being_add(uint8_t x, uint8_t y, uint16_t pic, uint8_t group)
{
    if (pic == PIC_NONE || !y)
        return;
    picture_add(x, 191 - y, cast_of(pic), group);
}

#define THING(n)     (PICS_THINGS - PICS_CAST + (n))
#define STEP(n)      (PIC_BITS_STEP0 - PICS_CAST + (n))
#define ZAP(n)       (PIC_BITS_ZAP5 - PICS_CAST + (n))

static uint8_t beat;

/* The things that BLOB carries, in the panel. */
static void held_add(void)
{
    uint8_t n;

    for (n = 1; n != 5; ++n)
        if (held[n].colour)
            picture_add(152 + (n << 4), 8, THING(held[n].id), held[n].colour);
}

static void sprites_begin(void)
{
    while (sprites_ready)               /* the interrupt has not sent the last ones */
        intrinsic_halt();
    to = SPRITE_LIST;
    made = 0;
}

static void sprites_end(void)
{
    uint8_t n = made;

    for (; n < last_made; ++n, to += 5) {   /* what the last picture had more */
        to[3] = 0x40;
        to[4] = 0;
    }
    last_made = made;
    sprite_n = n;
    sprites_ready = 1;
}

void *sprites_none(void)
{
    sprites_begin();
    sprites_end();
    return 0;
}

static void core_add(uint8_t x, uint8_t y)
{
    uint8_t n;

    for (n = 0; n != 9; ++n)
        picture_add(x + (n % 3 << 4), y + (n / 3 << 4), THING(core[n] & 127), core_colour[n]);
}

/* Only the core, at a place of its own: x, and y in the high byte. */
void *view_core(void *at)
{
    sprites_begin();
    core_add((uint8_t)(uint16_t)at, (uint8_t)((uint16_t)at >> 8));
    sprites_end();
    return 0;
}

/* The first sprite is on top. */
static void sprites_make(void)
{
    uint8_t n, k;
    const being_t *b;
    const item_t *t;
    const step_t *s;
    const zap_t *z;

    sprites_begin();
    ++beat;
    held_add();
    being_add(blob.x, blob.y, blob.pic, blob.colour == 7 ? 8 : blob.colour);
    if (shot.pic == PIC_PAD)
        being_add(shot.x, shot.y, PIC_PAD, 9);
    else
        being_add(shot.x, shot.y, shot.pic, 10);
    for (n = 4, b = being + 1; n; --n, ++b)
        being_add(b->x, b->y, b->pic, b->pic == PIC_PAD ? (b->colour == 7 ? 9 : b->colour) : b->colour);
    if (room == ROOM_CORE)
        core_add(104, 96);
    else {
        if (gift)
            picture_add(gift_col << 3, gift_row << 3, THING(gift), gift_colour & 7);
        for (n = ITEMS, t = item; n; --n, ++t)
            if ((t->row & 127) >= 6 && t->room == (uint8_t)room && t->row >> 7 == (uint8_t)(room >> 8) && (t->row & 127) < 24)
                picture_add((t->col & 31) << 3, (t->row & 127) << 3, THING(t->id), t->col >> 5);
    }
    for (n = nzaps, z = zap; n; --n, ++z)
        if (z->on) {
            picture_add(z->col << 3, z->row << 3, ZAP(1 + (beat >> 1 & 1)), 11);
            picture_add(z->col << 3, z->row << 3, ZAP(0), 11);
        }
    /* A platform is made of four parts, and loses them one by one. */
    for (n = STEPS, s = steps; n; --n, ++s)
        if (s->row)
            for (k = s->stage; k < 4; ++k)
                picture_add(s->col << 3, s->row << 3, STEP(k), 12);
    sprites_end();
}

/* ---- the room ---- */

static uint8_t door_seen;
static uint8_t zone_shown = 255;

/* Clouds and stars are only in the open. The rest goes by the place on the planet. */
static uint8_t zone_of(void)
{
    uint8_t n, row = (uint8_t)(room >> 4);
    const tile_t *t = tile;

    for (n = TILES; n; --n, ++t)
        if (t->id >= 0x32 && t->id <= 0x36 && row < 17)
            return 0;
    if (row < 17)
        return 1;
    if ((room & 15) >= 11 && row >= 27)
        return 4;
    return row >= 28 ? 3 : 2;
}

LOW(LOW_ZONES) uint8_t zones[320];          /* 5 of 32 colours */

void *view_zone(void)
{
    uint8_t n = 64;
    const uint8_t *p = zones + (uint16_t)zone * 64;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0x80);
    for (; n; --n)
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
    zone_shown = zone;
    return 0;
}

void *view_room(void)
{
    uint8_t n;
    const tile_t *t = tile;

    zone = zone_of();
    if (!screen_is_hidden()) {          /* else the new panel is there */
        screen_hidden();
        screen_copy(0, 48);
    }
    for (n = 48; n != 192; n += 16)
        back_put(0, n >> 3, 32, 2);
    for (n = TILES; n; --n, ++t)
        tile_draw(t->id, t->col, t->row, t->colour, t->ink);
    door_seen = door_shown;
    if (door_row && !door_shown)
        back_put((door_col & 0xFC) | 1, door_row, 1, 3);
    broken_row = 0;
    sprites_make();
    intrinsic_halt();
    if (zone != zone_shown)
        view_zone();
    screen_show();
    return 0;
}

/* The arrow of a lift: its dark pixels, two cells, get the light or lose it. */
static void arrow_light(void)
{
    uint8_t col = flick[flick_at << 1], row = flick[(flick_at << 1) + 1], x, y, to_c, from_c;
    uint8_t *p;

    if (!row)
        return;
    from_c = flick_colour & 7 ? 0 : 0x7F;
    to_c = from_c ^ 0x7F;
    ZXN_WRITE_MMU3(screen_page + (row >> 2));
    p = SP_PTR(WIN_B | (uint16_t)(row & 3) << 11 | (uint16_t)col << 3);
    for (y = 8; y; --y, p += 240)
        for (x = 16; x; --x, ++p)
            if (*p == from_c)
                *p = to_c;
}

void *view_frame(void)
{
    arrow_light();
    if (door_seen && !door_shown) {
        door_seen = 0;
        back_put((door_col & 0xFC) | 1, door_row, 1, 3);
    }
    if (broken_row) {
        back_put(broken_col, broken_row, 4, 1);
        broken_row = 0;
    }
    view_panel();                       /* only what is different */
    sprites_make();
    return 0;
}

void *view_sprites(void)
{
    sprites_make();
    return 0;
}

/* ---- the places where the game stops ---- */

#define T_TEXT(a)  ((uint16_t)(a))
BANK_ARRAY(uint8_t, digit_colour, 3);
static uint8_t scene_beat;

static void place_clear(void)
{
    uint8_t n;

    for (n = 6; n != 24; n += 2)
        back_put(0, n, 32, 2);
}

/* A text on its own ground, from the original, in one colour. */
static void scene_text(uint16_t at, uint8_t row, uint8_t colour)
{
    back_put(0, row, 32, 1);
    text_draw(at, colour);
}

static void lock_show(uint8_t with_pyramid)
{
    uint8_t n;

    sprites_begin();
    held_add();
    for (n = 0; n != panel.count; ++n)
        picture_add((panel.col + (n << 2)) << 3, panel.row << 3, THING(panel.want[n]), digit_colour[n]);
    if (with_pyramid)
        picture_add(176, 64, THING(25), tint);
    sprites_end();
}

static void offers_show(uint8_t only)
{
    uint8_t n;

    sprites_begin();
    held_add();
    picture_add(176, 64, THING(25), 6);
    picture_add(136, 96, THING(panel.offer[4]), 7);
    for (n = 0; n != 5; ++n)
        picture_add(n * 48 + 32, 128, THING(panel.offer[n]), n == only ? tint : 2 + (n + scene_beat) % 6);
    sprites_end();
}

static uint8_t in_lock;                 /* 1 a door, 2 a pyramid */

void *view_scene(void *what)
{
    uint8_t n = (uint8_t)((uint16_t)what >> 8), k;

    ++scene_beat;
    switch ((uint8_t)(uint16_t)what) {
    case SCENE_DOOR:
        in_lock = 1;
        place_clear();
        panel.count = 0;
        lock_show(0);
        text_draw(T_TEXT(0xCBF3), tint);
        tile_draw(0x25, 12, 10, 7, tint);
        tile_draw(0x26, 16, 10, 7, tint);
        break;
    case SCENE_SWAP:
        in_lock = 2;
        place_clear();
        panel.count = 0;
        lock_show(1);
        text_draw(T_TEXT(0xCE04), 6);
        text_draw(T_TEXT(0xCD02), tint);
        break;
    case SCENE_DOOR_TRY:
        for (k = 0; k != panel.count; ++k)
            if (!panel.got[k])
                digit_colour[k] = 3;
        if (n != 0xFF && !panel.got[n])
            digit_colour[n] = tint;
        lock_show(in_lock == 2);
        break;
    case SCENE_DOOR_HIT:
        digit_colour[n] = scene_beat & 1 ? tint : 7;
        lock_show(in_lock == 2);
        break;
    case SCENE_DOOR_END:
        scene_text(n ? T_TEXT(0xD744) : T_TEXT(0xD76A), 21, scene_beat >> 2 & 1 ? 7 : n ? 4 : 2);
        break;
    case SCENE_SWAP_PICK:
        if (n == 0xFF) {
            place_clear();
            text_draw(T_TEXT(0xCE04), 6);
            text_draw(T_TEXT(0xCD77), 7);
            text_draw(T_TEXT(0xCD90), 5);
            for (k = 0; k != 5; ++k) {
                char_draw('1' + k, k * 6 + 2, 15, 7);
                char_draw('.', k * 6 + 3, 15, 7);
            }
        }
        offers_show(n);
        break;
    case SCENE_PORT:
        place_clear();
        sprites_begin();
        held_add();
        sprites_end();
        text_draw(T_TEXT(0xCEE0), 5);
        for (k = 0; k != 5; ++k)
            char_draw(panel.name[k], 13 + k, 12, 7);
        text_draw(T_TEXT(0xCF49), 6);
        text_draw(T_TEXT(0xCF76), 3);
        tile_draw(0x24, 23, 9, 7, 5);
        break;
    case SCENE_PORT_KEY:
        k = 12 + (n << 1);
        back_put(k, 19, 1, 1);
        char_draw(panel.name[n], k, 19, 7);
        break;
    case SCENE_PORT_GO:
        scene_text(T_TEXT(0xCFDB), 21, scene_beat & 2 ? 7 : 4);
        break;
    case SCENE_PORT_BAD:
        scene_text(T_TEXT(0xD010), 21, scene_beat >> 2 & 1 ? 7 : 2);
        break;
    case SCENE_CORE:
        if (n == 15)
            for (k = 0; k != 9; ++k)
                core_colour[k] = core[k] & 128 ? 2 : 7;
        else
            core_colour[n & 15] = n >> 4;
        sprites_make();
        break;
    case SCENE_CORE_FIT:
        core_colour[n] = scene_beat & 1 ? 7 : 2;
        sprites_make();
        break;
    case SCENE_CORE_FLASH:
        ZXN_NEXTREGA(0x70, n > 1 ? n & 7 : 0);
        break;
    case SCENE_DYING:                   /* the sign of the energy, an even number of times */
        if (n != 1) {
            uint8_t *p, x;

            ZXN_WRITE_MMU3(screen_page);
            p = SP_PTR(WIN_B | 8 << 8 | 14 * 8);
            for (k = 8; k; --k, p += 240)
                for (x = 16; x; --x, ++p)
                    if (*p & 0xF0)
                        *p ^= 0x50;
        }
        break;
    }
    return 0;
}

/* ---- the panel ---- */

BANK_ARRAY(uint8_t, shown, 12);         /* score, lives, powers */

static void panel_new(void)
{
    uint8_t n, col = 1;

    box_fill(0, 0, 0, 48, 0);
    /* The frame and the parts: 0xD3DF and 0xA442 of the original. */
    tile_draw(0x91, col, 0, 7, 7);
    for (n = 5, col = 4; n; --n) {
        tile_draw(0x93, col, 0, 7, 7);
        tile_draw(0x93, col, 5, 7, 7);
        col += n == 4 || n == 3 ? 5 : 4;
    }
    tile_draw(0x92, col + 2, 0, 7, 7);
    for (n = 0; n != 4; ++n)
        tile_draw(0x94 + n, (n << 3) + 2, 0, 7, 7);
}

static void number_at(uint8_t c, uint8_t col, uint8_t row, uint8_t colour)
{
    box_fill(col << 3, row << 3, 8, 8, 0);
    char_draw('0' + c, col, row, colour);
}

static void bar_draw(uint8_t y, uint8_t v, uint8_t index)
{
    uint8_t n;

    for (n = 6; n; --n, ++y) {
        if (v)
            box_fill(128, y, v, 1, index + n);
        if (v != 32)
            box_fill(128 + v, y, 32 - v, 1, 0);
    }
}

static const uint8_t bar_room[3] = { 0x46, 0x76, 0x66 };
BANK_TABLE(uint8_t, bar);

void *view_panel(void)
{
    uint8_t n, v, k;

    for (n = 0; n != 6; ++n)
        if (shown[n] != digit[n]) {
            shown[n] = digit[n];
            number_at(digit[n], 3 + n, 2, 7);
        }
    if (shown[6] != lives) {
        shown[6] = lives;
        for (n = lives, k = 0; n >= 10; n -= 10)
            ++k;
        number_at(k, 11, 3, 6);
        number_at(n, 12, 3, 6);
    }
    for (n = 0; n != 3; ++n) {
        v = power[n] > 127 ? 32 : (power[n] + 1) >> 2;
        if (!v && power[n])
            v = 1;
        if (shown[7 + n] != v) {
            shown[7 + n] = v;
            bar_draw((n << 3) + 9, v, !n && v < 9 ? 0x26 : bar[n]);     /* red: not much energy */
        }
    }
    return 0;
}

/* The panel again from nothing. */
void *view_panel_all(void)
{
    screen_hidden();
    memset(shown, 255, 12);
    panel_new();
    return 0;
}

void *view_start(void)
{
    patterns_make();
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_clip_set(0, 255, 0, 191);
    sp_spr_layers_set(0x41);            /* sprites on Layer 2, the first on top */
    memset(shown, 255, 12);
    return 0;
}
