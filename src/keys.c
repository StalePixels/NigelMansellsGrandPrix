/* The keys and joysticks, in main memory. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "game.h"

/* The keys of half a row, 1 for down. */
static uint8_t keys(uint8_t high)
{
    return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F;
}

/* 0x999C and 0x9EBC: O, P, A, Z, and any key from SPACE to B for the gears. Also a Kempston joystick, and 6 to 0 for the second port
 * of a +3. */
void input_read(void)
{
    uint8_t v = 0, a = keys(0xDF);

    if (a & 2)
        v = IN_LEFT;
    if (a & 1)
        v |= IN_RIGHT;
    if (keys(0xFD) & 1)
        v |= IN_GAS;
    if (keys(0xFE) & 2)
        v |= IN_BRAKE;
    if (keys(0x7F))
        v |= IN_GEAR;
    a = keys(0xBF);
    if (a & 16)
        v |= IN_HOLD;
    if (a & 1)
        v |= IN_RESUME;
    a = z80_inp(0x1F);
    if ((a & 0x1F) != 0x1F) {
        if (a & 2)
            v |= IN_LEFT;
        if (a & 1)
            v |= IN_RIGHT;
        if (a & 8)
            v |= IN_GAS;
        if (a & 4)
            v |= IN_BRAKE;
        if (a & 0x70)
            v |= IN_GEAR;
    }
    a = keys(0xEF);
    if (a & 16)
        v |= IN_LEFT;
    if (a & 8)
        v |= IN_RIGHT;
    if (a & 2)
        v |= IN_GAS;
    if (a & 4)
        v |= IN_BRAKE;
    if (a & 1)
        v |= IN_GEAR;
    race.input = v;
    race.digits = keys(0xF7) & 0x0F;
}

uint8_t break_down(void)
{
    return (keys(0xFE) & 1) && (keys(0x7F) & 1);
}

uint8_t hold_down(void)
{
    return keys(0xBF) & 16;
}

/* 0xC1A0 of bank 1: the first key that is down, by the table of the original at
 * 0xC1D2. SYMBOL SHIFT and CAPS SHIFT are none. */
uint8_t key_read(void)
{
    uint8_t row, a, n, v;

    if (break_down())
        return KEY_BREAK;
    for (row = 0; row != 8; ++row)
        for (a = keys(~(1 << row)), n = 0; a; a >>= 1, ++n)
            if (a & 1) {
                v = sp_peek(0x01D2 + (row << 3) + n, DATA_TEXTS);
                if (v)
                    return v;
            }
    return 0;
}
