/* The eight other cars. */
#include "rules/rules.h"
#include "rules/inside.h"

#define SEEN(n) (race.seen & (uint8_t)(1 << (n)))

static uint8_t near_centre(void)
{
    return (uint8_t)race.side8 >= 0xF6 || (uint8_t)race.side8 < 10;
}

/* 0xB091: a lane at a row where 8 lanes are `wide`. */
int8_t lane_place(uint8_t wide, int8_t lane, int8_t centre)
{
    uint8_t v;

    if (!lane)
        return centre;
    v = (uint8_t)(((uint16_t)wide * (uint8_t)(lane < 0 ? -lane : lane)) >> 3);
    return centre + (int8_t)(lane < 0 ? -v : v);
}

/* The names of a car in the messages: 0xB2FE, 0xB453. */
static uint16_t name(uint8_t n)
{
    return orig_word(0xB2FE + (n << 1));
}

/* 0xB2AE and 0xB6D3: a step to the side, when there is room. */
static uint8_t lane_move(car_t *c, int8_t by, int8_t low, int8_t high)
{
    int8_t v = c->lane + by;

    if (v < low || v > high)
        return 0;
    c->lane = v;
    return 1;
}

/* 0xB26B */
static void lane_step(car_t *c, int8_t by)
{
    uint8_t at;
    int8_t v;

    if (--c->lane_wait)
        return;
    c->lane_wait = race.lane_step;
    at = (uint8_t)c->ahead;
    if (at < 12) {
        /* On the player's side, right behind: it brakes. */
        if (at < 8 && (c->lane ^ (int8_t)(race.side8 + 1)) >= 0)
            c->speed = race.speed - 10;
        if (near_centre())
            by = race.side8 < 0 ? 1 : -1;
    }
    if (!lane_move(c, by, -6, 6) || race.lane_step != 1)
        return;
    v = (int8_t)c->view + by;
    if (v >= 0 && v < 7)
        c->view = v;
}

/* 0xB520 */
static void position_told(void)
{
    say_both(0xC218, orig_word(0xB539 + (race.position << 1)));
}

/* 0xB504, 0xB514: a car of the same lap goes by. */
static void position_by(const car_t *c, uint8_t back)
{
    uint8_t v = (uint8_t)((uint16_t)c->total >> 8);

    if ((uint8_t)(v - 1) < 0xFE)
        return;
    v = race.position;
    if (back ? v >= 8 : !v)
        return;
    race.position = back ? v + 1 : v - 1;
    position_told();
}

/* 0xB197: its way since the last pass, in steps of the road. */
static void move(car_t *c, uint8_t n)
{
    uint8_t bit = 1 << n, at;
    uint16_t v;

    if (--c->wait) {
        if (SEEN(n) && race.drift && !c->dodge)
            lane_step(c, race.drift);
        return;
    }
    c->wait = c->gap;
    v = c->ahead + c->dir;
    if (v == race.track)
        v = 0;
    else if (v >> 8 == 0xFF)
        v = race.track - 1;
    c->ahead = v;
    if (!race.finished)
        c->total += c->dir;
    at = (uint8_t)v;
    if (v >> 8 || !at) {
        if (SEEN(n)) {
            if (race.mode == MODE_RACE) {
                say_both(0xC394, name(n));
                position_by(c, 0);
            }
            race.seen &= ~bit;
        }
    } else if (at == 1 || (at >= 28 && at < 32)) {
        if (!SEEN(n)) {
            if (race.mode == MODE_RACE) {
                say_both(at == 1 ? 0xC3AB : 0xC372, name(n));
                if (at == 1)
                    position_by(c, 1);
            }
            race.seen |= bit;
        }
    } else if (at < 28) {
        if (!c->dodge)
            lane_step(c, race.drift);
    } else {
        c->dodge = 0;
        race.seen &= ~bit;
    }
}

/* 0xB666: goes round the slower cars in front. */
static void pass_others(car_t *c, uint8_t n)
{
    car_t *o = cars;
    uint8_t k, d;

    for (k = 0; k != CARS; ++k, ++o) {
        if (!SEEN(k) || k == n || c->speed < o->speed)
            continue;
        if ((uint8_t)o->ahead < (uint8_t)c->ahead) {
            o->dodge = c->dodge = 0;
            continue;
        }
        d = (uint8_t)o->ahead - (uint8_t)c->ahead;
        if (d >= 12)
            continue;
        o->dodge = o->lane < 0 ? -1 : 1;
        c->dodge = -o->dodge;
        if ((c->dodge ^ race.side8) >= 0 && (uint8_t)c->ahead < 12) {
            c->speed = o->speed;
            o->dodge = c->dodge = 0;
        } else {
            d = o->speed + 20;
            if (d >= c->speed)
                c->speed = d;
        }
    }
    if (c->dodge)
        lane_move(c, c->dodge, -6, 6);
}

