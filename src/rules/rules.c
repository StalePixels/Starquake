/* A game, from its start to its end, and one pass of it. */
#include <string.h>
#include "rules.h"
#include "../bank.h"

uint8_t way_out, dead, things, door_id;
uint8_t world_seed[2];
static uint8_t gift_room[64], unseen_room[64];      /* a bit for each room. bank.h says why they have pointers */
uint8_t *gift_there = gift_room, *unseen = unseen_room;
static uint8_t start_x, start_y, start_mode;
static uint8_t step_turn = 10, zap_turn;

void noise(uint8_t n)
{
    show_noise(n);
}

void score_add(void)
{
    uint8_t i, carry = 0, v;
    for (i = 6; i--; ) {
        v = digit[i] + carry + bonus[i];
        bonus[i] = 0;
        for (carry = 0; v >= 10; v -= 10)
            ++carry;
        digit[i] = v;
    }
}

void show_state(void)
{
    uint8_t i;
    score_add();
    for (i = 0; i < 3; ++i)
        if (power[i] > 127)
            power[i] = 127;
    show_panel();
}

void spend(uint8_t which, uint8_t n)
{
    power[which] = power[which] > n ? power[which] - n : 0;
}

/* The next tone of the sound that goes on during play. */
static void voice_start(uint8_t n)
{
    uint16_t a = T_VOICES + ((uint16_t)(uint8_t)(n - 1) << 2);
    uint8_t v = o8(a);
    voice.left = v & 63;
    voice.wait = voice.time = (v >> 6) + 1;
    voice.pitch = o8(a + 1);
    voice.step = o8(a + 2);
    voice.twist = o8(a + 3);
}

static void voice_pass(void)
{
    voice.tone = 0;
    if (voice.now) {
        voice_start(voice.now);
        voice.now = 0;
    }
    if (!voice.left) {
        if (!voice.next) {
            if (RND0 < 4)
                voice.next = (RND1 & 3) + 12;
            return;
        }
        voice_start(voice.next);
        voice.next = 0;
    }
    if (--voice.wait)
        return;
    voice.wait = voice.time;
    --voice.left;
    voice.pitch += voice.step;
    voice.tone = ((voice.pitch ^ voice.twist) >> 1 & 127) + 1;
    ++voice.twist;
}

static void steps_pass(void)
{
    step_t *s;
    uint8_t *c;
    if (++step_turn >= STEPS)
        step_turn = 0;
    s = steps + step_turn;
    if (!s->row)
        return;
    c = cell + ((uint16_t)s->row << 5) + s->col;
    if (--s->wait < 4) {
        if (++s->stage == 4)
            s->row = 0;
    }
    if (!s->stage)
        return;
    if (s->stage == 4) {
        c[0] |= 0x40;
        c[1] |= 0x40;
    } else {
        c[0] &= 0xBF;
        c[1] &= 0xBF;
    }
}

static void flick_pass(void)
{
    uint16_t at;
    if (++flick_at >= 48) {
        flick_at = 0;
        flick_colour ^= 7;
    }
    at = ((uint16_t)flick[(flick_at << 1) + 1] << 5) + flick[flick_at << 1];
    if ((uint8_t)at)
        cell[at] = cell[at + 1] = flick_colour;
}

static void zaps_pass(void)
{
    zap_t *z;
    if (++zap_turn >= 4)
        zap_turn = 0;
    z = zap + zap_turn;
    if (zap_turn >= nzaps)
        return;
    if (--z->wait == 0xFF) {
        z->wait = z->time;
        z->on ^= 1;
        cells_put(z->col, z->row, 2, 1, 0x47);
    } else if (z->on)
        cells_put(z->col, z->row, 2, 1, 0x44 + (RND0 & 3));
}

/* What the original does between two moves: the picture, and all that has its own time. */
void pass_end(void)
{
    voice_pass();
    steps_pass();
    random_next();
    flick_pass();
    zaps_pass();
    show_frame();
}

static void rnd_from(uint16_t v)
{
    rnd[0] = v;
    rnd[1] = v >> 8;
}

static void item_put(item_t *t, uint16_t from, uint8_t id)
{
    uint8_t v = o8(from);
    t->row = v & 128;                   /* row 0: BLOB has not been in this room */
    t->room = v << 1;
    t->id = id;
}

