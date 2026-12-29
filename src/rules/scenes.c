/* The places where the game stops for something else: the doors, the pyramids,
 * the teleports and the core. */
#include <string.h>
#include "rules.h"



/* A new colour for the next text, never the last one. */
static void tint_next(void)
{
    uint8_t v;
    random_next();
    v = modulo(RND1 & 63, 6) + 2;
    tint = v == tint ? v ^ 1 : v;
}

/* The lock turns its numbers, and the cards that BLOB carries open it one by
 * one. A blank card opens any number and stays free. 0: it is open. */
static uint8_t lock(uint8_t n, uint8_t col, uint8_t row)
{
    uint8_t i, k, used = 0, bit, ok = 0;
    panel.count = n;
    panel.col = col;
    panel.row = row;
    panel.want[0] = row ^ world_seed[1] ^ room;
    panel.want[1] = panel.want[0] ^ world_seed[0] ^ col;
    panel.want[2] = panel.want[1] ^ world_seed[1] ^ row;
    memset(panel.got, 0, 3);
    for (i = 0; i < 3; ++i)
        panel.want[i] = modulo(panel.want[i] & 63, 5) + 9;
    show_wait(15);
    for (i = 0; i < n; ++i) {
        show_scene(SCENE_DOOR_TRY, 0xFF);
        for (k = 25; k; --k) {
            tint_next();
            show_scene(SCENE_DOOR_TRY, modulo(RND0 & 31, n));
            noise(12 + (RND1 & 3));
        }
        for (k = 1, bit = 8; bit; bit >>= 1, ++k)
            if (!(used & bit) && (held[k].id == 15 || held[k].id == panel.want[i]))
                break;
        if (!bit)
            for (k = 1, bit = 8; bit; bit >>= 1, ++k)
                if (!(used & bit) && held[k].id == 14)
                    break;
        if (!bit)
            continue;
        if (held[k].id != 15)
            used |= bit;
        tint_next();
        panel.got[i] = k;
        ++ok;
        for (k = 10; k; --k) {
            show_scene(SCENE_DOOR_HIT, i);
            noise(3);
        }
    }
    show_wait(20);
    ok = ok == n;
    for (i = ok ? 35 : 40; i; --i) {
        show_scene(SCENE_DOOR_END, ok);
        noise(15);
    }
    return !ok;
}

uint8_t panel_door(void)
{
    uint8_t bad;
    tint_next();
    show_scene(SCENE_DOOR, 0);
    noise(8);
    bad = lock(3, 11, 17);
    if (!bad)
        noise(10);
    return bad;
}

/* A pyramid gives a piece that the core needs for a thing that BLOB carries. */
uint8_t panel_swap(void)
{
    uint8_t i, k, v;
    tint_next();
    tint_next();
    show_scene(SCENE_SWAP, 0);
    noise(11);
    if (lock(2, 13, 15))
        return 1;
    tint_next();
    tint_next();
    for (k = 1; k < 5; ++k) {
        v = held[k].id;
        if (v && (v < 9 || v >= 26))
            break;
    }
    if (k == 5)
        for (k = 4; k > 1 && !held[k].id; --k)
            ;
    panel.offer[4] = held[k].id;
    for (i = 4; i--; ) {
        do {
            random_next();
            v = core[modulo(RND0, 9)];
        } while (v < 128);
        panel.offer[i] = v & 63;
    }
    tint_next();
    show_scene(SCENE_SWAP_PICK, 0xFF);
    for (i = 0; i < 5; ++i)
        tint_next();
    v = key_typed('1', '5') - '1';
    for (i = 35; i; --i) {
        noise(16);
        tint_next();
        show_scene(SCENE_SWAP_PICK, v);
    }
    held[k].id = panel.offer[v];
    show_state();
    bit_take(gift_there);
    return 0;
}

/* A teleport asks for the name of another one. */
uint8_t panel_port(void)
{
    uint8_t i, k;
    uint16_t a;
    for (i = 0, a = T_PORTS; i < 15; ++i, a += 7)
        if (o8(a + 5) == (uint8_t)room && o8(a + 6) == room >> 8)
            break;
    for (k = 0; k < 5; ++k)
        panel.name[k] = o8(a + k);
    for (i = 0; i < 5; ++i)
        tint_next();
    show_scene(SCENE_PORT, 0);
    noise(7);
    for (i = 0; i < 5; ++i) {
        panel.name[i] = key_typed(10, 127);
        show_scene(SCENE_PORT_KEY, i);
        noise(17);
    }
    for (i = 0, a = T_PORTS; i < 15; ++i, a += 7) {
        for (k = 0; k < 5 && panel.name[k] == o8(a + k); ++k)
            ;
        if (k == 5)
            break;
    }
    tint_next();
    if (i < 15) {
        room = o8(a + 5) | (uint16_t)o8(a + 6) << 8;
        for (i = 20; i; --i) {
            show_scene(SCENE_PORT_GO, i);
            noise(16);
        }
        noise(9);
        return 1;
    }
    for (i = 40; i; --i) {
        show_scene(SCENE_PORT_BAD, i);
        noise(15);
    }
    return 0;
}

/* A piece of the core that is missing blinks in another colour. */
static void core_blink(void)
{
    uint8_t k;
    random_next();
    k = modulo(RND0 & 63, 9);
    if (core[k] & 128)
        show_scene(SCENE_CORE, k | (uint8_t)(modulo(RND1 & 63, 5) + 2) << 4);
}

static void core_show(void)
{
    uint8_t i;
    show_scene(SCENE_CORE, 15);
    cells_put(13, 12, 6, 6, 7);
    for (i = 13; i; --i)
        core_blink();
}

static void held_drop(uint8_t k)
{
    item_t *t;
    held[k].id = held[k].colour = 0;
    t = item_in(k + 1);
    if (t) {
        t->row = 10;
        t->room = ROOM_CORE;
    }
}

void core_room(void)
{
    uint8_t i, k, n, twice;
    beings_hide(5);
    blob.x = blob.y = 0;
    blob.pic = PIC_NONE;
    core_show();
    for (twice = 0; twice < 2; ++twice)
        for (k = 1; k < 5; ++k) {
            if (!held[k].colour)
                continue;
            /* When a piece is in, k holds piece 0, and it fits too: a fault of the original. */
            for (i = 0; i < 9; ++i) {
                if (core[i] != (held[k].id | 128))
                    continue;
                bonus[1] = 1;
                score_add();
                show_panel();
                for (n = 25; n; --n) {
                    show_scene(SCENE_CORE_FIT, i);
                    noise(3);
                }
                core_show();
                core[i] = i;            /* whatever it was, it is this part now */
                core_show();
                --missing;
                held_drop(k);
                show_state();
                if (missing & 1)
                    continue;
                ++guardians;
                for (n = 80; n; --n) {
                    show_scene(SCENE_CORE_FLASH, n);
                    noise(17);
                }
                if (guardians == 5) {
                    score_final();
                    won = 1;
                    return;
                }
            }
        }
    beings_enter();
    for (i = 200; i; --i) {
        pass_end();
        k = beings_pass();
        core_blink();
        core_blink();
        noise(20 + (RND0 & 1));
    }
    blob.x = 0xF0;
    blob.y = 0x27;
    blob.pic = PIC_LEFT;
    --room;
    way_out = OUT_EDGE;
}
