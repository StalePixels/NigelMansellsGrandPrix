/* The numbers, the radio and the lamps of the dashboard. The text is a tilemap
 * of 80 x 32 cells over Layer 2: a cell is 4 pixels wide, as a letter of the
 * original. Its cell 8, 4 is at the screen's 0, 0. A lamp is an entry of the
 * palette. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "front/front.h"

#define MAP 0x6000              /* 80 x 32 cells of 2 bytes, in page 11 */
#define DEFS 0x4000             /* the tiles, 32 bytes each */

#define TILE_CLEAR 0
#define TILE_VALUE 1            /* digits, light */
#define TILE_RADIO 11           /* digits and letters, dark */
#define CLEAR_INK 15

/* Indexes of the race's palette: tools/art/colours.py. */
#define LAMP 160
#define GEAR 164

#define PAINT_VALUE 0x00
#define PAINT_RADIO 0x10
#define PAINT_NEW 0x20

static uint8_t speed_s, part_s, laps_s, use_s, use_c_s, gear_s, gear_lit, lamps_s, range_c_s, to_go_c_s;
static uint16_t fuel_s, range_s, to_go_s;
static uint8_t new_time;                    /* pictures that a new time stays bright */

/* A letter of the panel's font: 5 rows of 4 pixels, from row `first` of the glyph
 * to row `y` of the tile. `flip` is 15 for a letter that is the clear bits. */
static void tile(uint8_t n, const uint8_t *from, uint8_t first, uint8_t y, uint8_t clear)
{
    uint8_t *to = SP_PTR(DEFS + ((uint16_t)n << 5));
    uint8_t r, x;

    memset(to, CLEAR_INK * 17, 32);
    to += y << 2;
    from += (uint16_t)first << 3;
    for (r = 5; r; --r) {
        from += 4;
        for (x = 4; x; --x, ++to)
            if ((*from++ != 0) != clear)
                *to = 0x11;
    }
}

static void tiles(void)
{
    uint8_t n;
    const uint8_t *from;

    pic_get(PIC_DIGITS_PANEL, &info);
    ZXN_WRITE_MMU0(info.page);
    from = SP_PTR(info.off);
    memset(SP_PTR(DEFS), CLEAR_INK * 17, 32);
    for (n = 0; n != 10; ++n) {
        tile(TILE_VALUE + n, from + ((uint16_t)n << 6), 1, 1, 0);
        tile(TILE_RADIO + n, from + ((uint16_t)n << 6), 1, 2, 0);
    }
    for (; n != 36; ++n)
        tile(TILE_RADIO + n, from + ((uint16_t)n << 6), 2, 2, 1);
    windows_back();
}

static void cell(uint8_t row, uint8_t col, uint8_t n, uint8_t group)
{
    uint8_t *p = SP_PTR(MAP + (uint16_t)(uint8_t)(row + 4) * 160 + (uint8_t)((col + 8) << 1));

    p[0] = n;
    p[1] = group;
}

/* A number and its hundredths, with the point at `col` + 3. */
static void number(uint8_t row, uint8_t col, uint16_t v, uint8_t part, uint8_t group)
{
    uint8_t n = (uint8_t)(v / 100), low = (uint8_t)(v % 100);

    cell(row, col, n ? TILE_VALUE + n : TILE_CLEAR, group);
    n = low / 10 + (n ? 0x80 : 0);
    cell(row, col + 1, n ? TILE_VALUE + (n & 0x7F) : TILE_CLEAR, group);
    cell(row, col + 2, TILE_VALUE + low % 10, group);
    cell(row, col + 4, TILE_VALUE + part / 10, group);
    cell(row, col + 5, TILE_VALUE + part % 10, group);
}

static void colour(uint8_t index, uint8_t v)
{
    ZXN_NEXTREGA(0x40, index);
    ZXN_NEXTREGA(0x41, v);
}

static void lamp(uint8_t n, uint8_t on)
{
    colour(LAMP + n, on ? 0xE4 : 0x40);
}

