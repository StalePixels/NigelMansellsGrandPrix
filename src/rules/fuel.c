/* The fuel, the temperatures, and the numbers of the panel. */
#include "rules/rules.h"
#include "rules/inside.h"

/* 0x9F88: 2 more than n / by, in 8 bits. A fault of the original: its bars are
 * 2 steps higher. */
static uint8_t div_bar(uint16_t n, uint8_t by)
{
    uint8_t q = 0;

    if (n >= (uint16_t)by << 8)
        n %= (uint16_t)by << 8;
    for (; n >= by; n -= by)
        ++q;
    return q + 2;
}

/* A bar goes to its value by 1, and no lower than 10. */
static uint8_t bar_step(uint8_t bar, uint8_t to)
{
    if (bar < to)
        return bar + 1;
    return bar > to && bar > 10 ? bar - 1 : bar;
}

void gauges_first(void)
{
    race.heat_told = 0;
    race.running = race.boost = 1;
    race.oil = race.water = race.turbo = 10;
    race.boost_bar = 8;
    race.press = 20;
}

/* 0x9F2D: at each second, and once before the race. */
void gauges(void)
{
    race.fuel_bar = div_bar((uint16_t)div_bar(race.fuel, 100) * 36, race.tank);
    if (!--race.oil_wait) {
        race.oil_wait = 20;
        race.oil = bar_step(race.oil, race.revs / 3 + 1);
    }
    if (!--race.water_wait) {
        race.water_wait = 10;
        race.water = bar_step(race.water, race.revs / 3 + 1);
    }
    if (!--race.turbo_wait) {
        race.turbo_wait = race.keys & IN_GAS ? 5 : 10;
        race.turbo = bar_step(race.turbo, div_bar((uint16_t)race.boost_bar * race.revs, 110) + 3);
    }
}

/* 0x9D9F and 0x9EAC: at each frame. */
void gauges_frame(void)
{
    uint8_t v, off = race.dead && !race.stop;

    if (!--race.press_wait) {
        race.press_wait = 10;
        if (off)
            race.press = 1;
        else {
            v = ((uint8_t)(40 - race.oil) >> 1) + (race.revs >> 4) + 5;
            if (race.press < v)
                ++race.press;
            else if (race.press > v)
                --race.press;
        }
    }
    if (off) {
        race.boost_bar = 1;
        return;
    }
    v = race.digits;
    if (v) {
        race.boost = v & 1 ? 1 : v & 2 ? 2 : v & 4 ? 3 : 4;
        race.mixer = 0x37 + race.boost;
        ay_out(7, race.mixer);
    }
    race.boost_bar = (race.boost << 3) + (race.keys & IN_GAS ? 4 : 0);
}

/* 0x8054: n / by, and the hundredths. */
static uint8_t divide(uint16_t n, uint16_t by, uint8_t *part)
{
    uint8_t q = 0;

    for (; n >= by; n -= by)
        ++q;
    n *= 100;
    *part = 0;
    for (; n >= by; n -= by)
        ++*part;
    return q;
}

/* 0x8079: what the engine takes in a second. */
void consumption(void)
{
    uint16_t v, by = 1000;
    uint8_t n;

    race.use = 0;
    if (!race.dead) {
        v = (uint16_t)(uint8_t)(race.revs + 30) << 3;
        race.use = v;
        if (race.keys & IN_GAS)
            race.use += v;
        for (n = race.boost; n > 1; --n)
            race.use += v;
    }
    v = race.use;
    if (v > 650) {
        v >>= 1;
        by = 500;
    }
    race.rate = divide(v, by, &race.rate_c);
}

/* 0x8140: how far the fuel goes, from what the last lap took. `lap` is 1 after a
 * lap in a race: then also the way to the end. */
static void range_new(uint8_t lap)
{
    uint16_t took, left, way;
    uint8_t n;

    if (race.fuel < 100) {
        race.range = race.range_c = 0;
    } else {
        if (race.empty)
            return;
        took = race.fuel_was - race.fuel;
        race.fuel_was = race.fuel;
        if (!took)
            return;
        way = (uint16_t)divide(race.fuel, took, &n) * 100;
        way += n;                           /* laps, in hundredths */
        left = way * race.lap_km;
        n = (uint8_t)(way / 100);
        do
            left += race.lap_part;
        while (--n);
        race.range = left / 100;
        race.range_c = (uint8_t)(left % 100);
    }
    if (!lap || race.empty || race.mode != MODE_RACE)
        return;
    left = 0;
    if (--race.laps_left) {
        way = (uint16_t)race.lap_km * 100 + race.lap_part;
        for (n = race.laps_left; n; --n)
            left += way;
    }
    race.to_go = left / 100;
    race.to_go_c = (uint8_t)(left % 100);
    if (race.range < race.to_go)
        say(0xC278);
}

/* 0x80D8 */
void fuel_second(void)
{
    uint8_t whole, last = 0;
    uint16_t part = race.use;

    for (whole = 0; part >= 600; part -= 600)
        ++whole;
    if (race.fuel >= whole) {
        race.fuel -= whole;
        if (race.fuel_part < part) {
            race.fuel_part += 600;
            last = !race.fuel;
            --race.fuel;
        }
        race.fuel_part -= part;
    } else
        last = 1;
    if (last || (race.fuel >> 8) == 0xFF) {
        race.fuel = 0;
        if (!race.empty) {
            race.empty = 0xFF;
            range_new(0);
            gauges();
            say(0xC292);
            return;
        }
    }
    if (race.empty)
        range_new(0);
    gauges();
}

/* 0x7FDC: the player is over the line. The first time only starts the clock. */
void lap_time(void)
{
    uint16_t fifths;
    uint8_t s = race.seconds, c = race.clock;

    race.seconds = race.clock = 0;
    if (race.laps == 1)
        return;
    race.lap_s = s;
    race.lap_c = c << 1;
    fifths = ((uint16_t)s << 2) + c / 10;
    race.mean = divide(race.lap_metres, fifths, &race.mean_c);
    range_new(1);
    ++race.lap_new;
    if (s < race.best || (s == race.best && race.lap_c <= race.best_c)) {
        race.best = s;
        race.best_c = race.lap_c;
    }
}

/* 0xA046: 33 to 40. A bar of 41 is not hot, a fault. */
static uint8_t is_hot(uint8_t bar)
{
    return (uint8_t)(40 - bar) < 8;
}

/* 0x9FA4: now and then the hot engine loses power, or its life. */
void heat(void)
{
    uint8_t c, hot;

    if (--race.heat_wait)
        return;
    race.heat_wait = 10;
    if (race.speed && race.press < 8) {
        hot = 15;
        c = 15;
    } else {
        hot = 0;
        if (is_hot(race.oil))
            hot = 8;
        if (is_hot(race.water))
            hot |= 4;
        if (is_hot(race.turbo))
            hot |= 2;
        if (is_hot(race.boost_bar))
            hot |= 1;
        c = rnd() & hot;
        if (!c) {
            race.heat_told = 0;
            return;
        }
    }
    if (c == 15) {
        /* The message of this end is never seen: the engine is off first. */
        race.dead = 0xFF;
        engine_hurt();
        return;
    }
    if (c == 1)
        return;
    if (race.heat_told)
        say_both(c & 8 ? 0xC2E1 : c & 4 ? 0xC2DA : 0xC2D3, 0xC2E6);
    race.heat_wait = 16 - c;
    if (!race.heat_told) {
        say_both(0xC2FB, 0xC317);
        race.heat_told = 0xFF;
    }
    engine_hurt();
}
