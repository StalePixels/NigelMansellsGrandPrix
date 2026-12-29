/* Every picture of a car or a sign is cut into tiles of 16 x 16 pixels with 4
 * bits each, once. The original has nine sizes of each. Here is one for every
 * height from 2 to 21 rows: a size that it has is its picture, another one is made
 * from its next larger picture. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "view/view.h"

shape_t car_shape_room[7 * HEIGHTS], sign_shape_room[5 * HEIGHTS], own_shape_room[14], lamp_shape_room[1];
shape_t *car_shape = car_shape_room, *sign_shape = sign_shape_room, *own_shape = own_shape_room, *lamp_shape = lamp_shape_room;

static uint16_t tile_n;
BANK_ARRAY(uint8_t, column, 80);            /* of the original, for each pixel across */

/* A tile of the page window, clear. */
static uint8_t *tile_at(uint16_t n)
{
    ZXN_WRITE_MMU0(PAGE_TILES + (uint8_t)(n >> 6));
    return SP_PTR(TO + ((n & 63) << 7));
}

/* Picture n at the size w x h. `left` is in pixels of the picture. */
static void cut(shape_t *s, uint16_t n, uint8_t w, uint8_t h, uint8_t left)
{
    uint8_t x, y, ty, v, by;
    uint8_t *to;
    const uint8_t *from;
    uint16_t at;

    pic_get(n, &info);
    if (!h) {
        w = (uint8_t)info.w;
        h = (uint8_t)info.h;
    }
    s->w = w;
    s->h = h;
    s->across = (w + 15) >> 4;
    s->down = (h + 15) >> 4;
    s->first = tile_n;
    s->left = (uint8_t)((uint16_t)left * h / info.h);
    for (at = info.w >> 1, x = 0; x != w; ++x, at += info.w)
        column[x] = (uint8_t)(at / w);
    v = s->across * s->down;
    for (x = 0; x != v; ++x)
        memset(tile_at(tile_n + x), 0x33, 128);
    ZXN_WRITE_MMU1(info.page);
    for (at = info.h >> 1, y = 0; y != h; ++y, at += info.h) {
        by = (uint8_t)(at / h);
        from = SP_PTR(FROM + info.off + (uint16_t)by * info.w);
        ty = (y >> 4) * s->across;
        to = 0;
        for (x = 0; x != w; ++x) {
            if (!(x & 15))
                to = tile_at(tile_n + ty + (x >> 4)) + ((y & 15) << 3);
            v = from[column[x]] & 15;
            if (x & 1) {
                *to = (*to & 0xF0) | v;
                ++to;
            } else
                *to = (*to & 0x0F) | (uint8_t)(v << 4);
        }
    }
    tile_n += (uint8_t)(s->across * s->down);
}

/* All heights of a thing, from its nine pictures. `lefts` has the pixels on the
 * left of its place, in 2 pixels, for each. */
static void cut_sizes(shape_t *s, uint16_t first, const uint8_t *lefts)
{
    uint8_t h, k;
    uint8_t w;

    for (h = 2; h != HEIGHTS + 2; ++h, ++s) {
        /* The smallest picture that is not smaller. */
        for (k = 8; ; --k) {
            pic_get(first + k, &info);
            if ((uint8_t)info.h >= h || !k)
                break;
        }
        w = (uint8_t)(((uint16_t)info.w * h + (info.h >> 1)) / info.h);
        cut(s, first + k, w, h, lefts[k] << 1);
    }
}

/* 0x8E1D: the three lamps of the start, over three others. */
static void lamps(void)
{
    uint8_t shape[8], n, y, x, set;
    uint8_t *to;

    orig_take(0x8E1D, shape, 8);
    lamp_shape->w = 24;
    lamp_shape->h = 16;
    lamp_shape->across = 2;
    lamp_shape->down = 1;
    lamp_shape->first = tile_n;
    for (set = 0; set != 2; ++set)
        for (n = 0; n != 2; ++n, ++tile_n) {
            to = tile_at(tile_n);
            memset(to, 0x33, 128);
            for (y = 0; y != 16; ++y)
                for (x = 0; x != 16; ++x, to += !(x & 1)) {
                    uint8_t v = 0, row = shape[y & 7];

                    if (n && x > 7)
                        continue;
                    if (row >> (7 - (x & 7)) & 1)
                        v = (y < 8) == !set ? (y < 8 ? (y == 1 ? 4 : 1) : (y == 9 ? 7 : 5)) : y < 8 ? 9 : 8;
                    if (x & 1)
                        *to = (*to & 0xF0) | v;
                    else
                        *to = (uint8_t)(v << 4) | 3;
                }
        }
}

void *tiles_first(void)
{
    uint8_t lefts[63], n;

    tile_n = 0;
    orig_take(0x9793, lefts, 63);
    for (n = 0; n != 7; ++n)
        cut_sizes(car_shape + n * HEIGHTS, PIC_CARS_VIEW0_0 + 9 * n, lefts + 9 * n);
    orig_take(0x8DF3, lefts, 9);
    for (n = 0; n != 5; ++n)
        cut_sizes(sign_shape + n * HEIGHTS, PIC_SIGNS_KIND0_0 + 9 * n, lefts);
    for (n = 0; n != 14; ++n)
        cut(own_shape + n, PIC_OWN_TURN0 + n, 0, 0, 0);
    lamps();
    windows_back();
    return 0;
}
