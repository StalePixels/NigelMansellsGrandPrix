/* Start-up, then the game. Main memory has the loop, the interrupt and what
 * every bank calls. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "sprite/sprite.h"
#include "game.h"

#define RULES(f) sp_far16(f, SP_BANK16(BANK_RULES))
#define VIEW(f) sp_far16(f, SP_BANK16(BANK_VIEW))
#define FRONT(f) sp_far16(f, SP_BANK16(BANK_FRONT))

/* Time is in 1/600 seconds: a picture is 12 at 50 Hz and 10 at 60 Hz. The
 * original runs its interrupt 50 times a second. A pass of its main loop takes
 * 0.092 seconds, more when it draws more. */
#define STEP 12
#define PASS 55

pic_t info;
volatile uint8_t frames;
uint8_t sixty, shown, part, since;

/* The vectors of the interrupt, 32 bytes at a multiple of 32. */
static uint8_t vector_room[63];

static void on_frame(void)
{
    ++frames;
}

void frame_wait(void)
{
    intrinsic_halt();
}

void windows_back(void)
{
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
}

/* What the rules ask for: src/rules/rules.h. */
void ay_out(uint8_t r, uint8_t v)
{
    IO_FFFD = r;
    IO_BFFD = v;
}

static uint16_t noise = 1;

uint8_t rnd(void)
{
    noise ^= noise << 7;
    noise ^= noise >> 9;
    noise ^= noise << 8;
    return (uint8_t)noise & 0x7F;
}

void orig_take(uint16_t a, void *to, uint16_t n)
{
    uint8_t old = sp_mmu_slot_get(3), *p = to;

    for (; n; --n, ++a) {
        sp_mmu_slot_map(3, ORIG_PAGE(a));
        *p++ = *(uint8_t *)SP_PTR(0x6000 | (a & 0x1FFF));
    }
    sp_mmu_slot_map(3, old);
}

uint8_t radio_byte(uint16_t a)
{
    uint8_t old = sp_mmu_slot_get(3), v;

    sp_mmu_slot_map(3, DATA_RADIO);
    v = *(uint8_t *)SP_PTR(0x6000 | (a & 0x1FFF));
    sp_mmu_slot_map(3, old);
    return v;
}

/* Shows the picture that was drawn, at the end of a frame. */
static void flip(void)
{
    frame_wait();
    shown ^= 1;
    if (shown) {
        ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, BANK_SHADOW);
    } else {
        ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, 9);
    }
    VIEW(view_show);
}

static uint8_t last;
static uint8_t step, pass;      /* time since the last ones */
static uint8_t since_view;      /* and since the last state that the view took */
uint8_t pass_part;

/* The next part of a pass. The view takes the state after the last one. */
static void part_runs(void)
{
    RULES(rules_part);
    if (++pass_part != 3)
        return;
    pass_part = 0;
    VIEW(view_pass);
    since_view = 0;
}

/* The rules catch up with the time. `go`: also the passes, one part of them in
 * each picture. */
static void time_runs(uint8_t go)
{
    uint8_t n = frames - last;

    last += n;
    if (n > 8)
        n = 8;
    since = 0;
    if (go && pass_part)
        part_runs();
    for (; n; --n) {
        since += sixty ? 10 : STEP;
        step += sixty ? 10 : STEP;
        if (step >= STEP) {
            step -= STEP;
            input_read();
            RULES(rules_frame);
        }
        if (!go)
            continue;
        pass += sixty ? 10 : STEP;
        if (pass >= PASS) {
            pass -= PASS;
            while (pass_part)
                part_runs();
            part_runs();
        }
    }
    if (since_view < PASS)
        since_view += since;
    part = since_view >= PASS ? 255 : (uint8_t)(((uint16_t)since_view << 8) / PASS);
    if (!go) {
        part = 255;
        since = 0;
    }
}

static void picture(uint8_t go)
{
    time_runs(go);
    FRONT(panel_draw);
    VIEW(view_draw);
    flip();
}

/* 0x9A8C: H holds the game. Another key of the game, when H is up, goes on. */
static void hold(void)
{
    RULES(rules_hold);
    while (hold_down())
        picture(0);
    do {
        picture(0);
        if (break_down())
            return;
    } while (!race.input);
    RULES(rules_resume);
}

/* One race or practice, to its end or BREAK. */
static void race_run(void)
{
    uint8_t n;

    RULES(rules_setup);
    VIEW(view_first);
    FRONT(panel_first);
    last = frames;
    step = pass = pass_part = since_view = 0;
    while (!race.over) {
        picture(1);
        if (hold_down())
            hold();
        if (break_down()) {
            if (race.mode != MODE_FREE)
                race.mode = MODE_QUIT;
            break;
        }
    }
    /* 0x9AF9: three seconds of the end. */
    n = frames;
    while (race.over && (uint8_t)(frames - n) < (sixty ? 180 : 150))
        picture(0);
    if (race.over && race.mode == MODE_RACE && !race.finished)
        race.mode = MODE_RESULTS;
    ay_out(8, 0);
    ay_out(9, 0);
    ay_out(10, 0);
    FRONT(panel_off);
    VIEW(view_off);
    shown = 0;
    ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, 9);
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_MAIN);
    load_group(GROUP_TEXTS);
    load_group(GROUP_RADIO);
    load_group(GROUP_FONT);
    load_group(GROUP_PANEL);
    load_group(GROUP_BACK);
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    VIEW(tiles_first);
    VIEW(road_first);
    sixty = sp_video_is_60hz();
    noise = ZXN_READ_REG(0x1F) | 0x100;
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_clip_set(0, 255, 0, 191);
    /* The tilemap over the sprites, over Layer 2. Sprite 0 is on top. */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_USL | 0x40);
    ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, 9);
    ZXN_NEXTREG(0x70, 0);                   /* Layer 2 256 x 192 */
    ZXN_NEXTREG(0x69, 0x80);                /* and on */
    sp_irq_im2_on((void *)(((uint16_t)vector_room + 31) & 0xFFE0), on_frame);
    race.mode = MODE_FREE;
    for (;;) {
        /* 0x76C4: from the qualifying laps, and after a false start, straight to the race. */
        if (race.mode == MODE_QUALIFY)
            race.mode = MODE_RACE;
        else {
            FRONT(menus);
            race.false_starts = 0;
        }
        noise ^= frames;
        if (!noise)
            noise = 1;
        race_run();
    }
}
