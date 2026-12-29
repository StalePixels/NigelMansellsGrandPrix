/* The picture of a race: what stands between two passes, and the order of the
 * drawing. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "view/view.h"
#include "dma/dma.h"

uint8_t base;
uint8_t travel;
static uint16_t travel_part;

static const uint8_t ready_room[9] = {
    0xC3,                       /* reset */
    0x54, 0x02,                 /* A is memory and counts up, 2 T */
    0x50, 0x02,                 /* so is B */
    0x82,                       /* stop at the end */
    0x83, 0x83, 0x83
};
BANK_TABLE(uint8_t, ready);

void dma_ready(void)
{
    z80_otir(ready, 0x6B, 9);
}

/* The arguments are in DE, HL and BC when the program is written. */
void dma_copy(uint16_t from, uint16_t to, uint16_t len) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from;
    (void)to;
    (void)len;
__asm
    pop af
    pop de
    pop hl
    pop bc
    push af
    ld a,0x7D
    out (0x6B),a
    ld a,e
    out (0x6B),a
    ld a,d
    out (0x6B),a
    ld a,c
    out (0x6B),a
    ld a,b
    out (0x6B),a
    ld a,0xAD
    out (0x6B),a
    ld a,l
    out (0x6B),a
    ld a,h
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
void dma_copy(uint16_t from, uint16_t to, uint16_t len)
{
    memcpy((void *)to, (void *)from, len);
}
*/

int16_t between(int16_t a, int16_t b)
{
    int16_t d = b - a;
    uint8_t v;

    if (!d)
        return a;
    if (d < 0) {
        v = (uint8_t)-d;
        return a - (int16_t)(((uint16_t)v * part) >> 8);
    }
    v = (uint8_t)d;
    return a + (int16_t)(((uint16_t)v * part) >> 8);
}

uint8_t *line_at(uint8_t y)
{
    ZXN_WRITE_MMU0(base + (y >> 5));
    return SP_PTR(TO + ((uint16_t)(y & 31) << 8));
}

static void take(void)
{
    memcpy(now.edge, edge, LINES);
    memcpy(now.mirror, mirror_edge, FRAMES);
    now.line_on = race.line_on;
    now.line_far = race.line_far;
    now.pit_on = race.pit_on;
    now.pit_far = race.pit_far;
    now.sign_on = race.sign_on;
    now.sign_far = race.sign_far;
}

void *view_pass(void)
{
    memcpy(&was, &now, sizeof was);
    take();
    return 0;
}

void *view_first(void)
{
    uint8_t y;

    take();
    memcpy(&was, &now, sizeof was);
    travel_part = 0;
    /* Black until both pictures are there. */
    ZXN_NEXTREG(0x69, 0);
    load_palette(SET_RACE, RPC_SELECT_LAYER_2_PALETTE_0);
    road_colours();
    for (shown = 0; shown != 2; ++shown) {
        base = shown ? 2 * BANK_SHADOW : SPO_PAGE_L2;
        for (y = 0; y != TOP; ++y)
            sp_dma_fill(line_at(y), 256, 16 + (y >> 1));
        sp_dma_fill(line_at(80), 256, 0);
        windows_back();
    }
    dash_first();
    things_first();
    shown = 0;
    ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, 9);
    ZXN_NEXTREG(0x69, 0x80);
    return 0;
}

void *view_draw(void)
{
    base = shown ? SPO_PAGE_L2 : 2 * BANK_SHADOW;
    /* 0x89F2 in place of its steps: the stripes go with the speed. */
    travel_part += (uint16_t)(uint8_t)(since << 1) * race.speed;
    travel = (uint8_t)(travel_part >> 8);
    road_make();
    dma_ready();
    horizon_draw();
    road_draw();
    mirrors_draw();
    dash_draw();
    windows_back();
    things_make();
    return 0;
}

void *view_show(void)
{
    things_send();
    return 0;
}
