#include "game.h"
#include "wave.h"

#define T_NOISES   0xD839
#define T_TUNES    0x65F6
#define T_NOTES    0xDA70
#define NOISE_LOOP 115              /* T-states from a change to the next with no delay */
#define NOISE_ROW  48               /* more before a new h */
#define NOISE_HIGH 22               /* more when bit 7 of the flags makes another delay */
#define TUNE_LOOP  390

uint8_t wave_on;
static uint8_t kind;                /* 0 nothing, 1 a noise, 2 a tune */

/* A noise: h goes from `first` to `last`. For each h, b goes down from h in steps,
 * and each step is a delay of h & b, with some bits turned over. */
static uint8_t first, last, step, turn, flags, times, size, h, b;

void wave_noise(uint8_t n)
{
    uint16_t a = T_NOISES + n * 5;

    first = o8(a);
    last = o8(a + 1);
    size = o8(a + 2);
    turn = o8(a + 3);
    flags = o8(a + 4);
    times = flags & 31;
    kind = 1;
    h = last;
    b = 0;
    step = 1;                       /* so that the first call starts it */
    wave_on = 1;
}

static uint16_t noise_next(void)
{
    uint16_t t;
    uint8_t d;

    if (b < step) {
        if (h == last) {
            if (!times)
                return 0;
            step = size;
            if (flags & 64) {
                step += flags & 32 ? -times : times;
                if (!step)
                    step = 1;
            }
            --times;
            h = first;
            wave_on = 1;            /* it starts with the speaker off */
        } else if (h < last)
            ++h;
        else
            --h;
        b = h;
    } else
        b -= step;
    wave_on ^= 1;
    d = (h & b) ^ turn;
    t = b < step ? NOISE_LOOP + NOISE_ROW : NOISE_LOOP;
    if (flags & 128) {
        d = ((d >> 1) - h) & 63;
        t += NOISE_HIGH;
    }
    return t + (d ? d * 45 : 256 * 45);
}

/* A tune: a note is two delays in turn. One gets shorter while the other gets
 * longer, until the first is 2. Then they change over. */
static uint16_t tune_at, one, other, halves;
static uint8_t tempo, longer;

void wave_tune(uint8_t n)
{
    uint16_t a = T_TUNES - 2 + (n << 1);

    tune_at = o8(a) | (uint16_t)o8(a + 1) << 8;
    tempo = o8(tune_at++);
    halves = 0;
    longer = 0;
    kind = 2;
}

static uint16_t tune_next(void)
{
    uint16_t d, a;
    uint8_t c;

    if (!halves) {
        c = o8(tune_at);
        if (!c)
            return 0;
        ++tune_at;
        a = T_NOTES + ((uint16_t)(c & 31) << 1);
        one = other = o8(a) | (uint16_t)o8(a + 1) << 8;
        halves = ((uint16_t)tempo * (c | 31) / one + 1) << 2;
    }
    --halves;
    wave_on ^= 1;
    d = other;
    other = one;
    one = d;
    if (longer)
        ++one;
    else
        --one;
    longer ^= 1;
    if (one == 2) {
        longer ^= 1;
        ++other;
    }
    return TUNE_LOOP + d * 26;
}

uint16_t wave_next(void)
{
    uint16_t t = 0;

    if (kind)
        t = kind == 1 ? noise_next() : tune_next();
    if (!t)
        kind = 0;
    return t;
}
