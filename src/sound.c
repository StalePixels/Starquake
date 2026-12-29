/* The sound. The original has only the speaker of the Spectrum. wave.c says when it
 * goes on and off. Here that becomes samples, one for each video line, and the
 * copper writes one to the DAC at each line. wave is a ring: sound_fill and
 * sound_tone write at wave_in, the interrupt reads at wave_out.
 */
#include <stdint.h>
#include <intrinsic.h>

#include "copper/copper.h"
#include "parts.h"
#include "wave.h"

#define LINE_T     224                  /* T-states of the original in a line */
#define LINES      312                  /* of the copper's list, and lines in 1/50 s */
#define REST       0x40
#define WAVE       1024
#define VOICE_FROM 196                  /* the line of a pass where its tone starts */

LOW(LOW_WAVE) uint8_t wave[WAVE];
static volatile uint16_t wave_in, wave_out;
static uint8_t line_left = LINE_T, line_on;
static uint16_t frame_lines;
static uint8_t quiet;
static uint8_t playing;

/* How long the original stops for each noise, in 1/256 of its frame. */
const uint16_t noise_time[23] = {
    3482, 1462, 860, 1459, 1362, 1539, 3259, 1971, 4908, 18468, 16394, 7496, 451, 207, 177, 317, 379, 343, 589, 3254, 15, 20, 10
};

/* ---- the samples ---- */

static void line_put(void)
{
    wave[wave_in] = REST + (line_on >> 1);
    wave_in = (wave_in + 1) & (WAVE - 1);
    line_left = LINE_T;
    line_on = 0;
}

static void hold(uint8_t on, uint16_t t)
{
    while (t >= line_left) {
        if (on)
            line_on += line_left;
        t -= line_left;
        line_put();
    }
    line_left -= (uint8_t)t;
    if (on)
        line_on += (uint8_t)t;
}

static uint16_t waiting(void)
{
    uint16_t out;

    intrinsic_di();
    out = wave_out;
    intrinsic_ei();
    return (wave_in - out) & (WAVE - 1);
}

/* Keeps two frames ahead, with not much more than one of them in a call. */
void sound_fill(void)
{
    uint16_t start = wave_in, t;

    if (!playing)
        return;
    while (waiting() < 640 && ((wave_in - start) & (WAVE - 1)) < 350) {
        t = wave_next();
        if (!t) {
            playing = 0;
            if (line_left != LINE_T)
                line_put();
            return;
        }
        hold(wave_on, t);
    }
}

void sound_noise(uint8_t n)
{
    wave_noise(n);
    playing = 1;
    sound_fill();
}

void sound_tune(uint8_t n)
{
    wave_tune(n);
    playing = 1;
    sound_fill();
}

/* The voice of a pass: the original makes its tone in the time that is left of a
 * frame, about a third of it. */
void sound_tone(uint8_t tone)
{
    uint8_t on = 1;
    uint16_t end, half;

    if (playing || waiting() > 660)
        return;
    if (!tone)
        return;
    hold(0, 0);
    end = (wave_in + VOICE_FROM) & (WAVE - 1);
    while (wave_in != end)
        line_put();
    half = (tone > 1 ? tone - 1 : 256) * 35 + 37;
    end = (end + LINES - VOICE_FROM) & (WAVE - 1);
    while (((end - wave_in) & (WAVE - 1)) < WAVE / 2 && wave_in != end) {
        hold(on, half);
        on ^= 1;
    }
    line_left = LINE_T;
    line_on = 0;
}

void sound_stop(void)
{
    intrinsic_di();
    wave_in = wave_out = 0;
    intrinsic_ei();
    playing = 0;
    line_left = LINE_T;
    line_on = 0;
}

uint8_t sound_busy(void) { return playing || waiting(); }

/* Writes n samples from `from` to the copper's list, from the low byte of the
 * address in its memory. A sample is the low byte of a MOVE, 4 bytes from the next
 * one. When send_still is not 0, all of them are the first. */
static const uint8_t *send_from;
static uint8_t send_n, send_at, send_still;
static const uint8_t rest = REST;

static void samples_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_send_still)
    or a,a
    ld a,0x23                   ; inc hl
    jr z,samples_step
    xor a,a                     ; nop
samples_step:
    ld (samples_inc),a
    ld hl,(_send_from)
    ld a,(_send_n)
    ld b,a
    ld a,(_send_at)
    ld c,a
samples_loop:
    ld a,c
    nextreg 0x61,a
    add a,4
    ld c,a
    ld a,(hl)
samples_inc:
    inc hl
    nextreg 0x60,a
    djnz samples_loop
    ret
__endasm;
}
/* The same in C:
static void samples_send(void)
{
    const uint8_t *p = send_from;
    uint8_t n = send_n, at = send_at;

    do {
        ZXN_NEXTREGA(REG_COPPER_CONTROL_L, at);
        ZXN_NEXTREGA(REG_COPPER_DATA, *p);
        at += 4;
        if (!send_still)
            ++p;
    } while (--n);
}
 */

/* A frame of samples, from the line that the beam comes to next. */
void sound_frame(void)
{
    uint16_t have = (wave_in - wave_out) & (WAVE - 1), todo = frame_lines, line, n;

    if (!have) {
        if (quiet)
            return;
        quiet = 1;
    } else
        quiet = 0;
    line = ((uint16_t)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8 | ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L)) + 3;
    if (line >= frame_lines)
        line -= frame_lines;
    while (todo) {
        n = 64 - (line & 63);           /* to the end of 256 bytes */
        if (n > frame_lines - line)
            n = frame_lines - line;
        if (n > todo)
            n = todo;
        if (have) {
            if (n > have)
                n = have;
            if (n > WAVE - wave_out)
                n = WAVE - wave_out;
            send_still = 0;
            send_from = wave + wave_out;
            wave_out = (wave_out + n) & (WAVE - 1);
            have -= n;
        } else {
            send_still = 1;
            send_from = &rest;
        }
        ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | (uint8_t)(line >> 6));
        send_at = (uint8_t)(line << 2) + 3;
        send_n = (uint8_t)n;
        samples_send();
        todo -= n;
        line += n;
        if (line == frame_lines)
            line = 0;
    }
}

/* A line of the copper's list: wait, then write the DAC. */
static uint16_t line_code[2];

void sound_start(void)
{
    uint16_t n;

    frame_lines = hz60 ? 262 : LINES;
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs on */
    sp_copper_mode(SP_COPPER_STOP);
    line_code[1] = SP_COPPER_MOVE(0x2D, REST);
    for (n = 0; n != LINES; ++n) {
        line_code[0] = SP_COPPER_WAIT(n, 0);
        sp_copper_load(n * 2, line_code, 2);
    }
    line_code[0] = SP_COPPER_HALT;
    sp_copper_load(LINES * 2, line_code, 1);
    sp_copper_mode(SP_COPPER_FRAME);
}
