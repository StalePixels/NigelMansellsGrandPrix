/* The sprites: the player's car, the others, the signs and the lamps of the
 * start. Each has a place of its own in pattern RAM, and the tiles go there when
 * its picture changes. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "view/view.h"
#include "sprite/sprite.h"

#define THINGS (CARS + 3)
#define OWN CARS
#define SIGN (CARS + 1)
#define LAMPS (CARS + 2)
#define SPRITES 96

static const uint8_t slot_room[THINGS] = { 14, 22, 30, 38, 46, 54, 62, 70, 0, 10, 78 };
BANK_TABLE(uint8_t, slot);
BANK_ARRAY(uint16_t, in_slot, THINGS);      /* the first tile that is there */

/* Where another car is in the picture. It goes after the rules by a part of the
 * way, so that its steps are not seen. */
typedef struct {
    int16_t ahead;              /* in 1/256 steps */
    int16_t lane;               /* in 1/256 lanes */
    uint8_t on;
} near_t;
BANK_ARRAY(near_t, near_car, CARS);

BANK_ARRAY(uint8_t, attributes, SPRITES * 5);
static uint8_t *attribute;
static uint8_t sprites, sprites_last;

typedef struct {
    uint8_t slot, count;
    uint16_t tile;
} send_t;
BANK_ARRAY(send_t, sends, THINGS);
static uint8_t sends_n;

/* By steps in front: the rows from the horizon to the top of a car and its
 * height, in 1/4 rows. The original's heights go in steps. These are smooth. */
BANK_ARRAY(uint8_t, car_top, 34);
BANK_ARRAY(uint8_t, car_high, 34);
BANK_ARRAY(uint8_t, sign_low, 34);
BANK_ARRAY(uint8_t, sign_high, 34);
static uint8_t made;

static uint8_t clamp(int8_t n)
{
    return n < 0 ? 0 : n > 31 ? 31 : n;
}

static void smooth(uint8_t *to, const uint8_t *from)
{
    uint8_t n;

    for (n = 0; n != 32; ++n)
        to[n] = (from[clamp(n - 2)] + 2 * from[clamp(n - 1)] + 2 * from[n] + 2 * from[clamp(n + 1)] + from[clamp(n + 2)]) >> 1;
    to[32] = to[33] = to[31];
}

static void tables(void)
{
    uint8_t steps[34], sizes[32], highs[9], n, v[32], g[32];

    orig_take(0x83D4, steps, 34);
    orig_take(0x976A, sizes, 32);
    orig_take(0x978A, highs, 9);
    for (n = 0; n != 32; ++n) {
        v[n] = highs[sizes[n]];
        g[n] = 48 - steps[n] + v[n];        /* the ground under it */
    }
    smooth(car_high, v);
    smooth(car_top, g);
    for (n = 0; n != 34; ++n)
        car_top[n] -= car_high[n];
    orig_take(0x8DFC, sizes, 32);
    orig_take(0x8DE1, highs, 9);
    for (n = 0; n != 32; ++n) {
        v[n] = highs[sizes[n]];
        g[n] = 48 - rows_near[n];
    }
    smooth(sign_high, v);
    smooth(sign_low, g);
}

/* A table between two steps. */
static uint8_t part_of(const uint8_t *t, uint16_t ahead)
{
    uint8_t k = (uint8_t)ahead, a, b;

    t += (uint8_t)(ahead >> 8);
    a = *t++;
    b = *t;
    if (b >= a)
        return a + (uint8_t)(((uint16_t)(uint8_t)(b - a) * k) >> 8);
    return a - (uint8_t)(((uint16_t)(uint8_t)(a - b) * k) >> 8);
}

void things_first(void)
{
    if (!made) {
        made = 1;
        tables();
    }
    memset(in_slot, 0xFF, 2 * THINGS);
    memset(near_car, 0, CARS * sizeof(near_t));
    sends_n = sprites = 0;
    sprites_last = SPRITES;
    sp_spr_clip_set(0, 255, 16, 79);
}

