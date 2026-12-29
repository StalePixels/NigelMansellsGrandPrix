/* The player's car: gears, revs, steering, and the ways to lose the road. */
#include "rules/rules.h"
#include "rules/inside.h"

/* 0x89F2: passes for a step of the road, more when the car creeps, by the speed.
 * `slow` is the time that a sign needs. */
uint8_t pace_of(uint8_t speed, uint8_t *slow)
{
    uint8_t n = 0;

    if (!speed) {
        *slow = pace_wait[0];
        return PACE_NONE;
    }
    while (n != PACES - 1 && speed >= pace_top[n])
        ++n;
    ++n;
    *slow = pace_wait[n];
    return pace_steps[n];
}

/* 0x89BE */
static void speed_new(void)
{
    race.pace = pace_of(race.speed, &race.slow);
    consumption();
}

/* 0x8AAA: the speed of the revs in this gear. */
static void speed_of_revs(void)
{
    uint8_t by, q, r;
    uint16_t v;

    if (!race.gear) {
        if (!race.speed)
            return;
        if (!--race.speed)
            race.phase_wait = 0x80;
        speed_new();
        return;
    }
    by = race.gear == 1 ? 2 : 3;
    v = (uint16_t)(uint8_t)(race.revs + 15) * race.gear;
    for (q = 0; v >= by; v -= by)
        ++q;
    race.speed = q - 5;
    r = rnd();
    race.speed_part = r < 100 ? r : r - 28;
}

/* 0x8808 */
void revs_down(void)
{
    --race.revs;
    speed_of_revs();
    speed_new();
    engine_revs(1);
}

/* 0x8B0A: no fuel, or an engine that is too hot. */
void engine_hurt(void)
{
    if (race.revs)
        revs_down();
    if (race.revs) {
        revs_down();
        return;
    }
    if (race.stop)
        return;
    race.running = 0;
    if (race.dead_told)
        return;
    race.dead = 0xFF;
    if (race.mode != MODE_RACE)
        return;
    race.dead_told = 0xFF;
    say_dead(0xC2AB);
}

/* A car that stood: all waits end in the next pass. */
static void waits_end(void)
{
    race.phase_wait = 1;
    race.bend[0].wait = race.bend[1].wait = 1;
    race.steer_wait = 1;
    race.far_wait = 1;
}

/* 0x8B5F: the clutch, and the revs that the new gear needs. */
void gear_to(uint8_t gear)
{
    uint8_t q;
    uint16_t v;

    race.gear = gear;
    race.gear_wait = 20;
    if (!gear)
        return;
    race.shifting = 0xFF;
    if (!race.gear_was) {
        waits_end();
        race.rev_to = race.revs >> 1;
        return;
    }
    v = (uint16_t)(uint8_t)(race.speed + 5) * (gear == 1 ? 2 : 3);
    for (q = 0; v >= gear; v -= gear)
        ++q;
    race.rev_to = q < 15 ? 0 : q - 15;
}

/* 0x8B3D */
static void gear_up(void)
{
    if (race.shifting || race.spin)
        return;
    race.gear_was = race.gear;
    gear_to(race.gear + 1);
}

/* 0x8B54 */
static void gear_down(void)
{
    if (!race.shifting && race.gear)
        gear_to(race.gear - 1);
}

/* 0x8BCE: the revs run to those of the new gear, all in one pass. */
static void gear_change(void)
{
    uint8_t v;

    while (race.revs != race.rev_to) {
        v = race.revs;
        if (race.rev_to < v) {
            if (--v != race.rev_to && --v != race.rev_to)
                --v;
            race.revs = v;
            engine_revs(1);
            race.note = race.note_to - 1;
        } else {
            if (++v < 110 && v != race.rev_to)
                ++v;
            if (v >= 110) {
                race.rev_to = race.revs;
                speed_of_revs();
                consumption();
                break;
            }
            race.revs = v;
            engine_revs(0);
            race.note = race.note_to + 1;
        }
        engine_frame();
    }
    race.shifting = 0;
}

/* 0x8941: the passes until the revs may change again. They are more in a high
 * gear, at high revs and against the wind. */
static void revs_wait(void)
{
    uint8_t n = race.revs < 90 ? 0 : (uint8_t)(race.revs - 90) >> 2, v, d;

    if (race.gear < 2) {
        race.rev_wait = 1;
        speed_new();
        return;
    }
    n += race.gear;
    if (!race.slip) {
        v = race.speed < 150 ? 0 : (uint8_t)(race.speed - 150) >> 3;
        if (race.pace == PACE_NONE)
            n = 1;
        else {
            d = race.pace >> 1;
            if (race.gear != 6)
                d >>= 1;
            if (race.gear < 5)
                d >>= 1;
            n += d + v;
            n = n <= 2 ? 1 : n - 2;
        }
    }
    n += 4 - (race.gear >> 1) - race.boost;
    if (!n)
        n = 1;
    else if (race.pit_on) {
        n >>= 1;
        if (!n)
            n = 1;
    }
    race.rev_wait = n;
    speed_new();
}

