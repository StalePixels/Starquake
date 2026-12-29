/* The menu, the choice of keys, the report at the start, the end of a game and the
 * best scores. The texts and tables are the original's. */
#include <stdint.h>
#include <string.h>
#include <intrinsic.h>
#include "parts.h"
#include "bank.h"

#define T_CORNERS   0x6661
#define T_SCORES    0x64FA
#define T_GRID      0x60E1

typedef struct { uint8_t name[3], digit[6], percent; } best_t;
BANK_ARRAY(best_t, best, 9);

static void corners(void)
{
    uint8_t n;
    uint16_t a = T_CORNERS;

    for (n = 4; n; --n, a += 3)
        tile_draw(o8(a + 2), o8(a), o8(a + 1), text_ink, text_ink);
}

/* A new screen: the night. */
static void page_night(void)
{
    uint8_t n;

    sp_far16(sprites_none, VIEW);
    zone = 0;
    screen_hidden();
    for (n = 6; n != 24; n += 2)
        back_put(0, n, 32, 2);
    /* The picture has 144 lines: its night goes on above them. */
    box_fill(0, 0, 0, 48, 0x80);
}

/* The same, with the frame of the original in its colour. */
static void page_new(uint8_t colour)
{
    uint8_t n;

    page_night();
    text_ink = colour;
    for (n = 2; n != 30; n += 4) {
        tile_draw(0x8A, n, 0, colour, colour);
        tile_draw(0x8A, n, 22, colour, colour);
    }
    for (n = 2; n != 22; n += 4) {
        tile_draw(0x8B, 0, n, colour, colour);
        tile_draw(0x8B, 30, n, colour, colour);
    }
    corners();
}

static void page_show(void)
{
    intrinsic_halt();
    sp_far16(view_zone, VIEW);
    screen_show();
}

/* A letter of twice the size. */
static void big_char(uint8_t c, uint8_t x, uint8_t y)
{
    uint8_t row[8];
    uint8_t n, k;
    uint8_t bits;
    uint16_t a = 0xACD4 + ((uint16_t)c << 3);

    for (n = 0; n != 8; ++n)
        row[n] = o8(a + n);
    for (n = 0; n != 16; ++n) {
        bits = row[n >> 1];
        for (k = 0; bits; bits <<= 1, k += 2)
            if (bits & 0x80) {
                if (n < 14)
                    box_fill(x + k + 2, y + n + 2, 2, 1, 0x11);
                box_fill(x + k, y + n, 2, 1, (n < 8 ? 0x7F : 0x5F) - (n & 7));
            }
    }
}

static uint8_t is_choice(uint8_t c) { return (c >= '0' && c <= '6') || c == 'Q'; }

/* Waits for a new key, or for the end of the tune. */
static void tune_wait(uint8_t n)
{
    key_up();
    sound_tune(n);
    do
        tick_wait();
    while (sound_busy() && !key_now());
    sound_stop();
}

/* ---- the menu ---- */

static const uint16_t lines_room[5] = { 0x5EE3, 0x5EFC, 0x5F11, 0x5F2C, 0x5F3E };
BANK_TABLE(uint16_t, lines);

static void control_line(uint8_t n, uint8_t ink)
{
    uint8_t k;

    text_draw(lines[n], ink);
    if (n < 3)
        text_draw(0x5F89, ink);
    else {
        text_draw(0x5F97, ink);
        for (k = 0; k != 5; ++k)
            text_char(n == 4 ? own_keys[k] : o8(0x5E66 + k));
    }
}

static const uint8_t word_room[9] = { 'S', 'T', 'A', 'R', 'Q', 'U', 'A', 'K', 'E' };
BANK_TABLE(uint8_t, word);

