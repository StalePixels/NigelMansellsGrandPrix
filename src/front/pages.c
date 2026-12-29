/* The menus, the championship and its tables. The texts and their places are
 * the original's: bank 1, from 0xC00F on. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "front/front.h"

#define NOBODY 8                /* the player's number in the tables, from 0 */

static uint8_t first_page = 1;

static uint8_t key_new(void)
{
    uint8_t k;

    while (key_read())
        frame_wait();
    while ((k = key_read()) == 0)
        frame_wait();
    return k;
}

static uint16_t text_word(uint16_t a)
{
    return text_byte(a) | (uint16_t)text_byte(a + 1) << 8;
}

/* 0xC572: the menu has a picture of the car. */
static void car(uint8_t on)
{
    if (on) {
        car_x = 88;
        car_y = 32;
    } else
        car_y = 192;
    sp_far16(car_show, SP_BANK16(BANK_VIEW));
}

/* 0xC017. Returns 1 to 6. */
static uint8_t main_menu(void)
{
    uint8_t row, k;
    uint16_t a;

    page_clear();
    a = say_at(0, 3, 0xC292, YELLOW);
    for (row = 8; row != 20; row += 2)
        a = say_at(row, 3, a, CYAN);
    a = say_at(21, 3, a, WHITE);
    a = say_at(22, 6, a, WHITE);
    say_at(2, 3, a, RED);
    car(1);
    do
        k = key_new();
    while (k > 6);
    car(0);
    return k;
}

static void arrow(uint8_t n, uint8_t on)
{
    row_clear(3 + n);
    if (on)
        put(3 + n, 9, '!', WHITE);
}

/* A line of the practice menu again, after its arrow changed. */
static void circuit_line(uint8_t n, uint8_t on)
{
    uint16_t a = 0xC5CA;
    uint8_t k = n;

    for (; k; --k)
        while (text_byte(a++))
            ;
    arrow(n, on);
    say_at(3 + n, 11, a, on ? WHITE : CYAN);
}

/* 0xD16C and 0xD235. Returns 1 when the player goes to a circuit. */
static uint8_t practice(void)
{
    static uint8_t at, k, wait, n;
    uint16_t a;

    page_clear();
    say_at(0, 6, 0xC5B4, YELLOW);
    for (n = 0; n != 16; ++n)
        circuit_line(n, n == 0);
    say_at(20, 0, 0xC656, WHITE);
    say_at(21, 5, 0xC676, WHITE);
    say_at(23, 4, 0xC6A4, WHITE);
    at = 0;
    k = key_new();
    wait = 11;
    for (;;) {
        if (k == 'M')
            return 0;
        if (k == KEY_ENTER)
            break;
        if (k == KEY_DOWN || k == KEY_UP) {
            circuit_line(at, 0);
            at = (k == KEY_DOWN ? at + 1 : at - 1) & 15;
            circuit_line(at, 1);
            for (n = wait; n && key_read() == k; --n)
                frame_wait();
            wait = 4;
        }
        if (key_read())
            k = key_read();
        else {
            wait = 11;
            k = key_new();
        }
    }
    race.circuit = at;
    page_clear();
    a = say_at(0, 0, text_word(0xCFA6 + (at << 1)), YELLOW);
    for (n = 4; n != 20; n += 4)
        a = say_at(n, 0, a, RED);
    say_at(20, 4, 0xC68B, WHITE);
    say_at(22, 4, 0xC6A4, WHITE);
    for (;;) {
        k = key_new();
        if (k == 'M')
            return 0;
        if (k == ' ')
            return 1;
    }
}

/* The name of a car's driver, from 0. */
static void driver(uint8_t row, uint8_t col, uint8_t n, uint8_t style)
{
    uint8_t k;

    say_at(row, col, text_word(0xD581 + (n << 1)), style);
    if (n == NOBODY)
        for (k = 0; k != 16; ++k)
            put(row, col + 3 + k, champion.name[k], style);
}

/* 0xC0F3: the player types a name. */
static void name_type(void)
{
    uint8_t n = 0, k;

    memset(champion.name, ' ', 16);
    for (;;) {
        row_clear(19);
        driver(19, 6, NOBODY, CYAN);
        /* The place of the next letter. */
        if (n < 16)
            put(19, 9 + n, '-', YELLOW);
        k = key_new();
        if (k == KEY_ENTER)
            return;
        if (k == KEY_DELETE) {
            if (n)
                champion.name[--n] = ' ';
        } else if (k >= ' ' && k < KEY_DELETE && n < 16)
            champion.name[n++] = k;
    }
}

/* 0xD2AA */
static void championship_first(uint8_t distance)
{
    uint8_t n;

    champion.distance = distance;
    champion.circuit = 0;
    memset(champion.points, 0, 9);
    champion_on = 0xFF;
    page_clear();
    say_at(0, 4, 0xCFC6, YELLOW);
    say_at(0, 13, 0xCFCE, YELLOW);
    for (n = 0; n != NOBODY; ++n)
        driver(3 + (n << 1), 6, n, CYAN);
    say_at(22, 4, 0xD0B2, WHITE);
    say_at(23, 6, 0xC676, WHITE);
    name_type();
}

/* The largest first. Equal ones stay in their order. */
static void sort(void)
{
    uint8_t n, k, o;
    uint16_t v;

    for (n = 8; n; --n)
        for (k = 0; k != n; ++k)
            if (value[k] < value[k + 1]) {
                v = value[k];
                value[k] = value[k + 1];
                value[k + 1] = v;
                o = order[k];
                order[k] = order[k + 1];
                order[k + 1] = o;
            }
}

