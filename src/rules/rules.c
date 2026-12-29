/* A race: its start, a pass, a frame, the course, the laps and the end. */
#ifndef HOST
#include "game.h"
#endif
#include "rules/rules.h"
#include "rules/inside.h"

static uint8_t rows_far[80];                /* 0x8440: as steps_row, for 80 steps */
static uint8_t started;

uint16_t orig_word(uint16_t a)
{
    uint8_t b[2];

    orig_take(a, b, 2);
    return b[0] | (uint16_t)b[1] << 8;
}

static uint8_t orig_byte(uint16_t a)
{
    uint8_t b;

    orig_take(a, &b, 1);
    return b;
}

/* 0x8230: a bend moves the rows, and so does the car's own place. A car in the
 * pit lane is `lane` further. */
static void edges(void)
{
    uint8_t n;
    uint8_t v = race.side + race.lane;
    int16_t by = race.lane ? v : (int8_t)v, at = 0;
    const int8_t *a = shifts[0], *b = shifts[1];

    for (n = 0; n != ROWS; ++n) {
        at += by;
        edge[n] = (int8_t)((at + 32) >> 6) + *a++ + *b++;
    }
}

/* 0x82A8: a bend starts at a row and gets wider with the square of the rows. */
static void curve(const bend_t *b)
{
    int8_t *to = b->shift;
    uint8_t n, rows = steps_row[b->from];
    uint8_t v;

    for (n = ROWS; n; --n) {
        v = 0;
        if (n > rows) {
            v = n - rows;
            v = b->deep ? (uint8_t)((uint16_t)v * v / b->deep) : 0xFF;
        }
        *to++ = b->left ? -v : v;
    }
}

/* 0x9274: at its nearest, a bend is longer for a car on its outer side. */
static uint8_t bend_nearest(const bend_t *b)
{
    uint8_t v = b->hold_first;

    race.drift = -race.drift;
    race.lane_step = 5;
    return b->left ? (race.side & 0x80 ? v : v >> 1) : race.side & 0x80 ? v >> 1 : v;
}

/* 0x9B8E: a bend comes nearer, stays for a time, then opens and goes. */
static void bend_step(bend_t *b)
{
    uint8_t v;

    if (--b->wait)
        return;
    b->wait = 1;
    if (race.pace == PACE_NONE)
        return;
    b->wait = (race.pace >> 1) + 1;
    if (b->deep == b->most) {
        if (b->from >= 2) {
            b->from -= 2;
            b->row = b->from;
            race.bend_by = 0;
            curve(b);
            return;
        }
        v = b->hold;
        if (v == b->hold_first)
            v = bend_nearest(b);
        if (--v) {
            b->hold = v;
            return;
        }
    }
    /* A fault: the wait of the first bend, also for the second. */
    race.bend[0].wait = (race.pace >> 1) + 1;
    if (b->row != 0xFF)
        ++b->row;
    v = b->deep + (b->deep >> 3);
    if (v < 200) {
        b->deep = v;
        if (race.bends != 0xFF) {
            race.bend_by = race.steer_size >> 1;
            wheel_place();
        }
    } else {
        v = b->from + 2;
        if (v >= 32)
            race.bends &= b->mask;
        else {
            b->from = v;
            if (v < 16 && race.bends != 0xFF && race.steer_size) {
                race.bend_by = race.steer_size - 1;
                wheel_place();
            }
        }
    }
    curve(b);
}

static void bends_step(void)
{
    uint8_t v = race.bends;

    if (v & 0x0F)
        bend_step(&race.bend[0]);
    if (v & 0xF0)
        bend_step(&race.bend[1]);
}

/* 0xA13A: a new bend, 32 steps in front. */
static void bend_new(uint8_t v)
{
    uint8_t n = (v & 7) >> 1, k = (race.bends & 0x0F) != 0;
    bend_t *b = &race.bend[k];

    race.tight[k] = 4 - n;
    b->most = b->deep = 20 * n;
    b->wait = 1;
    b->from = 31;
    b->hold = b->hold_first = v & 1 ? 20 : 8;
    b->left = v & 8 ? 0xFF : 0;
    race.drift = v & 8 ? 1 : -1;
    race.lane_step = 1;
    race.bends |= k ? 0xF0 : 0x0F;
}

static void sign_new(uint8_t v)
{
    race.sign_far = 31;
    race.sign_kind = (v & 7) - 3;
    race.sign_side = v & 8 ? 10 : -10;
    race.sign_on = 1;
}