/* 0x8862: no gas and no gear, or the engine is off. */
static void coast(void)
{
    race.note_set = 0xFF;
    if (race.revs) {
        race.revs = race.revs < 3 ? 0 : race.revs - 3;
        speed_of_revs();
        engine_revs(1);
    } else {
        race.speed = 0;
        race.speed_part = 0;
        engine_revs(race.note_low);
    }
    revs_wait();
}

/* 0x8826 */
void gears(void)
{
    uint8_t n, v = race.keys;
    uint8_t ready;

    if (race.dead) {
        coast();
        return;
    }
    if (race.empty_left == 1)
        engine_hurt();
    race.note_set = 0;
    if (race.shifting) {
        gear_change();
        return;
    }
    ready = race.gear_wait == 1;
    if (v & IN_BRAKE) {
        if (ready && race.gear && (v & IN_GEAR))
            gear_down();
        else
            coast();
        return;
    }
    if (!(v & IN_GAS)) {
        if (!race.gear) {
            coast();
            return;
        }
        if (ready && (v & IN_GEAR)) {
            gear_down();
            return;
        }
        if (--race.rev_wait)
            return;
        race.rev_wait = race.gear + 1;
        if (!race.revs) {
            race.speed = 0;
            race.speed_part = 0;
            engine_revs(race.note_low);
            revs_wait();
            return;
        }
        --race.revs;
        speed_of_revs();
        engine_revs(1);
        speed_new();
        return;
    }
    if (race.gear != 6 && ready && (v & IN_GEAR)) {
        gear_up();
        return;
    }
    if (race.gear || !ready) {
        if (--race.rev_wait)
            return;
        /* The top speed is higher with more boost. */
        if (race.speed >= (uint8_t)(race.boost << 3) + 210) {
            n = race.revs < 90 ? 0 : (uint8_t)(race.revs - 90) >> 3;
            if (race.gear)
                race.rev_wait = race.gear - 1 + n;
            consumption();
            return;
        }
    }
    if (race.revs < 110) {
        race.revs_was = race.revs;
        race.revs += race.gear ? 2 : 4;
    }
    speed_of_revs();
    engine_revs(0);
    if (!race.gear) {
        race.rev_wait = 1;
        speed_new();
        return;
    }
    if (!race.revs_was)
        waits_end();
    revs_wait();
}

/* 0x9CF8: a shake of the wheel finds a last litre. */
static void shake(void)
{
    if (!race.empty || !race.shakes || --race.shakes)
        return;
    race.fuel = 100;
    race.fuel_part = 600;
    race.empty = 0;
    race.empty_left = 150;
}

/* 0x9C76 */
void wheel_place(void)
{
    uint8_t v = race.steer;

    v = v < 8 ? 7 - v : v - 8;
    race.steer_size = v >> 1;
    v = race.steer_size - race.bend_by;
    race.wheel = race.steer < 8 ? 3 - v : 3 + v;
}

/* 0x9C45 */
void steer_keys(void)
{
    uint8_t v;

    if (--race.steer_key_wait)
        return;
    race.steer_key_wait = 1;
    if (race.pace == PACE_NONE || race.spin)
        return;
    if (!race.pit_on && !race.bends)
        race.steer_key_wait = (race.pace >> 2) + 2;
    v = race.steer;
    if (race.keys & IN_RIGHT) {
        if (++v < 16) {
            if (v < 8) {
                ++v;
                shake();
            }
            race.steer = v;
        }
    } else if (race.keys & IN_LEFT) {
        if (v) {
            if (v >= 9) {
                --v;
                shake();
            }
            race.steer = v - 1;
        }
    } else if (!--race.steer_back) {
        race.steer_back = 3 - (race.steer_by >> 1) + race.pace;
        if (v < 8)
            ++race.steer;
        else if (v != 8)
            --race.steer;
    }
    wheel_place();
}

/* 0x9210: the wheels have no grip. The right keys in time end it. */
static void spin_hold(uint8_t wheel)
{
    if (!--race.spin_left) {
        if (race.dead)
            return;
        say(rnd() & 1 ? 0xC324 : 0xC33C);
        race.dead = 0xFF;
        if (race.mode == MODE_RACE)
            say_dead(0xC2AB);
        return;
    }
    if ((race.keys & (IN_GAS | IN_BRAKE)) || race.revs >= race.spin_revs)
        return;
    if (!(race.keys & (race.spin_by == 1 ? IN_RIGHT : IN_LEFT)) || race.spin_at != wheel)
        return;
    race.spin = 0;
    race.gear = race.spin_gear;
    race.steer_by = race.spin_steer;
}