/* Which pieces the core needs, and where they and the other things are. */
static void world_make(void)
{
    uint8_t i, k, v, n;
    item_t *t = item;
    rnd_from(clock_now());
    world_seed[0] = rnd[0];
    world_seed[1] = rnd[1];
    for (i = 0; i < 2; ++i, ++t) {
        random_next();
        item_put(t, 0x5E50 + (i << 2) + (RND0 & 3), 15 + i);
    }
    memset(core, 0, 9);
    for (i = 5; i; --i) {
        do {
            random_next();
            v = modulo(RND0, 15) + 0x89;
            if (v >= 0x8F)
                v += 11;
            for (k = 0; k < 9 && core[k] != v; ++k)
                ;
        } while (k < 9);
        do {
            random_next();
            k = modulo(RND0, 9);
        } while (core[k]);
        core[k] = v;
    }
    for (k = 0; k < 9; ++k)
        if (!core[k])
            core[k] = 0x80 + k;
    for (i = 0; i < 2; ++i) {
        random_next();
        k = RND0 & 7;
        for (n = 0; n < 9; ++n, ++t) {
            if (++k == 9)
                k = 0;
            v = core[k];
            if (i && RND1 >= 0x96)
                v = (v & 7) + 0x1A;
            random_next();
            item_put(t, 0x5E2C + i * 18 + (n << 1) + (RND0 >= 0x7F), v & 127);
        }
    }
    for (; t < item + ITEMS; ++t) {
        t->row = 10;
        t->room = ROOM_CORE;
        t->id = 14;
    }
}

static void game_new(void)
{
    memset(held, 0, sizeof held);
    lives = 4;
    power[0] = power[2] = 255;
    power[1] = 0x32;
    missing = 9;
    guardians = 0;
    gift = 0;
    room = 8;
    world_make();
    memset(gift_there, 255, 64);
    memset(unseen, 255, 64);
    door_open = 0;
    memset(digit, 0, 6);
    memset(bonus, 0, 6);
    memset(being, 0, sizeof being);
    memset(&blob, 0, sizeof blob);
    beings_hide(5);
    blob.x = 0x88;
    blob.y = 0x3F;
    blob.pic = PIC_TURN + PIC_STEP;
    blob.side = 1;
    start_mode = 0;
    way_out = OUT_EDGE;
    won = 0;
    frames = 0;
}

/* The score at the end: the last three digits only look like points. */
void score_final(void)
{
    uint16_t r, seen = 0;
    uint8_t i;
    bonus[2] = 1;
    score_add();
    for (r = 0; r < 512; ++r)
        if (!(unseen[r >> 3] & 128 >> (r & 7)))
            ++seen;
    percent = (uint32_t)seen * 50 >> 8;
    memcpy(rnd, digit, 3);
    memset(rnd + 3, percent, 3);
    random_restart();
    for (i = 30; i; --i)
        random_next();
    for (i = 3; i < 5; ++i) {
        random_next();
        digit[i] = modulo(RND0, 10);
    }
    digit[5] = RND1 & 1 ? 5 : 0;
    score_add();
    show_panel();
}

static void beings_off(void)
{
    if (beings_n == 3)
        pad.period = pad.wait = 2;
    beings_hide(beings_n);
}