/* 0xA08D: the next part of the course. The low half of its byte is a bend, the
 * high half a sign, the pit lane, or the start line's straight. */
static void course_step(void)
{
    const bend_t *b;
    uint8_t v;

    if (race.sign_on || race.line_on || race.pace == PACE_NONE)
        return;
    if (!(race.last & 0x0F)) {
        if (race.bends || --race.cell_wait)
            return;
        race.cell_wait = (race.pace >> 1) | (race.pace & 1);
        if (--race.cell_count)
            return;
    } else {
        if (race.bends) {
            if (race.bends == 0xFF)
                return;
            b = &race.bend[race.bends == 0xF0];
            if (b->most == b->deep || (course[race.at] & 0xF0) == 0x10)
                return;
        }
        race.cell_wait = (race.pace >> 1) + (race.pace & 1);
    }
    race.cell_count = ((uint8_t)-(uint8_t)(race.speed + 1) >> 3) + 1;
    race.last = v = course[race.at++];
    if (v == 0xFF) {
        race.at = 0;
        race.line_on = 0xFF;
        race.line_far = 39;
        return;
    }
    if (++race.cell >= race.cells)
        race.cell = 0;
    if (v & 0x0F)
        bend_new(v & 0x0F);
    v >>= 4;
    if (!v)
        return;
    if (v == 1) {
        race.pit_on = 0xFF;
        race.pit_far = 64;
        if (race.tyres < 3 && race.mode == MODE_RACE && race.laps < (uint8_t)(race.laps_all - 1))
            say(0xC43B);
        v = 5;
    } else if (v == 2) {
        race.pit_on = 0x80;
        race.pit_far = 64;
        if (race.mode == MODE_RACE)
            say_both(0xC218, orig_word(0xB539 + (race.position << 1)));
        return;
    }
    sign_new(v);
}

/* 0xB463 and 0xB483 */
void judge(void)
{
    uint8_t n = 0;

    say_dead(0xC0DF);
    if (race.laps < 3 || race.best >= race.qualify_max) {
        say_dead(0xC17C);
        say_dead(0xC2BD);
        race.mode = MODE_QUIT;
        race.dead = 0xFF;
        return;
    }
    while (n != 8 && race.best >= (uint8_t)(race.qualify_step + n))
        ++n;
    race.grid = n;
    race.position = n == 8 ? 8 : n | 1;
    say_both_dead(0xC111, orig_word(0xB4F2 + (n << 1)));
    race.dead = 0xFF;
}

/* 0xB554 */
static void finish(void)
{
    uint8_t n, v = race.position;

    say(0xC250);
    for (n = 0; n != CARS; ++n)
        if ((race.seen & (uint8_t)(1 << n)) && (uint8_t)cars[n].ahead < 9)
            --v;
    say_both(0xC25F, orig_word(0xB539 + (uint8_t)(v << 1)));
    race.dead = 0xFF;
    race.finished = 0xFF;
}

/* 0xB33E */
static void lap(void)
{
    uint8_t v, n;

    if (!++race.laps)
        return;
    v = race.laps;
    if (race.tyres >= race.boost)
        race.tyres -= race.boost;
    if (race.mode == MODE_QUALIFY) {
        if (v == 2)
            say(0xC09F);
        else if (v == 3)
            say(0xC0B4);
        else if (v == 4)
            say(0xC0CA);
        else if (v > 4)
            judge();
        return;
    }
    if (race.mode != MODE_RACE)
        return;
    if (v > race.laps_all) {
        finish();
        return;
    }
    v = race.laps_all - v;
    if (!v)
        say(0xC23F);
    else if (v < 5)
        say_both(orig_word(0xB54B + (uint8_t)((v - 1) << 1)), 0xC233);
    if (race.lane || !race.rival)
        return;
    if (race.rival != 0xFF) {
        if (race.seconds2 >= 90)
            return;
        race.rival_secs = race.seconds2;
        for (n = 0; !(race.rival >> n & 1); ++n)
            ;
        say_both(0xC406, orig_word(0xB2FE + (n << 1)));
    }
    race.rival = 0;
    race.seconds2 = 0;
    race.clock2 = 0;
    race.lights = 0xFF;
}

/* 0x98E4: over the start line, or into the pits. */
static void line(void)
{
    race.line_on = 0;
    lap();
    if (race.lane) {
        if (race.stop)
            return;
        if (!(race.mode & 0xF0))
            say(0xC423);
        else if (race.mode == MODE_RACE)
            race.dead = race.stop = 0xFF;
        return;
    }
    lap_time();
}

