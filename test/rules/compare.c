/* Runs the rules and the original side by side, and compares their state at
 * every pass, every sound and every new room.
 *   compare ROM TAP SEED PASSES ROOM [cover FILE]
 * ROOM -1 starts as the game does. Else BLOB starts in ROOM, with things that
 * open its doors. The original's sounds are cut short, so it takes no time. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "../../src/game.h"
#include "../../src/rules/rules.h"

static uint8_t mem0[65536], cover[65536], keys, typed, last_typed;
static long passes, max_passes; static int start_room; static unsigned seed; static uint32_t lfsr;
static int rooms_seen, deaths; static uint8_t seen[512];
static const char *last = "start";
static int god;

static unsigned chance(unsigned n) { lfsr ^= lfsr << 13; lfsr ^= lfsr >> 17; lfsr ^= lfsr << 5; return lfsr % n; }
uint8_t o8(uint16_t a) { return mem0[a]; }

static uint8_t in(uint16_t p)
{
    uint8_t v = 0xFF;
    if (p & 1) return v;
    if (!(p & 0x8000) && keys & 16) v &= ~4;
    if (!(p & 0x2000)) { if (keys & 2) v &= ~2; if (keys & 1) v &= ~1; }
    if (!(p & 0x0400) && keys & 8) v &= ~1;
    if (!(p & 0x0200) && keys & 4) v &= ~1;
    return v;
}
static uint16_t w(uint16_t a) { return z.m[a] | z.m[a + 1] << 8; }
static void back(void) { z.pc = w(z.sp); z.sp += 2; }

static void end(int bad)
{
    printf("%s: seed %u room %d: %ld passes, %d rooms, %d deaths, last %s\n", bad ? "DIFFERENT" : "the same", seed, start_room, passes, rooms_seen, deaths, last);
    if (getenv("COVER")) { FILE *f = fopen(getenv("COVER"), "r+b"); if (!f) f = fopen(getenv("COVER"), "w+b"); static uint8_t old[65536]; size_t n = fread(old, 1, 65536, f); (void)n;
        for (int i = 0; i < 65536; ++i) old[i] |= cover[i]; rewind(f); fwrite(old, 1, 65536, f); fclose(f); }
    exit(bad);
}

/* A text of the original makes the cells under it air. */
static void text(uint8_t c)
{
    static int code, more, row, col;
    if (more) { --more; if (code == 0x16) { if (more) row = c; else col = c; } return; }
    if (c < 32) { code = c; more = c == 0x16 ? 2 : c == 8 || c == 13 ? 0 : 1; return; }
    if (row > 5 && row < 24 && col < 32) z.m[0x5800 + 32 * row + col] = 0x47;
    ++col;
}

/* Runs the original to its next event. */
static char arg_kind; static uint8_t arg;
static void next_event(void)
{
    long n = 0;
    z80_step(); cover[z.pc] = 1;
    for (;; z80_step(), cover[z.pc] = 1) {
        if (++n > 30000000) { printf("the original is stuck at %04x\n", z.pc); end(1); }
        if (z.halt) { z.halt = 0; }
        switch (z.pc) {
        case 0xD9DD: arg_kind = 'P'; return;
        case 0xD7C0: arg_kind = 'N'; arg = z.a; back(); return;
        case 0xA486: arg_kind = 'R'; return;
        case 0x6351: arg_kind = 'S'; return;
        case 0x6730: case 0x693F: arg_kind = 'E'; return;
        case 0x15F2: text(z.a); back(); break;
        case 0x5FD0: case 0x6600: back(); break;
        case 0xA5CA: break;
        case 0xA5B5: case 0xA5BA: z.pc = 0xA5DC; break;
        case 0xD5C8: last_typed = last_typed ? 0 : typed; z.a = last_typed; back(); break;
        }
    }
}