/* A thing with its top left corner at x, y of the screen. */
static void put(uint8_t thing, const shape_t *s, int16_t x, uint8_t y, uint8_t group)
{
    static uint8_t across, down, n, *a;
    static int16_t at;

    n = slot[thing];
    a = attribute;
    if (x <= -80 || x >= 256)
        return;
    if (in_slot[thing] != s->first) {
        in_slot[thing] = s->first;
        sends[sends_n].slot = n;
        sends[sends_n].count = s->across * s->down;
        sends[sends_n].tile = s->first;
        ++sends_n;
    }
    y += 32;
    for (down = s->down; down; --down, y += 16)
        for (across = s->across, at = x + 32; across; --across, at += 16, ++n) {
            if (at < 17 || at > 287)
                continue;
            *a++ = (uint8_t)at;
            *a++ = y;
            *a++ = group | (uint8_t)(at >> 8);
            *a++ = 0xC0 | n >> 1;
            *a++ = n & 1 ? 0xC0 : 0x80;
            ++sprites;
        }
    attribute = a;
}

/* 0xB091: a place `eighths` of the road's width from its middle, in a row. */
static int16_t beside(uint8_t row, int16_t lane)
{
    uint8_t half, v;
    int16_t d;

    if (row >= LINES)
        row = LINES - 1;
    half = row + 3;
    /* lane is in 1/256 of an eighth: 2 * half * lane / 8 pixels. */
    v = (uint8_t)((lane < 0 ? -lane : lane) >> 5);
    d = (uint16_t)half * v >> 5;
    return 128 - way[row] + (lane < 0 ? -d : d);
}

static void near_move(void)
{
    static uint8_t n;
    static near_t *v;
    static const car_t *c;
    static int16_t to;

    for (v = near_car, c = cars, n = 0; n != CARS; ++n, ++v, ++c) {
        if (!(race.seen >> n & 1)) {
            v->on = 0;
            continue;
        }
        to = (int16_t)((uint16_t)(uint8_t)c->ahead << 8);
        if (!v->on) {
            v->on = 1;
            v->ahead = to;
            v->lane = (int16_t)c->lane << 8;
            continue;
        }
        v->ahead += (to - v->ahead) >> 4;
        v->lane += (((int16_t)c->lane << 8) - v->lane) >> 4;
    }
}

static void car_put(uint8_t n)
{
    static const near_t *v;
    static uint8_t high, top, row;
    static const shape_t *s;

    v = &near_car[n];
    if (v->ahead >= 32 << 8 || v->ahead < 256)
        return;
    high = part_of(car_high, v->ahead);
    top = part_of(car_top, v->ahead);
    row = (top + (high >> 1)) >> 2;
    high = (high + 2) >> 2;
    top = (top + 2) >> 2;
    if (high < 2)
        high = 2;
    if (high > 21)
        high = 21;
    s = car_shape + (uint8_t)(cars[n].view * HEIGHTS + (high - 2));
    put(n, s, beside(row, v->lane) - s->left, TOP + top, n << 4);
}

static void sign_put(int16_t distant)
{
    uint8_t high = part_of(sign_high, distant), low = part_of(sign_low, distant), row = low >> 2;
    const shape_t *s;

    high = (high + 2) >> 2;
    if (high < 2)
        high = 2;
    if (high > 21)
        high = 21;
    s = sign_shape + (uint8_t)(race.sign_kind * HEIGHTS + (high - 2));
    put(SIGN, s, beside(row, (int16_t)race.sign_side << 8) - s->left, TOP + row - high, 0x90);
}