/* n less by `by`, or 0 */
static uint8_t nearer(uint8_t n, uint8_t by)
{
    return n <= by ? 0 : n - by;
}

/* 0x98B0: the stripes, and what comes nearer with them. */
static void phase_step(void)
{
    uint8_t by = 2, n, v;

    if (race.phase_wait) {
        if (--race.phase_wait)
            return;
        by = 1;
    }
    if (race.pace == PACE_NONE)
        return;
    race.phase_wait = race.pace >> 1;
    race.phase = (race.phase + by) & 3;
    if (by == 2)
        by = 4;
    if (race.pit_on) {
        v = nearer(race.pit_far, by);
        if (v)
            race.pit_far = v;
    }
    if (race.sign_on)
        for (n = race.slow < 5 ? 5 - race.slow : 1; n; --n)
            if (!--race.sign_far)
                race.sign_on = 0;
    if (!race.line_on)
        return;
    v = nearer(race.line_far, by);
    if (v)
        race.line_far = v;
    else
        line();
}

/* 0x8672: the pit lane is behind the car. */
static void pit_end(void)
{
    if (race.pit_on == 0x80 && race.pit_far < 34) {
        race.pit_on = 0;
        race.lane = 0;
    }
}

/* 0x8C96 and 0xB93C */
static void sign(void)
{
    uint8_t row;

    if (!race.sign_on)
        return;
    row = 48 - rows_far[race.sign_far];
    race.sign_x = lane_place(64 - rows_wide[row], race.sign_side, -edge[row]);
    if (race.sign_far >= 2 && race.sign_far < 8)
        crash(race.sign_side < 0 ? -0x4A : 0x4A, 0);
}

/* 0x8EFF */
static void start_false(void)
{
    if (!race.speed || !race.gear || race.dead)
        return;
    race.radio_time = 100;
    race.false_start = 0xFF;
    say(0xC1F7);
    if (++race.false_starts == 3)
        race.mode = MODE_RESULTS;
    else {
        say(0xC203);
        race.mode = MODE_QUALIFY;
    }
    race.dead = 0xFF;
}

/* 0x8E43: 30 seconds of red, 2 of green. */
static void start_step(void)
{
    uint8_t v = race.seconds2;

    if (race.false_start || race.mode != MODE_RACE || race.lights == 0xFF)
        return;
    if (v >= 32) {
        race.lights = 0xFF;
        race.radio_time = 100;
        return;
    }
    if (v >= 30)
        race.lights = 0x80;
    if (v != race.second_told) {
        race.second_told = v;
        if (!v)
            say_both(0xC1AB, 0xC1BD);
        else if (v == 10)
            say_both(0xC1B2, 0xC1BD);
        else if (v == 20)
            say_both(0xC1B9, 0xC1BD);
        else if (v <= 30 && v > 24) {
            race.radio_time = 16;
            say(orig_word(0x8EF1 + ((30 - v) << 1)));
        }
    }
    if (!race.lights)
        start_false();
}

/* 0x9ACD: a car that stands with its engine off. */
static void stand_step(void)
{
    if (!race.dead || race.revs || race.speed)
        return;
    if (race.stop) {
        if (!race.stop_left) {
            say_now(0xC45B);
            race.stop_left = (rnd() & 7) + 10;
            race.tyres = race.laps_all + (race.laps_all >> 1);
            gear_to(0);
        } else if (race.stop_left == 1) {
            race.dead = 0;
            race.stop = 0;
            race.stop_left = 0;
            engine_start();
            say(0xC478);
        }
        return;
    }
    engine_mute();
    if (race.lights && race.mode == MODE_QUALIFY && !race.judged) {
        race.judged = 0xFF;
        judge();
        if (race.mode == MODE_QUIT)
            say_dead(0xC2BD);
    }
    if (race.radio == 0xFF)
        race.over = 1;
}

static void pass_end(void)
{
    spin_step();
    start_step();
    course_step();
    gears();
    steer_keys();
    bends_step();
    steering();
    if ((uint8_t)race.note == 150) {        /* 0xAEB7: the engine stops */
        race.note = (race.note & 0xFF00) | 137;
        if (!race.stop && race.dead)
            engine_mute();
    }
    cars_behind();
    heat();
    stand_step();
}

