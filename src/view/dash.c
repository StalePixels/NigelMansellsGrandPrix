/* What moves on the dashboard: the six bars and the needle of the rev counter.
 * Both pictures have them, and a picture gets a change when it is the hidden one. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "view/view.h"
#include "dma/dma.h"

#define FIRST 81                /* the dashboard's first line */
#define BAR_GOOD 176            /* and 177 for care, 178 for danger */
#define NEEDLE 182
#define MIDDLE_X 128
#define MIDDLE_Y 104

BANK_ARRAY(uint8_t, bars, 12);              /* what each picture shows */
BANK_ARRAY(uint8_t, needle_was, 4);         /* the needle's end in each picture */
BANK_ARRAY(uint8_t, tips, 122);             /* 0xAE18: 60 places of its end */
static uint16_t revs;                       /* in 1/64, on the way to those of the rules */

/* The dashboard's own pixel. */
static uint8_t pixel(uint8_t x, uint8_t y)
{
    y -= FIRST;
    ZXN_WRITE_MMU1(dash_pic.page + (y >> 5));
    return *(uint8_t *)SP_PTR(FROM + ((uint16_t)(y & 31) << 8) + x);
}

void dash_first(void)
{
    uint8_t y;

    pic_get(PIC_DASH_PICTURE, &dash_pic);
    for (shown = 0; shown != 2; ++shown) {
        base = shown ? 2 * BANK_SHADOW : SPO_PAGE_L2;
        for (y = 0; y != 111; ++y) {
            ZXN_WRITE_MMU1(dash_pic.page + (y >> 5));
            sp_dma_copy(SP_PTR(FROM + ((uint16_t)(y & 31) << 8)), line_at(FIRST + y), 256);
        }
    }
    shown = 0;
    windows_back();
    memset(bars, 0, 12);
    memset(needle_was, 0, 4);
    orig_take(0xAE18, tips, 120);
    tips[120] = tips[118];
    tips[121] = tips[119];
    revs = 0;
}

/* 0x9D50: a bar of the panel, 40 pixels from x. `low` tells that low is bad. */
static void bar(uint8_t *is, uint8_t v, uint8_t x, uint8_t y, uint8_t low)
{
    uint8_t n = *is, k, row, *to, ink;

    if (v > 42)
        v = 42;
    if (n == v)
        return;
    *is = v;
    for (; n != v; n < v ? ++n : --n) {
        k = n < v ? n : n - 1;
        for (row = 0; row != 3; ++row) {
            ink = pixel(x + k, y + row);
            to = line_at(y + row) + (uint8_t)(x + k);
            if (n < v)
                ink = low ? (k < 6 ? BAR_GOOD + 2 : k < 12 ? BAR_GOOD + 1 : BAR_GOOD) :
                    k > 30 ? BAR_GOOD + 2 : k > 24 ? BAR_GOOD + 1 : BAR_GOOD;
            *to = ink;
        }
    }
}

/* The line from the middle to x, y. ink 0: the dashboard again. */
static void needle(uint8_t x, uint8_t y, uint8_t ink)
{
    static uint8_t dx, dy, n, long_, short_, e, px, py, row, wide, *to;
    static int8_t sx, sy;
    static const uint8_t *from;

    if (!x)
        return;
    px = MIDDLE_X;
    py = MIDDLE_Y;
    sx = sy = 1;
    dx = x - px;
    if (x < px) {
        dx = -dx;
        sx = -1;
    }
    dy = y - py;
    if (y < py) {
        dy = -dy;
        sy = -1;
    }
    long_ = dx > dy ? dx : dy;
    short_ = dx > dy ? dy : dx;
    /* The dashboard's lines and the screen's are in step: both change their page
     * by the line, and only there. */
    e = long_ >> 1;
    row = 0;
    n = long_ + 1;
    wide = dx > dy;
    do {
        if (row != py) {
            row = py;
            ZXN_WRITE_MMU0(base + (row >> 5));
            to = SP_PTR(TO + ((uint16_t)(row & 31) << 8));
            y = row - FIRST;
            ZXN_WRITE_MMU1(dash_pic.page + (y >> 5));
            from = SP_PTR(FROM + ((uint16_t)(y & 31) << 8));
        }
        if (ink) {
            to[px] = ink;
            if (n > 6)
                to[(uint8_t)(px + 1)] = ink;    /* two pixels wide near its middle */
        } else {
            to[px] = from[px];
            if (n > 6)
                to[(uint8_t)(px + 1)] = from[(uint8_t)(px + 1)];
        }
        e += short_;
        if (e >= long_) {
            e -= long_;
            px += sx;
            py += sy;
        } else if (wide)
            px += sx;
        else
            py += sy;
    } while (--n);
}

void dash_draw(void)
{
    uint8_t k = base == SPO_PAGE_L2, n, x, y, *b = bars + (k ? 6 : 0), *t;
    int16_t d;

    bar(b, race.fuel_bar, 59, 91, 1);
    bar(b + 1, race.oil, 59, 106, 0);
    bar(b + 2, race.press, 59, 121, 1);
    bar(b + 3, race.water, 155, 91, 0);
    bar(b + 4, race.turbo, 155, 106, 0);
    bar(b + 5, race.boost_bar, 155, 121, 0);
    d = ((int16_t)race.revs << 6) - (int16_t)revs;
    revs += d > 0 && d < 4 ? d : d >> 2;
    n = (uint8_t)(revs >> 7);
    if (n > 58)
        n = 58;
    t = tips + (n << 1);
    k = (uint8_t)revs >> 4 & 7;
    x = 109 + (uint8_t)((t[0] * (8 - k) + t[2] * k + 4) >> 3);
    y = 85 + (uint8_t)((t[1] * (8 - k) + t[3] * k + 4) >> 3);
    t = needle_was + (base == SPO_PAGE_L2 ? 2 : 0);
    if (t[0] == x && t[1] == y)
        return;
    needle(t[0], t[1], 0);
    t[0] = x;
    t[1] = y;
    needle(x, y, NEEDLE);
}