/* 0xB411: one stop for tyres, out of sight, in the second half. */
static void tyres(car_t *c, uint8_t n)
{
    if (c->stopped || SEEN(n) || race.pit_on || race.laps_all >> 1 >= c->laps)
        return;
    c->speed = 0;
    c->recover = 0;
    c->stopped = 0xFF;
    say_both(orig_word(0xB453 + (n << 1)), 0xC4D3);
}

/* 0xB3BB: it is over the line. The one that leads or follows gets a clock. */
static void lapped(car_t *c, uint8_t n)
{
    ++c->laps;
    if (race.lane || race.mode != MODE_RACE)
        return;
    tyres(c, n);
    if (race.rival) {
        if (race.rival == (uint8_t)(1 << n) || !race.laps || (uint8_t)(race.laps + 1) != c->laps)
            return;
        race.rival = 1 << n;
        race.seconds2 = 0;
        race.clock2 = 0;
        return;
    }
    if (race.laps >= 2) {
        if (race.laps != c->laps || race.seconds2 >= 90)
            return;
        race.rival_secs = race.seconds2;
        say_both(0xC3E7, name(n));
    }
    race.rival = 0xFF;
}

/* 0xB5C3: where it is on the course, and its speed there. */
static void drive(car_t *c, uint8_t n)
{
    uint8_t v = race.cell + (uint8_t)(c->ahead >> 5), next = c->cell + 1;

    if (v >= race.cells)
        v -= race.cells;
    if (v != c->cell && (v > c->cell || !v)) {
        if (next == race.cells || (v && next > race.cells)) {
            lapped(c, n);
            c->cell = 0;
        } else if (v)
            c->cell = next;
    }
    v = (course[c->cell] >> 1) & 3;
    if (v) {
        v = 4 - v;
        if (v != c->brake) {
            c->brake = v;
            c->brake_wait = 14;
        }
        if (c->brake_wait != 1) {
            --c->brake_wait;
            v = c->speed - c->brake;
            if (v >= 100)
                c->speed = v;
            return;
        }
    } else
        c->brake = 0;
    if (c->speed >= c->top || --c->recover)
        return;
    c->speed += ((uint8_t)(c->top - c->speed) >> 3) + 1;
    c->recover = 10;
}

/* 0xB592: how a bend turns a car at `at` steps. 3 is straight from behind. */
static uint8_t view_in(uint8_t at, const bend_t *b, uint8_t tight)
{
    if (at < b->from || b->from == 32)
        return 3;
    if (b->from >= 16 || b->row >= 8)
        --tight;
    return b->left ? 3 + tight : 3 - tight;
}

static void view_of(car_t *c)
{
    const bend_t *b = 0;
    uint8_t v = 3, k = race.bends != 0x0F, row, at = (uint8_t)c->ahead;
    int8_t x;

    if (race.bends && race.bend[k].deep < 100)
        b = &race.bend[k];
    if (b) {
        v = view_in(at, b, race.tight[k]);
        row = b->row;
    } else
        /* The original takes a number here that is left from another car. */
        row = 64 - rows_wide[48 - steps_row[at & 31]];
    if (v && v != 6 && row >= 16) {
        x = c->x;
        v += x < 0 ? (uint8_t)-x >> 5 : -(int8_t)(x >> 5);
    }
    c->view = v < 7 ? v : 6;
}

/* 0xB0C0 */
static void run(car_t *c, uint8_t n)
{
    uint8_t v;

    if (!race.false_start) {
        if (!race.lights)
            return;
        drive(c, n);
    }
    v = c->speed - race.speed;
    c->dir = !v ? 0 : c->speed >= race.speed ? 1 : -1;
    v = pace_of(c->speed >= race.speed ? v : (uint8_t)-v, &c->gap);
    v = (v & 0x7F) >> 2;
    race.side8 = (int8_t)race.side >> 3;
    c->gap = c->speed < c->top || !v ? v + 1 : v;
    if (SEEN(n)) {
        pass_others(c, n);
        view_of(c);
    }
    move(c, n);
}

/* 0xB05C: its place across the view, from the edges of the road. */
static void place(car_t *c, uint8_t n)
{
    uint8_t row;

    if (!SEEN(n))
        return;
    row = (uint8_t)c->ahead;
    row = 48 - steps_row[row] + (size_rows[steps_size[row & 31]] >> 1);
    c->x = lane_place(64 - rows_wide[row], c->lane, -edge[row]);
}

/* 0xB877 */
static void meet(car_t *c, uint8_t n)
{
    if (SEEN(n) && near_centre() && !race.lane && !race.slip && (uint8_t)c->ahead < 12)
        crash(c->x, c);
}