/* A pass in three parts. With many cars near, a whole one is too long for one
 * picture. The original's interrupt also runs between the steps of a pass. */
void race_part(uint8_t n)
{
    if (n == 1) {
        cars_pass(4, CARS);
        return;
    }
    if (n == 2) {
        pass_end();
        return;
    }
    phase_step();
    edges();
    pit_end();
    sign();
    if (race.bang && !race.dead)
        engine_start();
    cars_pass(0, 4);
}

#ifdef HOST
void race_pass(void)
{
    race_part(0);
    race_part(1);
    race_part(2);
}
#endif

/* 0x8FD3: the horizon turns with a bend, by 4 pixels, or 8 in a fast tight one. */
static void far_turn(uint8_t k, uint8_t row)
{
    uint8_t slow, by = 1;

    if (--race.far_wait || race.pace == PACE_NONE)
        return;
    row >>= 2;
    slow = race.slow >> 1;
    if (!slow)
        slow = 1;
    if (race.tight[k] == 3) {
        if (slow != 1)
            --slow;
        else if (row)
            --row;
        else
            by = 2;
    }
    race.far_wait = race.far_moved = slow + row;
    race.horizon = (race.horizon + (race.bend[k].left ? by : -by)) & 0x7F;
}

/* 0x8F4B */
static void far_frame(void)
{
    uint8_t a = race.bend[0].row, b = race.bend[1].row, k;
    uint8_t still_a = race.bend[0].most == race.bend[0].deep, still_b = race.bend[1].most == race.bend[1].deep;

    if (!race.bends) {
        race.far_moved = 0;
        return;
    }
    if (race.hold)
        return;
    if (a < 10)
        k = 0;
    else if (b < 10)
        k = 1;
    else if (still_a && still_b)
        k = 2;
    else if (still_a)
        k = b < 30 ? 1 : 2;
    else if (still_b)
        k = a < 30 ? 0 : 2;
    else if (b < a)
        k = b < 30 ? 1 : 2;
    else
        k = a < 30 ? 0 : 2;
    if (k == 2) {
        race.far_moved = 0;
        race.push = 0;
    } else
        far_turn(k, k ? b : a);
}

/* 0x9859 */
static void clocks(void)
{
    if (race.hold)
        return;
    if (++race.clock2 == 50) {
        race.clock2 = 0;
        if (race.seconds2 != 0xFF)
            ++race.seconds2;
    }
    if (++race.clock != 50)
        return;
    race.clock = 0;
    fuel_second();
    if (race.seconds != 0xFF)
        ++race.seconds;
    if (race.stop && race.stop_left > 1)
        --race.stop_left;
}

void race_frame(void)
{
    gauges_frame();
    far_frame();
    radio_frame();
    clocks();
    if (race.gear_wait != 1)
        --race.gear_wait;
    race.keys = race.input;
    engine_frame();
}

void race_hold(void)
{
    race.hold = 0xFF;
    engine_mute();
    say_now(0xC000);
}

void race_resume(void)
{
    race.hold = 0;
    race.mute = 0;
    race.bang = 0;
    engine_start();
    radio_away();
}

/* 0x7B9D: what the circuit says. */
static void circuit_setup(void)
{
    uint8_t c = race.circuit, v;
    uint16_t a;

    v = race.mode == MODE_QUALIFY ? 30 : 195;
    if (race.mode == MODE_RACE && race.distance != 0xFF) {
        v = orig_byte(0x7B8D + c);
        if (race.distance != 5)
            v <<= race.distance == 10 ? 1 : 2;
    }
    race.tank = v;
    race.fuel = race.fuel_was = (uint16_t)v * 100;
    race.qualify_max = orig_byte(0x7B6D + c);
    race.qualify_step = orig_byte(0x7B7D + c);
    v = race.distance == 0xFF ? orig_byte(0x7ACC + c) : race.distance;
    race.laps_left = race.laps_all = v;
    race.tyres = v + (v >> 1);
    a = 0x7B2C + (c << 2);
    race.lap_metres = orig_word(a);
    race.lap_km = orig_byte(a + 2);
    race.lap_part = orig_byte(a + 3);
    orig_take(orig_word(0x7AAC + (c << 1)), course, sizeof course);
    for (v = 0; course[v] != 0xFF; ++v)
        ;
    race.cells = v;
    race.cell = v - 1;
    race.at = 0;
    race.track = (uint16_t)v << 5;
    race.line_far = orig_byte(0x7DC9 + race.grid);
}

