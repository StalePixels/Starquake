/* The interrupt, the time, and bytes of the original. */
#include <stdint.h>
#include <intrinsic.h>
#include "irq/irq.h"
#include "sprite/sprite.h"
#include "parts.h"

volatile uint8_t ticks;
uint8_t hz60;
LOW(LOW_SPRITES) uint8_t sprite_bytes[SPRITES_MAX * 5];
uint8_t sprite_n;
volatile uint8_t sprites_ready;
static uint8_t sixth = 5;
static uint8_t vectors[64];

uint8_t o8(uint16_t a)
{
    a -= 0x4000;
    ZXN_WRITE_MMU3(PAGE_ORIG + (uint8_t)(a >> 13));
    return *SP_PTR(WIN_B + (a & 0x1FFF));
}

/* Sends sprite_n sprites of 5 bytes. */
static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld a,(_sprite_n)
    or a,a
    ret z
    ld hl,_sprite_bytes
    ld bc,0x0057
    ld e,a
sprites_next:
    ld b,5
    otir
    dec e
    jr nz,sprites_next
    ret
__endasm;
}
/* The same in C:
static void sprites_send(void)
{
    uint16_t n = sprite_n * 5;
    const uint8_t *p = sprite_bytes;

    IO_SPRITE_SLOT = 0;
    for (; n; --n)
        IO_SPRITE_ATTRIBUTE = *p++;
}
 */

static void frame(void)
{
    if (sprites_ready) {
        sprites_send();
        sprites_ready = 0;
    }
    sound_frame();
    ++ticks;
}

static void frame_wait(void)
{
    uint8_t t = ticks;

    sound_fill();
    while (t == ticks)
        intrinsic_halt();
}

/* The game has 50 passes a second. With 60 frames, one of six is a rest. */
void tick_wait(void)
{
    frame_wait();
    if (hz60 && !--sixth) {
        sixth = 5;
        frame_wait();
    }
    ++frames;
}

void ticks_wait(uint16_t n)
{
    for (; n; --n)
        tick_wait();
}

void sys_start(void)
{
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));

    hz60 = sp_video_is_60hz();
    sound_start();
    sp_irq_im2_on(table, frame);
    intrinsic_ei();
}
