/* The saved championships. The original keeps them in a sector of its disk, in
 * nine records. They are a file beside the program here. */
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>

#include "game.h"

saved_t champion;
saved_t slots[9];
uint8_t champion_on;

static char name[] = "nmgp.sav";

uint8_t slots_read(void)
{
    uint8_t h;

    memset(slots, 0, sizeof slots);
    errno = 0;
    h = esx_f_open(name, ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (errno)
        return 0;
    if (esx_f_read(h, slots, sizeof slots) != sizeof slots)
        memset(slots, 0, sizeof slots);
    esx_f_close(h);
    return 0;
}

uint8_t slots_write(void)
{
    uint8_t h, bad;

    errno = 0;
    h = esx_f_open(name, ESX_MODE_W | ESX_MODE_OPEN_CREAT_TRUNC);
    if (errno)
        return 1;
    bad = esx_f_write(h, slots, sizeof slots) != sizeof slots || errno;
    esx_f_close(h);
    return bad;
}