void things_make(void)
{
    /* 0x9453: the spinning car's place, in 8 pixels to the left of 104. */
    static uint8_t n, k, v, seen;
    static int16_t distant;
    const shape_t *s;

    attribute = attributes;
    sprites = 0;
    near_move();
    /* The lamps of the start. */
    if (race.false_start || (race.mode == MODE_RACE && race.lights != 0xFF))
        put(LAMPS, lamp_shape, 4, 36, 0xA0);
    /* The player. */
    if (race.spin) {
        s = own_shape + (race.spin_at == 7 ? 3 : race.spin_at + 7);
        n = race.spin_at;
        v = n == 1 || n == 2 || n == 6 ? 96 : n == 4 || n == 5 ? 88 : 104;
    } else {
        s = own_shape + race.wheel;
        v = race.wheel == 0 || race.wheel == 1 ? 88 : race.wheel == 2 ? 96 : 104;
    }
    n = 27;
    /* It shakes on the grass. */
    if (race.slip && race.speed && frames & 4)
        --n;
    put(OWN, s, v, TOP + n, 0x80);
    /* The others, the nearest first. */
    for (n = seen = 0; n != CARS; ++n) {
        if (!near_car[n].on)
            continue;
        for (k = seen++; k && near_car[things_order[k - 1]].ahead > near_car[n].ahead; --k)
            things_order[k] = things_order[k - 1];
        things_order[k] = n;
    }
    distant = 32 << 8;
    if (was.sign_on && now.sign_on && race.sign_kind < 5 && was.sign_far >= now.sign_far)
        distant = (int16_t)(((uint16_t)was.sign_far << 8) - (uint16_t)(uint8_t)(was.sign_far - now.sign_far) * part);
    for (n = 0; n != seen; ++n) {
        if (distant < near_car[things_order[n]].ahead) {
            sign_put(distant);
            distant = 32 << 8;
        }
        car_put(things_order[n]);
    }
    if (distant < 32 << 8)
        sign_put(distant);
}

/* The zxnDMA for tiles: A is memory and counts up, B is the port for patterns. */
static const uint8_t port_room[7] = { 0xC3, 0x54, 0x02, 0x68, 0x02, 0x82, 0x83 };
BANK_TABLE(uint8_t, port);

/* Sends a tile of 128 bytes from an address in MMU1. */
static void tile_send(uint16_t from) __naked __z88dk_fastcall __preserves_regs(b,c,d,e,iyl,iyh)
{
    (void)from;
__asm
    ld a,0x7D
    out (0x6B),a
    ld a,l
    out (0x6B),a
    ld a,h
    out (0x6B),a
    ld a,128
    out (0x6B),a
    xor a,a
    out (0x6B),a
    ld a,0xAD
    out (0x6B),a
    ld a,0x5B
    out (0x6B),a
    xor a,a
    out (0x6B),a
    ld a,0xCF
    out (0x6B),a
    ld a,0x87
    out (0x6B),a
    nop
    nop
    ret
__endasm;
}
/* The same in C:
static void tile_send(uint16_t from)
{
    z80_otir((void *)from, 0x5B, 128);
}
*/

/* The new tiles, then all attributes. The beam is below the road. */
void things_send(void)
{
    uint8_t n, k;
    const send_t *s = sends;
    uint8_t *a = attributes + 5 * (uint16_t)sprites;
    uint16_t tile;

    if (sends_n)
        z80_otir(port, 0x6B, 7);
    for (n = sends_n; n; --n, ++s) {
        k = s->slot;
        IO_303B = k >> 1 | (uint8_t)(k << 7);
        for (k = s->count, tile = s->tile; k; --k, ++tile) {
            ZXN_WRITE_MMU1(PAGE_TILES + (uint8_t)(tile >> 6));
            tile_send(FROM + ((tile & 63) << 7));
        }
    }
    sends_n = 0;
    for (n = sprites; n < sprites_last; ++n, a += 5)
        a[3] = 0x40;
    IO_303B = 0;
    for (k = n, a = attributes; k > 48; k -= 48, a += 240)
        z80_otir(a, 0x57, 240);
    if (k)
        z80_otir(a, 0x57, 5 * k);
    sprites_last = sprites;
    windows_back();
}

void *view_off(void)
{
    sprites = sends_n = 0;
    sprites_last = SPRITES;
    things_send();
    return 0;
}

/* The player's car from its side, for a menu. car_y of 192 hides it. */
void *car_show(void)
{
    memset(in_slot, 0xFF, 2 * THINGS);
    attribute = attributes;
    sprites = sends_n = 0;
    sprites_last = SPRITES;
    sp_spr_clip_set(0, 255, 0, 191);
    if (car_y < 192)
        put(OWN, own_shape + 8, car_x, car_y, 0x80);
    things_send();
    return 0;
}