static void tables(void)
{
    uint8_t n, b[28];

    orig_take(0xB01B, notes, sizeof notes);
    orig_take(0x89F8, pace_wait, 1);
    for (n = 0; n != PACES - 1; ++n) {
        orig_take(0x89FA + 9 * (uint16_t)n, b, 9);      /* compare, jump, two loads, return */
        pace_top[n] = b[1];
        pace_steps[n + 1] = b[5];
        pace_wait[n + 1] = b[7];
    }
    orig_take(0x8AA5, b, 4);
    pace_steps[PACES] = b[1];
    pace_wait[PACES] = b[3];
    orig_take(0x92A6, bend_force, sizeof bend_force);
    orig_take(0x881A, steer_ways, sizeof steer_ways);
    orig_take(0x83D4, steps_row, sizeof steps_row);
    orig_take(0x83F6, rows_wide, sizeof rows_wide);
    orig_take(0x8440, rows_far, sizeof rows_far);
    orig_take(0x976A, steps_size, sizeof steps_size);
    orig_take(0x978A, size_rows, sizeof size_rows);
    orig_take(0xA949, b, sizeof b);
    for (n = 0; n != 14; ++n)
        mirror_wide[n] = b[n << 1];
    race.radio = race.second_told = 0xFF;
    race.oil_wait = 20;
    race.water_wait = race.press_wait = race.heat_wait = 10;
    race.turbo_wait = race.steer_back = 5;
    race.radio_time = 100;
    race.mixer = 0x38;
    race.shape = 0x0C;
    race.lane_step = 1;
    race.push = race.slow = race.gear_wait = 1;
    race.fuel_part = 600;
    race.rival = 0xFF;
    race.bend[0].mask = 0xF0;
    race.bend[1].mask = 0x0F;
    race.bend[0].shift = shifts[0];
    race.bend[1].shift = shifts[1];
}

void race_setup(void)
{
    uint8_t n, k;

    if (!started) {
        started = 1;
        tables();
    }
    race.over = 0;
    if (race.mode == MODE_RACE) {
        race.lights = 0;
        race.side = race.grid & 1 ? -32 : 32;
        race.lane = 0;
    } else {
        race.side = 0x77;
        race.lights = 0xFF;
        race.lane = 26;
    }
    race.cell_wait = race.rev_wait = race.steer_key_wait = race.steer_wait = race.far_wait = 1;
    race.pit_far = 1;
    race.wheel = 3;
    race.steer = 8;
    race.pace = PACE_NONE;
    race.phase_wait = 0x80;
    race.laps = race.keys = race.far_moved = race.sign_on = race.bends = race.hold = race.speed = 0;
    race.spin = race.false_start = race.judged = race.empty = race.dead_told = race.finished = 0;
    race.cell_count = 31;
    for (n = 0; n != 2; ++n) {
        race.bend[n].wait = 1;
        race.bend[n].hold = race.bend[n].hold_first = 3;
        race.bend[n].from = 31;
        race.bend[n].row = race.bend[n].deep = race.bend[n].most = 32;
        for (k = 0; k != ROWS; ++k)
            shifts[n][k] = 0;
    }
    race.shakes = 15;
    race.empty_left = 150;
    race.line_on = race.pit_on = race.radio = race.best = race.best_c = 0xFF;
    race.note_low = 0xFF;
    gauges_first();
    circuit_setup();
    gauges();
    race.horizon = 0;
    edges();
    cars_first();
    cars_behind();
    race.revs = race.revs_was = race.gear = race.speed_part = 0;
    race.mute = race.radio_hold = race.seconds2 = race.clock2 = race.dead = 0;
    engine_revs(1);
    engine_start();
    for (n = 0; n != 44; ++n)
        radio_text[n] = ' ';
    if (race.mode == MODE_RACE)
        return;
    if (race.mode == MODE_QUALIFY) {
        say(0xC060);
        say(0xC088);
    } else {
        say(0xC010);
        say(0xC03A);
    }
}

#ifndef HOST
/* For sp_far16. */
void *rules_setup(void)
{
    race_setup();
    return 0;
}

void *rules_frame(void)
{
    race_frame();
    return 0;
}

void *rules_part(void)
{
    race_part(pass_part);
    return 0;
}

void *rules_hold(void)
{
    race_hold();
    return 0;
}

void *rules_resume(void)
{
    race_resume();
    return 0;
}
#endif
