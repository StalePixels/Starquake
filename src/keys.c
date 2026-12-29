/* The keys and the joystick. */
#include <stdint.h>
#include <z80.h>
#include "input/input.h"
#include "parts.h"

uint8_t control;
uint8_t own_keys[6];                    /* left, right, down, up, fire, pause */

/* A half row of keys: right after a call its five bits are on for the keys that are down. */
static uint8_t row_read(uint8_t high)
{
    return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F;
}

/* The letters of the keys are in the original: 8 half rows of 5. */
#define T_LETTERS   0xD5A0

/* The only key that is down, as its letter there, or 0. */
uint8_t key_now(void)
{
    uint8_t row, high = 0xFE, bits, k, found = 0;

    for (row = 0; row != 8; ++row, high = high << 1 | 1) {
        bits = row_read(high);
        for (k = 0; bits; bits >>= 1, ++k)
            if (bits & 1) {
                if (found)
                    return 0;
                found = o8(T_LETTERS + row * 5 + k);
            }
    }
    return found;
}

void key_up(void)
{
    while (key_now())
        tick_wait();
}

uint8_t key_typed(uint8_t low, uint8_t high)
{
    uint8_t k;

    key_up();
    do {
        tick_wait();
        k = key_now();
    } while (k < low || k > high);
    return k;
}

/* Letter k of the original's table of keys, or of the player's own. */
#define T_CONTROLS  0x5E5C

static uint8_t key_row[6], key_bit[6];

/* Finds the rows of the keys that the player chose. Left, right, down, up, fire, pause. */
void keys_choose(void)
{
    uint8_t n, k, letter;

    for (k = 0; k != 6; ++k) {
        if (control == BY_OWN)
            letter = own_keys[k];
        else if (k == 5)
            letter = ' ';
        else
            letter = o8(T_CONTROLS + (control ? control - 1 : 0) * 5 + k);
        for (n = 0; n != 39 && o8(T_LETTERS + n) != letter; ++n)
            ;
        key_row[k] = (uint8_t)~(1 << n / 5);
        key_bit[k] = 1 << n % 5;
    }
}

uint8_t keys_read(void)
{
    static const uint8_t means[5] = { KEY_LEFT, KEY_RIGHT, KEY_DOWN, KEY_UP, KEY_FIRE };
    uint8_t n, k = 0;

    if (row_read(key_row[5]) & key_bit[5]) {
        key_up();                       /* pause, to any other key */
        while (!key_now())
            tick_wait();
    }
    if (control == BY_KEMPSTON)
        k = sp_joy1_read() & 31;        /* right, left, down, up, fire */
    else
        for (n = 0; n != 5; ++n)
            if (row_read(key_row[n]) & key_bit[n])
                k |= means[n];
    if (row_read(0xFD) == 0x1F)         /* A S D F G gives the game up */
        k |= KEY_QUIT;
    keys_given = k;
    return k;
}
