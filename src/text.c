/* The texts of the original, from its memory. They have the control codes of the
 * Spectrum: 16 ink, 17 paper, 19 bright, 21 over, 22 row and column, 8 back. */
#include "parts.h"

uint8_t text_row, text_col, text_ink;

void text_place(uint8_t row, uint8_t col, uint8_t colour)
{
    text_row = row;
    text_col = col;
    text_ink = colour;
}

void text_char(uint8_t c)
{
    if (c >= 0x90 && c < 0x96)          /* the signs for the keys come after 9 and : */
        c -= 0x55;
    char_draw(c, text_col, text_row, text_ink ? text_ink : 7);
    ++text_col;
}

void text_draw(uint16_t at, uint8_t colour)
{
    uint8_t c;

    for (; (c = o8(at)) != 0xFF; ++at) {
        if (c >= ' ')
            text_char(c);
        else if (c == 8)
            --text_col;
        else if (c == 22) {
            text_row = o8(++at);
            text_col = o8(++at);
        } else if (c >= 16) {
            ++at;
            if (c == 16)
                text_ink = o8(at);
        }
        if (colour)
            text_ink = colour;
    }
}