void cars_pass(uint8_t n, uint8_t end)
{
    car_t *c = cars + n;

    for (; n != end; ++n, ++c) {
        meet(c, n);
        run(c, n);
        place(c, n);
    }
}

/* 0xB30E */
static void behind_told(car_t *c, uint8_t at, uint8_t n)
{
    if (at >= 10 || c->dir != 1) {
        c->told = 0;
        return;
    }
    if (!race.lights || race.mode != MODE_RACE || c->told)
        return;
    c->told = 0xFF;
    say_both(0xC3CA, name(n));
}

/* 0xAB86: a car behind the player goes round the others, and the player. */
static void behind_others(car_t *c, uint8_t n)
{
    car_t *o = cars;
    uint8_t k;

    for (k = 0; k != CARS; ++k, ++o) {
        /* The original compares the speed here, not the distance: a fault. */
        if (k == n || c->speed < o->speed || race.track < o->ahead || c->speed >= 29)
            continue;
        if ((uint8_t)o->ahead < (uint8_t)c->ahead) {
            o->dodge = c->dodge = 0;
            continue;
        }
        if ((uint8_t)((uint8_t)o->ahead - (uint8_t)c->ahead) >= 8)
            continue;
        o->dodge = o->lane < 0 ? -1 : 1;
        c->dodge = -o->dodge;
        if ((c->dodge ^ race.side8) < 0 || (uint8_t)c->ahead < 0xF4)
            continue;
        c->speed = o->speed;
        c->dodge = o->dodge;
    }
    if (!c->dodge)
        return;
    if ((c->dodge ^ race.side8) < 0)
        lane_move(c, c->dodge, -6, 6);
    else
        c->speed = race.speed;
}

/* 0xAB46 */
static void behind_lane(car_t *c, uint8_t at)
{
    int8_t by = race.drift;

    if (c->dodge)
        return;
    if (at < 16) {
        by = race.side8 < 0 ? 1 : -1;
        if (at < 8 && (c->lane ^ by) >= 0)
            by <<= 1;
    }
    lane_move(c, by, -5, 5);
}

/* 0xAA2E: the cars in the mirrors. */
void cars_behind(void)
{
    uint8_t n, at;
    int16_t v = 0;
    uint16_t gap;
    int8_t by = (int8_t)race.side >> 1;
    car_t *c = cars;

    for (n = 0; n != 14; ++n) {
        v += by;
        mirror_edge[n] = (int8_t)((v + 8) >> 4);
    }
    for (n = 0; n != CARS; ++n, ++c) {
        race.mirror[n] = 0xFF;
        gap = race.track - c->ahead;
        if (gap >= 32)
            continue;
        at = (uint8_t)gap;
        behind_told(c, at, n);
        race.side8 = (int8_t)race.side >> 3;
        if (c->speed) {
            behind_others(c, n);
            behind_lane(c, at);
        }
        race.mirror[n] = at;
        at >>= 1;
        if (at)
            --at;
        at = at < 13 ? 13 - at : 0;
        c->x = lane_place(32 - mirror_wide[at], c->lane, -mirror_edge[at]);
    }
}

/* 0x7C82 and 0x7D01: the grid. In practice the cars are anywhere. */
void cars_first(void)
{
    uint8_t n, v;
    uint8_t row[8], tops[8];
    int16_t at;
    int8_t face = ((int8_t)race.side >> 5) | 1;
    car_t *c = cars;

    orig_take(0x7DD3 + ((uint16_t)race.grid << 3), row, 8);
    orig_take(0x7CF9, tops, 8);
    for (n = 0; n != CARS; ++n, ++c) {
        v = row[n];
        c->lane = v & 0x80 ? -4 : 5;
        at = v & 0x40 ? (int8_t)(v | 0x80) : v & 0x1F;
        c->ahead = at < 0 ? race.track + at : at;
        c->top = tops[rnd() & 7];
    }
    for (n = 0, c = cars; n != CARS; ++n, ++c) {
        if (race.mode != MODE_RACE) {
            v = rnd() | 0x20;
            c->ahead = v | (uint16_t)(v & 3) << 8;
        }
        c->view = (c->lane ^ face) < 0 ? face + 3 : 3;
        c->dodge = 0;
        c->wait = 1;
        c->dir = 1;
        c->speed = 0;
        c->gap = 0;
        c->x = 0;
        c->told = c->brake = c->brake_wait = 0;
        c->recover = 7;
        c->lane_wait = 3;
        c->laps = 0;
        /* The original means this to be the place on the grid. Its panel goes over it. */
        c->total = 0;
        c->cell = race.cell;
        c->stopped = 0;
        if (race.mode != MODE_RACE)
            c->speed = c->top;
        else if (c->ahead >> 8)
            race.seen &= ~(1 << n);
        else
            race.seen |= 1 << n;
    }
}