static void menu_page(void)
{
    uint8_t n;

    page_new(5);
    for (n = 0; n != 9; ++n)
        big_char(word[n], 38 + n * 20, 22);
    box_fill(72, 176, 112, 16, 0);
    tile_draw(0x88, 9, 22, 7, 7);
    tile_draw(0x89, 17, 22, 7, 7);
    for (n = 0; n != 5; ++n)
        control_line(n, n == control ? 7 : 3);
    text_draw(0x5F51, 0);
    page_show();
}

/* The keys of the player: a board of all keys, and a question for each. */
static const uint8_t slant_room[4] = { 1, 2, 3, 1 };
BANK_TABLE(uint8_t, slant);
static const uint16_t asks_room[6] = { 0, 0x61D6, 0x61E6, 0x61F6, 0x6206, 0x6216 };
BANK_TABLE(uint16_t, asks);

static void cap_draw(uint8_t n, uint8_t letter, uint8_t shade)
{
    uint8_t col = n % 10 * 3 + slant[n / 10], row = n / 10 * 3 + 1, x = (col << 3) - 4, y = (row << 3) - 4;

    box_fill(x + 1, y + 1, 17, 17, 0x12);
    box_fill(x, y, 16, 16, shade + 3);
    box_fill(x + 1, y + 1, 15, 15, shade);
    text_place(row, col, 1);
    if (letter != '*')
        text_char(letter);
}

static void define_keys(void)
{
    uint8_t n, k, letter, key;

    page_night();
    text_draw(0x61AF, 0);
    for (n = 0; n != 40; ++n)
        cap_draw(n, o8(T_GRID + n), 0x7B);
    page_show();
    for (k = 0; k != 6; ++k) {
        if (k)
            text_draw(asks[k], 0);
        key_up();
        for (;;) {
            do
                tick_wait();
            while (!(key = key_now()));
            for (n = 0; n != k && own_keys[n] != key; ++n)
                ;
            if (n == k)
                break;
        }
        own_keys[k] = key;
        show_noise(12);
        letter = key == ' ' ? '*' : key == 1 ? '[' : key == 2 ? '\\' : key == 3 ? ']' : key;
        for (n = 0; n != 40; ++n)
            if (o8(T_GRID + n) == letter)
                cap_draw(n, 0x90 + k, 0x5B);
        text_place(17 + (k & 0xFE), k & 1 ? 27 : 12, 7);
        text_char(letter == '*' ? '-' : letter);
    }
    ticks_wait(60);
    control = BY_OWN;
}

static uint8_t quit_page(void)
{
    uint8_t k;

    page_new(4);
    text_draw(0x6068, 0);
    page_show();
    key_up();
    do
        tick_wait();
    while (!(k = key_now()));
    return k == 'Y';
}

void *front_menu(void)
{
    uint8_t k, beat = 0, on = 0, wink = 0;

    sound_stop();
    for (;;) {
        menu_page();
        key_up();
        sound_tune(3);
        for (;;) {
            tick_wait();
            if (++beat == 12) {
                beat = 0;
                on ^= 1;
                control_line(control, on ? 2 : 7);
                random_next();
                if (wink) {
                    wink = 0;
                    text_ink = 5;
                    corners();
                } else if (on && RND0 < 0x28) {
                    wink = 1;
                    tile_draw(0x90, 30, 0, 5, 5);
                }
            }
            k = key_now();
            if (!is_choice(k))
                continue;
            if (k == '0') {
                sound_stop();
                keys_choose();
                return 0;
            }
            if (k == '6') {
                sound_stop();
                define_keys();
                break;
            }
            if (k == 'Q') {
                sound_stop();
                if (quit_page()) {
                    text_draw(0x60AD, 0);
                    ticks_wait(150);
                    return (void *)1;
                }
                break;
            }
            if (k - '1' != control) {
                control_line(control, 3);
                control = k - '1';
                show_noise(12);
                control_line(control, 7);
            }
        }
    }
}

/* ---- before and after a game ---- */

void *front_report(void)
{
    page_new(4);
    text_draw(0x6675, 0);
    page_show();
    tune_wait(4);
    return 0;
}

