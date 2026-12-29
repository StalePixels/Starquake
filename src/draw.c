/* Layer 2, in cells of 8 x 8 pixels. There are two screens: one shows, and a new
 * room is drawn on the other. */
#include <stdint.h>
#include <string.h>
#include "parts.h"
#include "dma/dma.h"

const uint8_t *cell_from;
uint8_t *cell_to;
uint8_t cell_lut;
void cell_send(void) __preserves_regs(iyl,iyh);

uint8_t screen_page = SPO_PAGE_L2;
uint8_t zone;

LOW(LOW_LUT) uint8_t lut[8 * 256];
LOW(LOW_TILES) uint8_t tile_page[152];      /* where the finished cells of a tile are */
LOW(LOW_TILES + 152) uint16_t tile_off[152];
static uint8_t font_page;
static uint16_t font_off;

static uint16_t tile_at(uint8_t id)
{
    uint16_t a = 0xEB23 + ((uint16_t)id << 1);
    return o8(a) | (uint16_t)o8(a + 1) << 8;
}

/* Once: the places of the pictures, and the tables of colours. */
void draw_start(void)
{
    uint8_t id, k, n = PIC_ROOMS_T00, i;
    uint16_t a;
    pic_t pic;

    for (id = 0; id != 152; ++id) {
        if (id == 0x5B)
            id = 0x88;
        a = tile_at(id);
        tile_page[id] = 0;
        for (k = 0; k != id; ++k)
            if ((k < 0x5B || k > 0x87) && tile_at(k) == a) {        /* two numbers for one tile */
                tile_page[id] = tile_page[k];
                tile_off[id] = tile_off[k];
                break;
            }
        if (k != id)
            continue;
        for (k = 0; k != 6 && !o8(a + k); ++k)
            ;
        if (k == 6)
            continue;                   /* a tile with no cells */
        pic_get(n++, &pic);
        tile_page[id] = pic.page;
        tile_off[id] = pic.off;
    }
    pic_get(PIC_FONT_LETTERS, &pic);
    font_page = pic.page;
    font_off = pic.off;
    for (k = 0; k != 8; ++k) {
        for (i = 0; ; ) {
            lut[(uint16_t)k << 8 | i] = k && (i & 0xF0) == 0x20 ? k << 4 | i & 15 : i;
            if (!++i)
                break;
        }
    }
}

/* cell_to for a cell, with its page in WIN_B. */
static void cell_place(uint8_t col, uint8_t row)
{
    ZXN_WRITE_MMU3(screen_page + (row >> 2));
    cell_to = SP_PTR(WIN_B | (uint16_t)(row & 3) << 11 | (uint16_t)col << 3);
}

void tile_draw(uint8_t id, uint8_t col, uint8_t row, uint8_t colour, uint8_t ink)
{
    uint16_t p, a;
    uint8_t bits, r, c, v;

    if (!tile_page[id])
        return;
    p = a = tile_at(id);
    cell_from = SP_PTR(WIN_A + tile_off[id]);
    for (r = row; r != row + 6 && r < 24; ++r, ++p) {
        for (bits = o8(p), c = col; bits; bits <<= 1, ++c) {
            if (!(bits & 0x80))
                continue;
            v = o8(--a) & 63;
            cell_lut = (LOW_LUT >> 8) + (v == 0x36 ? colour : v ? 0 : ink);
            if (c < 32) {
                ZXN_WRITE_MMU2(tile_page[id]);
                cell_place(c, r);
                cell_send();
            }
            cell_from += 64;
        }
    }
}

void char_draw(uint8_t c, uint8_t col, uint8_t row, uint8_t colour)
{
    if (c <= ' ' || c > ']')
        return;
    ZXN_WRITE_MMU2(font_page);
    cell_from = SP_PTR(WIN_A + font_off + ((uint16_t)(c - 0x21) << 6));
    cell_lut = (LOW_LUT >> 8) + colour;
    cell_place(col, row);
    cell_send();
}

void box_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t index)
{
    uint8_t *p;

    for (; h; --h, ++y) {
        ZXN_WRITE_MMU3(screen_page + (y >> 5));
        p = SP_PTR(WIN_B | (uint16_t)(y & 31) << 8 | x);
        memset(p, index, w ? w : 256);
    }
}

void back_put(uint8_t col, uint8_t row, uint8_t w, uint8_t h)
{
    uint8_t y, x = col << 3, n = w << 3;
    uint16_t from;                      /* in 256 bytes, from the start of PAGE_BACK */

    for (y = row << 3, h <<= 3; h; --h, ++y) {
        from = (uint16_t)zone * 144 + (y - 48);
        ZXN_WRITE_MMU2(PAGE_BACK + (uint8_t)(from >> 5));
        ZXN_WRITE_MMU3(screen_page + (y >> 5));
        sp_dma_copy(SP_PTR(WIN_A | (from & 31) << 8 | x), SP_PTR(WIN_B | (uint16_t)(y & 31) << 8 | x), n ? n : 256);
    }
}

static uint8_t shown_page = SPO_PAGE_L2;

void screen_hidden(void)
{
    screen_page = shown_page == SPO_PAGE_L2 ? PAGE_SECOND : SPO_PAGE_L2;
}

uint8_t screen_is_hidden(void) { return screen_page != shown_page; }

void screen_show(void)
{
    shown_page = screen_page;
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, screen_page >> 1);
}

void screen_copy(uint8_t y, uint8_t h)
{
    for (; h; h -= 16, y += 16) {
        ZXN_WRITE_MMU2(shown_page + (y >> 5));
        ZXN_WRITE_MMU3(screen_page + (y >> 5));
        sp_dma_copy(SP_PTR(WIN_A | (uint16_t)(y & 31) << 8), SP_PTR(WIN_B | (uint16_t)(y & 31) << 8), 4096);
    }
}