#define SAME(name, ours, theirs) do { long a_ = (ours), b_ = (theirs); if (a_ != b_) { printf("  %s: ours %lx, original %lx\n", name, a_, b_); bad = 1; } } while (0)
static void compare(const char *what)
{
    int bad = 0, i;
    char t[32];
    for (i = 0; i < 6; ++i) SAME("rnd", rnd[i], z.m[0xDAC0 + i]);
    if (w(0xD2C8) != 512) SAME("room", room, w(0xD2C8));    /* 512: the original has counted the rooms for the score */
    SAME("lives", lives, z.m[0xD2CC]);
    for (i = 0; i < 3; ++i) SAME("power", power[i], z.m[0xD2CD + i]);
    for (i = 0; i < 6; ++i) { SAME("held", held[i].id | held[i].colour << 8, w(0xD2D0 + 2 * i)); SAME("digit", digit[i], z.m[0xD413 + i]); }
    for (i = 0; i < 9; ++i) SAME("core", core[i], z.m[0xD2DE + i]);
    SAME("missing", missing, z.m[0xD2E7]);
    SAME("blob x", blob.x, z.m[0xDD1D]); SAME("blob y", blob.y, z.m[0xDD1E]);
    SAME("blob pic", blob.pic, w(0xDD1F)); SAME("mode", blob.mode, z.m[0xDD22]); SAME("fall", blob.fall, z.m[0xDD29]);
    SAME("turn", blob.turn, z.m[0xDD26]); SAME("tired", blob.tired, z.m[0xDD30]); SAME("tick", blob.tick, z.m[0xDD28]);
    if (what[0] == 'p') {
        SAME("beings", beings_n, z.m[0x9C43]);
        for (i = 1; i < 6; ++i) {
            uint16_t a = 0xDD18 + 32 * i;
            being_t *b = being + i;
            snprintf(t, sizeof t, "being %d", i);
            SAME(t, b->x | b->y << 8, w(a + 5)); SAME(t, b->pic, w(a + 7)); snprintf(t, sizeof t, "colour %d", i); SAME(t, b->colour, z.m[a + 9]);
            if (i < 5 && b->y && b->pic != PIC_PAD) {
                SAME("home", b->home_x | b->home_y << 8, w(a + 10)); SAME("dir", b->dir & 15, z.m[a + 13] & 15); SAME("own", b->own, w(a + 14));
                SAME("d", b->dx | b->dy << 8, w(a + 17)); SAME("wait", b->period | b->wait << 8, w(a + 19));
                SAME("state", b->state | b->t << 8, w(a + 21)); SAME("turn", b->turn | b->turn_wait << 8, w(a + 23)); SAME("kind", b->kind, z.m[a + 25]);
            }
        }
        for (i = 0; i < ITEMS; ++i) { uint16_t a = 0x94E8 + 4 * i; if (i < 20 && (item[i].row & 127) >= 6 && item[i].room != 0xC7) SAME("item", item[i].col, z.m[a]); if (i < 20) { SAME("item row", item[i].row, z.m[a + 1]); SAME("item room", item[i].room, z.m[a + 2]); SAME("item id", item[i].id, z.m[a + 3]); } }
        SAME("things", things, z.m[0xD2BE]);
        SAME("voice", voice.left | voice.pitch << 8, w(0xA41D) & 0xFF | z.m[0xA41E] << 8);
        SAME("voice next", voice.now | voice.next << 8, w(0xA41B));
        if (room != ROOM_CORE) for (i = 192; i < 768; ++i) {
            int a = cell[i], b = z.m[0x5800 + i];
            if ((a & 0x40) != (b & 0x40) || (a == 0x64) != (b == 0x64)) { printf("  cell %d,%d: ours %02x, original %02x\n", i & 31, i >> 5, a, b); bad = 1; for (int k = -3; k < 6; ++k) printf(" %02x/%02x", cell[i+k], z.m[0x5800+i+k]); puts(""); for (int k = 0; k < STEPS; ++k) printf("   step %d,%d %d %d / %02x %02x %02x\n", steps[k].col, steps[k].row, steps[k].stage, steps[k].wait, z.m[0xDBBB + 4 * k], z.m[0xDBBC + 4 * k], z.m[0xDBBE + 4 * k]); break; }
        }
    }
    if (bad) { for (i = 0; i < 6; ++i) printf(" held %02x.%x/%02x.%x", held[i].id, held[i].colour, z.m[0xD2D0+2*i], z.m[0xD2D1+2*i]); for (i = 0; i < 20; ++i) printf(" %02x%02x/%02x%02x", item[i].row, item[i].room, z.m[0x94E9+4*i], z.m[0x94EA+4*i]); for (i = 0; i < 6; ++i) printf(" %x/%x", digit[i], z.m[0xD413+i]); printf("\nkeys %x take %d/%d gift %02x/%02x\n", keys, blob.take, z.m[0xDD31], gift, z.m[0xD2C2]); printf("at a %s, pass %ld, room %d\n", what, passes, room); end(1); }
}

static void expect(char k, uint8_t n, const char *what)
{
    next_event();
    if (arg_kind == k && (k != 'N' || arg == n)) { last = what; return; }
    printf("  ours: %s %d, the original: %c %d at %04x, pass %ld, room %d, after %s\n", what, n, arg_kind, arg, z.pc, passes, room, last);
    end(1);
}