static void table(uint8_t row, uint8_t count, uint8_t style)
{
    uint8_t n;
    uint16_t a = 0xD452;

    for (n = 0; n != count; ++n, ++row) {
        a = say_at(row, 0, a, style);
        driver(row, 5, order[n], style);
        number_at(row, 28, (uint8_t)value[n], style);
    }
}

/* 0xD68C: the championship's table, from row 10. */
static void standings(void)
{
    uint8_t n;

    say_at(10, 0, 0xD593, YELLOW);
    say_at(12, 0, 0xD431, RED);
    for (n = 0; n != 9; ++n) {
        order[n] = n;
        value[n] = champion.points[n];
    }
    sort();
    table(13, 9, MAGENTA);
    say_at(23, 4, 0xD5AD, WHITE);
    while (key_new() != ' ')
        ;
}

/* 0xD491 and 0xD643: the order of the race, and its points. */
static void results(void)
{
    uint8_t n;
    uint16_t a;

    for (n = 0; n != CARS; ++n) {
        order[n] = n;
        value[n] = (uint16_t)cars[n].total + 0x8000;
    }
    order[NOBODY] = NOBODY;
    value[NOBODY] = race.mode == MODE_RESULTS ? 0 : 0x8000;
    sort();
    for (n = 0; n != 9; ++n) {
        value[n] = n < 6 ? text_byte(0xD5C5 + n) : 0;
        champion.points[order[n]] += (uint8_t)value[n];
    }
    page_clear();
    a = text_word(0xCFA6 + (champion.circuit << 1));
    for (n = 0; text_byte(a + n); ++n)
        ;
    say_at(0, 0, a, YELLOW);
    say_at(0, n, 0xD427, YELLOW);
    say_at(2, 0, 0xD431, RED);
    table(3, 6, GREEN);
    standings();
}

/* The nine places on the card. Returns 0 to 8, or 9 for BREAK. */
static uint8_t slot_choose(uint16_t title)
{
    uint8_t k;
    uint16_t a;

    page_clear();
    if (text_byte(title + 32))              /* the title has two lines */
        row_clear(1);
    a = say_at(0, 0, title, YELLOW);
    a = say_at(8, 0, a, CYAN);
    say_at(14, 0, a, CYAN);
    slots_read();
    do
        k = key_new();
    while (k != KEY_BREAK && k > 9);
    return k == KEY_BREAK ? 9 : k - 1;
}

/* 0xD97D. Returns 1 when a championship goes on. */
static uint8_t restore(void)
{
    uint8_t n;

    for (;;) {
        n = slot_choose(0xD8CF);
        if (n == 9)
            return 0;
        if (slots[n].used == SAVED)
            break;
        say_at(20, 0, 0xD968, WHITE);
        say_at(22, 4, 0xD5AD, WHITE);
        while (key_new() != ' ')
            ;
    }
    champion = slots[n];
    champion_on = 0xFF;
    page_clear();
    standings();
    return 1;
}

/* 0xD7F7 */
static void save(void)
{
    uint8_t n, k;

    for (;;) {
        n = slot_choose(0xD6D3);
        if (n == 9)
            return;
        if (slots[n].used != SAVED)
            break;
        say_at(18, 0, 0xD796, WHITE);
        do
            k = key_new();
        while (k != KEY_ENTER && k != KEY_BREAK);
        if (k == KEY_ENTER)
            break;
    }
    slots[n] = champion;
    slots[n].used = SAVED;
    slots_write();
}

/* 0xD355: a circuit of the championship. Returns 0 for the main menu. */
static uint8_t circuit(void)
{
    uint8_t row, k;
    uint16_t a;

    for (;;) {
        page_clear();
        a = say_at(0, 0, text_word(0xCFA6 + (champion.circuit << 1)), YELLOW);
        for (row = 3; row != 15; row += 3)
            if (row == 9 && champion.distance != 0xFF) {
                say_at(row, 0, champion.distance == 5 ? 0xD105 : champion.distance == 10 ? 0xD126 : 0xD147, RED);
                while (text_byte(a++))
                    ;
            } else
                a = say_at(row, 0, a, RED);
        say_at(15, 6, 0xD0CB, CYAN);
        say_at(17, 6, 0xD0E0, CYAN);
        if (champion.circuit)
            say_at(19, 6, 0xD0F3, CYAN);
        say_at(22, 3, 0xC350, WHITE);
        say_at(23, 4, 0xC6A4, WHITE);
        k = key_new();
        if (k == 1 || k == 2) {
            race.mode = k == 1 ? MODE_PRACTICE : MODE_QUALIFY;
            race.circuit = champion.circuit;
            race.distance = champion.distance;
            return 1;
        }
        if (k == 3)
            save();
        if (k == 'M') {
            champion_on = 0;
            return 0;
        }
    }
}

void *menus(void)
{
    uint8_t n;

    if (first_page) {
        /* The title stays for a time. */
        first_page = 0;
        for (n = 200; n && !key_read(); --n)
            frame_wait();
    }
    page_clear();
    load_palette(SET_FRONT, RPC_SELECT_LAYER_2_PALETTE_0);
    if (race.mode == MODE_FREE)
        champion_on = 0;
    if (champion_on) {
        if ((race.mode & 0xF8) == 0xF8) {
            results();
            /* 0xD336: the next circuit. */
            if (++champion.circuit == 16)
                champion_on = 0;
        }
        if (champion_on && circuit())
            return 0;
    }
    for (;;) {
        n = main_menu();
        if (n == 1) {
            if (practice()) {
                race.mode = MODE_FREE;
                race.distance = 0xFF;
                return 0;
            }
            continue;
        }
        if (n == 6) {
            if (!restore())
                continue;
        } else
            championship_first(n == 2 ? 5 : n == 3 ? 10 : n == 4 ? 20 : 0xFF);
        if (circuit())
            return 0;
    }
}
