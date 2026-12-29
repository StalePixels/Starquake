/* Start-up, the order of the scenes, and what the rules ask for. */
#include <stdint.h>
#include <string.h>
#include <intrinsic.h>

#include "file/file.h"
#include "parts.h"

#define BACK_SIZE   184320UL        /* data/back.bin */
#define ZONES_SIZE  320             /* data/zones.bin */
#define OWN_SIZE    (BACK_SIZE + ZONES_SIZE)

uint16_t clock_seconds;
static uint8_t fiftieth;
static uint16_t owed;               /* time that noises take, in 1/256 of a tick */

/* ---- what the rules ask for. They run in their bank, and come here. ---- */

/* For the tests, which read them: passes so far, and the last answer to each question. */
uint16_t passes;
uint16_t clock_given;
uint8_t keys_given;

uint16_t clock_now(void)
{
    clock_given = frames;
    return clock_given;
}

static void second_count(uint8_t n)
{
    fiftieth += n;
    if (fiftieth >= 50) {
        fiftieth -= 50;
        ++clock_seconds;
    }
}

void show_room(void)
{
    sp_far16(view_room, VIEW);
    owed = 0;
}

void show_frame(void)
{
    /* The original waits for a new frame after each pass, so half a frame of noise is lost in it. */
    if (owed >= 128)
        tick_wait();
    owed = 0;
    ++passes;
    sp_far16(view_frame, VIEW);
    sound_tone(voice.tone);
    tick_wait();
    second_count(1);
}

void show_wait(uint8_t n)
{
    ticks_wait(n);
    second_count(n);
}

void show_panel(void) { sp_far16(view_panel, VIEW); }

void show_noise(uint8_t n)
{
    sound_noise(n);
    owed += noise_time[n];
    while (owed >= 256) {
        owed -= 256;
        tick_wait();
        second_count(1);
    }
}

void show_scene(uint8_t what, uint8_t n)
{
    sp_far16_ptr(view_scene, (void *)((uint16_t)n << 8 | what), VIEW);
}

/* ---- the program ---- */

/* What is behind the rooms, from the end of the NEX, through main memory. */
static uint8_t own_load(void)
{
    static uint8_t part[512];
    uint8_t page, n;

    if (sp_nex_data_seek((uint32_t)-(int32_t)OWN_SIZE))
        return 1;
    for (page = 0; page != 23; ++page)
        for (n = 0; n != 16; ++n) {
            if (page == 22 && n == 8)
                break;
            if (sp_nex_data_read(part, 512) != 512)
                return 1;
            ZXN_WRITE_MMU3(PAGE_BACK + page);
            memcpy(SP_PTR(WIN_B + (uint16_t)n * 512), part, 512);
            ZXN_WRITE_MMU3(11);
        }
    if (sp_nex_data_read(part, ZONES_SIZE) != ZONES_SIZE)
        return 1;
    ZXN_WRITE_MMU3(PAGE_LOW);
    memcpy(SP_PTR(WIN_B + LOW_ZONES - 0x2000), part, ZONES_SIZE);
    ZXN_WRITE_MMU3(11);
    return 0;
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_PLANET);
    load_group(GROUP_MOVING);
    own_load();
    load_palette(SET_CAST, RPC_SELECT_SPRITES_PALETTE_0);
    sp_far16(view_start, VIEW);
    load_palette(SET_WORLD, RPC_SELECT_LAYER_2_PALETTE_0);
    /* No file is read from here on, so the ROM is not needed. */
    ZXN_WRITE_MMU1(PAGE_LOW);
    draw_start();
    sp_far16(front_start, FRONT);
    sp_far16((sp_far16_fn_t)rules_boot, RULES);
    sys_start();
    for (;;) {
        if (sp_far16(front_menu, FRONT))
            break;
        sp_far16(front_report, FRONT);
        sp_far16(view_panel_all, VIEW);
        clock_seconds = 0;
        fiftieth = 0;
        sp_far16((sp_far16_fn_t)rules_game, RULES);
        sound_stop();
        sp_far16(front_over, FRONT);
    }
    ZXN_NEXTREG(REG_RESET, 0x01);           /* back to NextZXOS */
    for (;;)
        ;
}