static void both(uint8_t *ours, uint16_t a, uint8_t v) { *ours = v; z.m[a] = v; }

void show_noise(uint8_t n) { expect('N', n, "noise"); }
void show_wait(uint8_t n) { (void)n; }
void show_panel(void) {}
void show_scene(uint8_t what, uint8_t n) { (void)what; (void)n; if (what == SCENE_DYING && n == 45) ++deaths; }
void show_room(void) {}
uint8_t keys_read(void) { return keys; }
uint8_t key_typed(uint8_t low, uint8_t high)
{
    typed = low == '1' ? '1' + chance(high - low + 1) : 0;
    if (low != '1') {           /* a name: a true one, most of the time */
        static int which, at;
        if (!at) which = chance(15);
        typed = chance(40) ? mem0[T_PORTS + 7 * which + at] : 'Z';
        at = (at + 1) % 5;
    }
    last_typed = low == '1' ? 0 : 1;
    return typed;
}
uint16_t clock_now(void)
{
    static int first = 1;
    if (first) { first = 0; return z.m[0x5C78] | z.m[0x5C79] << 8; }
    expect('R', 0, "room");
    { uint16_t v = chance(65536); z.m[0x5C78] = v; z.m[0x5C79] = v >> 8;
      if (!seen[room & 511]) { seen[room & 511] = 1; ++rooms_seen; }
      return v; }
}
void show_frame(void)
{
    static int hold;
    expect('P', 0, "pass");
    compare("pass");
    if (++passes >= max_passes) end(0);
    if (god) {
        if (power[0] < 20) both(power, 0xD2CD, 127);
        if (power[1] < 20) both(power + 1, 0xD2CE, 127);
        if (power[2] < 20) both(power + 2, 0xD2CF, 127);
        if (lives < 2) both(&lives, 0xD2CC, 4);
    }
    if (hold) { --hold; return; }
    hold = chance(chance(3) ? 12 : 90);
    keys = chance(8) ? 1 + chance(2) : 0;
    if (!chance(4)) keys |= 4; else if (!chance(3)) keys |= 8;
    if (!chance(3)) keys |= 16;
    if (!chance(9)) keys = 8;
    if (!chance(9)) keys = 4;
}

static void setup(void)
{
    static const uint8_t bring[6] = { 16, 15, 14, 9, 1, 27 };
    int i;
    while (z.pc != 0x666D) z80_step();
    if (start_room < 0) return;
    room = start_room; z.m[0xD2C8] = room; z.m[0xD2C9] = room >> 8;
    for (i = 1; i < 5; ++i) {
        held[i].id = bring[chance(6)]; held[i].colour = 2 + chance(6);
        if (start_room == ROOM_CORE || chance(6) == 0) held[i].id = core[chance(9)] & 127;
        z.m[0xD2D0 + 2 * i] = held[i].id; z.m[0xD2D1 + 2 * i] = held[i].colour;
        /* the things that BLOB has have a record too */
        item[i].row = i + 1; item[i].room = 0; item[i].col = z.m[0x94E8 + 4 * i] = held[i].colour << 5; z.m[0x94E8 + 4 * i + 1] = i + 1; z.m[0x94E8 + 4 * i + 2] = 0;
    }
}

int main(int argc, char **argv)
{
    FILE *f;
    if (argc < 6) return 2;
    seed = atoi(argv[3]); max_passes = atol(argv[4]); start_room = atoi(argv[5]); lfsr = seed * 2654435761u | 1; for (int i = 0; i < 9; ++i) chance(2);
    god = seed % 5 != 0;
    f = fopen(argv[2], "rb"); if (!f || fseek(f, 7050, 0) || fread(mem0 + 0x4000, 1, 49152, f) != 49152) return 2; fclose(f);
    f = fopen(argv[1], "rb"); if (!f || fread(mem0, 1, 16384, f) != 16384) return 2; fclose(f);
    memcpy(z.m, mem0, 65536);
    z80_in = in; z.iy = 0x5C3A; z.sp = 0x5E20; z.pc = 0x629D; z.m[0x5E58] = 4; z.m[0x5C78] = seed; z.m[0x5C79] = seed >> 8;
    while (z.pc != 0x6351) z80_step();
    z.m[0xDB19] = z.m[0xDB1A] = 3;
    rules_boot();
    rules_game_hook = setup;
    rules_game();
    next_event();
    if (arg_kind != 'E') { printf("  the game ends, the original: %c %d at %04x\n", arg_kind, arg, z.pc); end(1); }
    last = won ? "the game is won" : "the last life"; 
    compare("end");
    end(0);
}