void *panel_first(void)
{
    uint8_t n, *p = SP_PTR(MAP);
    uint16_t a;

    tiles();
    for (a = 80 * 32; a; --a) {
        *p++ = TILE_CLEAR;
        *p++ = 0;
    }
    memset(radio_shown, ' ', sizeof radio_shown);
    speed_s = gear_s = use_s = use_c_s = laps_s = lamps_s = range_c_s = to_go_c_s = part_s = 0xFF;
    fuel_s = range_s = to_go_s = 0xFFFF;
    race.lap_new = 0;
    laps_s = 0;
    gear_lit = GEAR;
    new_time = 0;
    ZXN_NEXTREG(0x43, 0x30);                /* the colours of the tilemap */
    for (n = 0; n != 48; ++n)
        colour(n, 0);
    colour(0x01, 0xBE);
    colour(0x11, 0x00);
    colour(0x21, 0xFC);
    ZXN_NEXTREG(0x43, 0x10);                /* those of Layer 2 */
    for (n = 0; n != 7; ++n)
        colour(GEAR + n, n ? 0x24 : 0x00);
    ZXN_NEXTREG(0x43, 0x00);
    ZXN_NEXTREG(0x4C, CLEAR_INK);
    ZXN_NEXTREG(0x6E, 0x20);                /* MAP and DEFS in bank 5 */
    ZXN_NEXTREG(0x6F, 0x00);
    ZXN_NEXTREG(0x6C, 0);
    ZXN_NEXTREG(0x1C, 0x08);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 159);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 255);
    ZXN_NEXTREG(0x30, 0);
    ZXN_NEXTREG(0x31, 0);
    ZXN_NEXTREG(0x6B, 0xC1);
    return 0;
}

void *panel_off(void)
{
    ZXN_NEXTREG(0x6B, 0);
    return 0;
}

static uint8_t is_hot(uint8_t bar)
{
    return bar >= 30;
}

/* 0x9F39: hot oil, hot turbo, too much boost, ignition. */
static void lamps(void)
{
    uint8_t v = 0, n;

    if (is_hot(race.oil))
        v = 1;
    if (is_hot(race.turbo))
        v |= 2;
    if (race.boost_bar >= 32)
        v |= 4;
    if (race.running)
        v |= 8;
    if (v == lamps_s && race.gear == gear_s)
        return;
    ZXN_NEXTREG(0x43, 0x10);
    lamps_s = v;
    for (n = 0; n != 4; ++n, v >>= 1)
        lamp(n, v & 1);
    if (race.gear != gear_s) {
        colour(gear_lit, gear_lit == GEAR ? 0x00 : 0x24);
        gear_s = race.gear;
        gear_lit = GEAR + gear_s;
        colour(gear_lit, 0xE4);
    }
    ZXN_NEXTREG(0x43, 0x00);
}

static void radio(void)
{
    uint8_t n, c;

    for (n = 0; n != 42; ++n) {
        c = radio_text[n];
        if (c == radio_shown[n])
            continue;
        radio_shown[n] = c;
        c = c >= 'A' && c <= 'Z' ? TILE_RADIO + 10 + (c - 'A') : c >= '0' && c <= '9' ? TILE_RADIO + (c - '0') : TILE_CLEAR;
        cell(22, 10 + n, c, PAINT_RADIO);
    }
}

void *panel_draw(void)
{
    uint8_t v = race.speed ? race.speed_part : 0;

    if (race.speed != speed_s || v != part_s) {
        speed_s = race.speed;
        part_s = v;
        number(18, 21, speed_s, v, PAINT_VALUE);
    }
    if (race.lap_new != laps_s) {
        laps_s = race.lap_new;
        new_time = 150;
        number(19, 21, race.lap_s, race.lap_c, PAINT_NEW);
        number(20, 21, race.mean, race.mean_c, PAINT_NEW);
        number(21, 21, race.best, race.best_c, PAINT_NEW);
    } else if (new_time && !--new_time) {
        number(19, 21, race.lap_s, race.lap_c, PAINT_VALUE);
        number(20, 21, race.mean, race.mean_c, PAINT_VALUE);
        number(21, 21, race.best, race.best_c, PAINT_VALUE);
    }
    if (race.fuel != fuel_s) {
        fuel_s = race.fuel;
        number(18, 45, fuel_s / 100, fuel_s % 100, PAINT_VALUE);
    }
    if (race.rate != use_s || race.rate_c != use_c_s) {
        use_s = race.rate;
        use_c_s = race.rate_c;
        number(19, 45, use_s, use_c_s, PAINT_VALUE);
    }
    if ((race.range != range_s || race.range_c != range_c_s) && race.laps > 1) {
        range_s = race.range;
        range_c_s = race.range_c;
        number(20, 45, range_s, range_c_s, PAINT_VALUE);
    }
    if ((race.to_go != to_go_s || race.to_go_c != to_go_c_s) && race.laps > 1 && race.mode == MODE_RACE) {
        to_go_s = race.to_go;
        to_go_c_s = race.to_go_c;
        number(21, 45, to_go_s, to_go_c_s, PAINT_VALUE);
    }
    lamps();
    radio();
    return 0;
}