static const uint16_t tens_room[4] = { 10000, 1000, 100, 10 };
BANK_TABLE(uint16_t, tens);

static void number(uint16_t v)
{
    uint8_t n, c, any = 0;

    for (n = 0; n != 4; ++n) {
        for (c = '0'; v >= tens[n]; v -= tens[n])
            ++c;
        if (c != '0' || any) {
            text_char(c);
            any = 1;
        }
    }
    text_char('0' + (uint8_t)v);
}

/* Is the score of a at least that of b? */
static uint8_t beats(const uint8_t *a, const uint8_t *b)
{
    uint8_t n;

    for (n = 0; n != 6; ++n)
        if (a[n] != b[n])
            return a[n] > b[n];
    return 0;
}

static void best_page(void)
{
    uint8_t n, k;

    page_new(3);
    text_draw(0x6553, 0);
    for (n = 0; n != 8; ++n) {
        text_place(6 + (n << 1), 8, 2 + n % 6);
        text_char('1' + n);
        text_char('.');
        for (k = 0; k != 3; ++k)
            text_char(best[n].name[k]);
        ++text_col;
        for (k = 0; k != 6; ++k)
            text_char('0' + best[n].digit[k]);
        ++text_col;
        number(best[n].percent);
        text_char('/');
    }
    page_show();
    tune_wait(2);
}

static void name_page(void)
{
    uint8_t n, k;
    best_t *b = best + 7;

    page_new(7);
    text_draw(0x6876, 0);
    page_show();
    memcpy(b->digit, digit, 6);
    b->percent = percent;
    for (n = 0; n != 3; ++n) {
        k = key_typed('0', 'Z');
        b->name[n] = k;
        back_put(13 + (n << 1), 16, 1, 1);
        text_place(16, 13 + (n << 1), 7);
        text_char(k);
        show_noise(7);
    }
    for (n = 7; n; --n, --b)
        if (beats(b->digit, b[-1].digit)) {
            best[8] = b[-1];
            b[-1] = *b;
            *b = best[8];
        }
}

static void core_page(uint8_t x, uint8_t y)
{
    uint8_t n;

    for (n = 0; n != 9; ++n)
        core_colour[n] = core[n] & 128 ? 2 : 7;
    sp_far16_ptr(view_core, (void *)((uint16_t)y << 8 | x), VIEW);
}

void *front_over(void)
{
    uint16_t minutes = 0, seconds = clock_seconds;
    uint8_t n;

    if (won) {
        page_new(2);
        text_draw(0x694D, 0);
        page_show();
        core_page(104, 112);
        tune_wait(5);
    }
    page_new(2);
    text_draw(0x6738, 0);
    number(percent);
    text_char('/');
    text_place(6, 16, 5);
    for (n = 0; n != 6; ++n)
        text_char('0' + digit[n]);
    for (; seconds >= 60; seconds -= 60)
        ++minutes;
    text_place(12, 20, 4);
    number(minutes);
    text_char('.');
    if (seconds < 10)
        text_char('0');
    number(seconds);
    text_place(19, 10, 7);
    text_char('0');
    number(9 - missing);
    page_show();
    core_page(168, 120);
    tune_wait(1);
    if (beats(digit, best[7].digit))
        name_page();
    best_page();
    return 0;
}

void *front_start(void)
{
    uint8_t n, k;
    uint16_t a = T_SCORES;

    for (n = 0; n != 8; ++n, a += 10) {
        for (k = 0; k != 3; ++k)
            best[n].name[k] = o8(a + k);
        for (k = 0; k != 6; ++k)
            best[n].digit[k] = o8(a + 3 + k) - '0';
        best[n].percent = o8(a + 9);
    }
    for (k = 0; k != 5; ++k)
        own_keys[k] = o8(0x5E6B + k);
    own_keys[5] = ' ';
    control = BY_KEYS;
    return 0;
}