/* BLOB dies. Returns 0 when that was the last life. */
static uint8_t die(uint8_t how)
{
    uint8_t i;
    being_t *b;
    way_out = how >= 0x10 ? OUT_DEAD_ENTRY : OUT_EDGE;
    how &= 7;
    if (how == 2) {
        beings_off();
        shot_off();
        for (i = 45; i; --i) {
            blob.colour ^= 5;
            if (blob.mode == 2)
                pad.colour = blob.colour;
            show_scene(SCENE_DYING, i);
            pass_end();
            noise(15);
        }
    }
    beings_off();
    shot_off();
    if (blob.mode != 2) {
        shot.x = pad.x;
        shot.y = pad.y;
        shot.pic = pad.pic;
        shot.colour = pad.colour;
    }
    beings_n = 4;
    if (how != 1) {
        blob.pic = PIC_NONE;
        blob.x &= 0xF8;
    }
    if (!lives)
        score_final();
    noise(19);
    for (i = 0, b = being + 1; i < 4; ++i, ++b) {
        b->x = blob.x & 0xFE;
        b->y = blob.y | 1;
        b->pic = PIC_BURST;
        b->colour = 7;
        b->own = (b->own & 0xFF00) | o8(T_BURST + (i << 1));    /* the original means the direction */
        b->dx = b->dy = 2;
        b->wait = o8(T_BURST + 1 + (i << 1));
        b->state = 2;
        b->t = 20;
        b->turn = b->turn_wait = 8;
        b->kind = 0;
    }
    voice.now = 9;
    for (i = 80; i; --i) {
        pass_end();
        beings_pass();
    }
    beings_off();
    pass_end();
    show_wait(50);
    shot_off();
    if (!lives)
        return 0;
    --lives;
    power[0] = 255;
    power[1] |= 8;
    blob.pic = PIC_RIGHT;
    return 1;
}

static void find_door(uint8_t type)
{
    uint8_t i;
    for (i = 0; i < nobjects; ++i)
        if (object[i].type == type) {
            blob.x = object[i].x;
            blob.y = object[i].y;
            return;
        }
}

static void room_enter(void)
{
    blob.y = ((blob.y + 1) & 0xF8) - 1;
    blob.x &= 0xF8;
    show_state();
    room_build();
    if (bit_take(unseen)) {
        bonus[4] = 25;
        score_add();
        show_panel();
    }
    zap_turn = nzaps;
    rnd_from(clock_now());
    random_next();
    memset(steps, 0, sizeof steps);
    blob.fall = blob.laid = 0;
    blob.colour = 7;
}

void rules_boot(void)
{
    voice.now = o8(0xA41B);
    voice.next = o8(0xA41C);
    voice.left = o8(0xA41D);
    voice.pitch = o8(0xA41E);
    voice.step = o8(0xA41F);
    voice.twist = o8(0xA420);
    voice.wait = o8(0xA421);
    voice.time = o8(0xA422);
    beings_boot();
    rnd[0] = o8(0xDAC0); rnd[1] = o8(0xDAC1); rnd[2] = o8(0xDAC2);
    rnd[3] = o8(0xDAC3); rnd[4] = o8(0xDAC4); rnd[5] = o8(0xDAC5);
    random_restart();
}

#ifdef HOST
void (*rules_game_hook)(void);
#endif

void rules_game(void)
{
    uint8_t i, r;
    game_new();
#ifdef HOST
    rules_game_hook();
#endif
    for (;;) {
        room_enter();
        if (room == ROOM_CORE) {
            show_room();
            core_room();
            if (won)
                return;
            continue;
        }
        if (way_out == OUT_PORT)
            find_door(13);
        else if (way_out == OUT_PASSAGE)
            find_door(15);
        if (way_out == OUT_DEAD_ENTRY) {
            blob.x = start_x;
            blob.y = start_y;
            blob.mode = start_mode;
        }
        start_x = blob.x;
        start_y = blob.y;
        start_mode = blob.mode;
        if (way_out != OUT_BACK)
            beings_enter();
        show_room();
        for (;;) {
            pass_end();
            shot.colour = 7;
            dead = DEAD_NOT;
            r = blob_pass();
            if (r == OUT_END) {
                score_final();
                return;
            }
            if (dead == DEAD_NOT && r != OUT_NONE) {
                way_out = r;
                break;
            }
            if (dead == DEAD_NOT && !power[0])
                dead = DEAD_TIRED;
            for (i = 0; dead == DEAD_NOT && i < nzaps; ++i) {
                zap_t *z = zap + i;
                uint8_t x = z->col << 3, y = ((26 - z->row) << 3) - 2 - blob.y;
                if (z->on && (uint8_t)(x < blob.x ? blob.x - x : x - blob.x) < 14 && y < 0x17)
                    dead = DEAD_ZAP;
            }
            if (dead == DEAD_NOT) {
                r = beings_pass();
                if (r)
                    dead = r;
            }
            if (dead != DEAD_NOT) {
                if (!die(dead))
                    return;
                break;
            }
        }
    }
}
