/* Text of the original on Layer 2 picture 0. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "front/front.h"

static uint8_t *cell(uint8_t row, uint8_t col)
{
    ZXN_WRITE_MMU1(SPO_PAGE_L2 + (row >> 2));
    return SP_PTR(FROM + ((uint16_t)(uint8_t)((row & 3) << 3) << 8) + (uint8_t)(col << 3));
}

/* A letter over the scene, with a dark line under it. */
void put(uint8_t row, uint8_t col, char c, uint8_t style)
{
    const uint8_t *from;
    uint8_t *to;
    uint8_t x, y, v;

    if (c < 33 || c > 90)
        return;
    pic_get(PIC_LETTERS_MENU, &info);
    ZXN_WRITE_MMU0(info.page);
    from = SP_PTR(info.off + ((uint16_t)(uint8_t)(c - 32) << 6));
    to = cell(row, col);
    style = (uint8_t)(style << 3) - 8;
    for (y = 8; y; --y, to += 248)
        for (x = 8; x; --x, ++to) {
            v = *from++;
            if (!v)
                continue;
            *to = v + style;
            if (y != 1 && x != 1)
                to[257] = 0;
        }
    windows_back();
}

/* The text at an address of bank 1 of the original, up to its 0. Returns the
 * address after it. Row 24 and column 32 are the ends, and a long text goes on
 * in the next row. */
uint16_t say_at(uint8_t row, uint8_t col, uint16_t a, uint8_t style)
{
    char c;

    while ((c = text_byte(a++)) != 0) {
        put(row, col, c, style);
        if (++col == 32) {
            col = 0;
            ++row;
        }
    }
    return a;
}

/* A number of three digits, with no zeros before it. */
void number_at(uint8_t row, uint8_t col, uint8_t n, uint8_t style)
{
    if (n > 99)
        put(row, col, '0' + n / 100, style);
    if (n > 9)
        put(row, col + 1, '0' + n / 10 % 10, style);
    put(row, col + 2, '0' + n % 10, style);
}

/* The scene behind the pages: a sky at dusk, and a flag of the finish. */
static const uint8_t bands_room[24] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 9 };
BANK_TABLE(uint8_t, bands);

void row_clear(uint8_t row)
{
    uint8_t *to = cell(row, 0);

    sp_dma_fill(to, 1024, 64 + bands[row]);
    sp_dma_fill(to + 1024, 1024, 64 + bands[row]);
    windows_back();
}

void page_clear(void)
{
    uint8_t row, x, y, *to;

    for (row = 0; row != 24; ++row)
        row_clear(row);
    /* The flag is under the first line. */
    to = cell(1, 0);
    for (y = 0; y != 4; ++y)
        for (x = 0; ; ++x) {
            to[((uint16_t)(y + 2) << 8) + x] = ((x >> 1) + (y >> 1)) & 1 ? 87 : 80;
            if (x == 255)
                break;
        }
    windows_back();
}