/* 0x90E1: a bend carries the car to its outer side. */
static void bend_push(void)
{
    uint8_t k = race.bend[1].from < race.bend[0].from, wheel, d, v, side;
    const bend_t *b = &race.bend[k];

    if (b->from >= 16) {
        if (race.bend_by) {
            race.bend_by = 0;
            race.steer = 8;
            wheel_place();
        }
        return;
    }
    if (!race.far_moved || race.pace == PACE_NONE)
        return;
    v = bend_force[b->from] * (uint8_t)(race.tight[k] << 1);
    race.push = v / race.slow;
    side = race.side;
    if (b->left) {
        wheel = 6;
        d = 0xFF;
        v = side - race.push;
        if (!(side & 0x80) || v >= 0xA6)
            race.side = v;
    } else {
        wheel = 0;
        d = 1;
        v = side + race.push;
        if ((side & 0x80) || v < 0x5A)
            race.side = v;
    }
    if (race.spin) {
        spin_hold(wheel);
        return;
    }
    /* Too fast for the way that the wheels stand, with worn tyres: a spin. */
    if (race.speed < 100 || race.wheel != wheel)
        return;
    v = race.push >> 1;
    if (!(race.keys & (IN_GAS | IN_BRAKE)))
        v >>= 1;
    if (race.steer_by >= v)
        return;
    v -= race.steer_by;
    if (race.tyres >= v || ((race.side ^ d) & 0x80))
        return;
    race.spin = 0xFF;
    race.spin_wait = 5;
    race.spin_at = wheel;
    race.spin_by = d;
    race.spin_gear = race.gear;
    race.spin_revs = race.revs;
    race.spin_steer = race.steer_by;
    race.gear = 0;
    race.steer_by = 0;
    race.spin_left = 20;
}

/* 0x8764, less the bend: the car moves across the road, or into the pit lane. */
static void steer_step(void)
{
    uint8_t c, v, side = race.side;

    race.steer_wait = (race.pace >> 2) + 1;
    race.slip = 0;
    if (race.steer < 8) {
        race.steer_by = c = steer_ways[7 - race.steer];
        if (race.pit_on) {
            race.lane = race.lane < c ? 0 : race.lane - c;
            if (race.lane)
                return;
        }
        v = side - c;
        if (!(side & 0x80) || v >= 0x88)
            race.side = v;
    } else {
        race.steer_by = c = steer_ways[race.steer - 8];
        v = side + c;
        if (!(side & 0x80) && v >= 0x78) {
            if (race.pit_on) {
                v = race.lane + c;
                if (v < 30)
                    race.lane = v;
                return;
            }
        } else {
            race.side = v;
            if (race.pit_on)
                return;
        }
    }
    v = race.side & 0x80 ? -race.side : race.side;
    if (v < 70)
        return;
    race.slip = 2;                          /* on the grass */
    if (race.revs >= 10)
        revs_down();
}

void steering(void)
{
    if (race.pace == PACE_NONE || --race.steer_wait)
        return;
    /* 0x8AF5: the last drops */
    if (race.empty) {
        if (--race.empty_left) {
            if (!(rnd() & 0x2A & race.empty_left))
                engine_hurt();
        } else {
            race.empty_left = 1;
            engine_hurt();
        }
    }
    steer_step();
    bend_push();
}

/* 0x93BC: the pictures of a spin. */
void spin_step(void)
{
    if (!race.spin || race.pace == PACE_NONE || --race.spin_wait)
        return;
    race.spin_wait = race.pace;
    race.spin_at = (race.spin_at + race.spin_by) & 7;
}

/* 0xB926: another car that is near brakes in place of a crash. */
static uint8_t avoids(car_t *c)
{
    if (!c || (uint8_t)c->ahead >= 5)
        return 0;
    if (race.speed >= 10)
        c->speed = race.speed - 10;
    return 1;
}

static uint8_t knock(uint8_t right, car_t *c)
{
    if (avoids(c))
        return 0;
    if (right) {
        race.side += 10;
        race.steer = 15;
    } else {
        race.side -= 10;
        race.steer = 0;
    }
    if (race.revs >= 5)
        race.revs -= 5;
    engine_bang();
    return 1;
}

/* 0xB89D: the player meets a thing at x. c is a car, or 0 for a sign. */
uint8_t crash(int8_t x, car_t *c)
{
    uint8_t d = (uint8_t)x - race.side;

    if (d >= 3 && d < 10)
        return knock(0, c);
    if (d >= 3) {
        d = -d;
        if (d >= 3 && d < 10)
            return knock(1, c);
        if (d >= 3)
            return 0;
        d = 1;
    } else
        d = 0;
    if (!knock(d, c))
        return 0;
    race.spin = 0xFF;
    race.spin_wait = 1;
    race.spin_left = 20;
    if (race.steer < 8) {
        race.spin_at = 0;
        race.spin_by = 1;
    } else {
        race.spin_by = 0xFF;
        race.spin_at = 6;
    }
    engine_bang();
    return 1;
}
