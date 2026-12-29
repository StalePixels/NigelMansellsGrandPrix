/* Runs a race twice, with the original's code in a small Z80 and with src/rules, and compares their state after
 * each pass. Both get the same keys, the same random numbers and the same count of interrupts between two passes.
 *
 * STYLE is a way to drive, and 10 more for a race with no spins.
 *     host MEMORY MODE CIRCUIT DISTANCE GRID SEED PASSES STYLE
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../z80.h"
#include "rules/rules.h"

static uint8_t bank[8][16384];
static uint8_t image[65536];                /* bank 0, before anything ran */
static int at_c000;
static uint8_t randoms[4096];
static int random_n, random_at;
static uint32_t seed;
static uint8_t keys, digits;

static uint8_t dice(void)
{
    seed = seed * 1103515245u + 12345u;
    return seed >> 16 & 127;
}

/* The sounds of both, as register and value. */
static uint16_t ay[2][1 << 14];
static int ay_n[2];
static uint8_t ay_register;

uint8_t rnd(void)
{
    if (random_at == random_n) {
        ++random_at;
        return 0;
    }
    return randoms[random_at++];
}
void ay_out(uint8_t r, uint8_t v) { ay[1][ay_n[1]++ & 0x3FFF] = r << 8 | v; }
void orig_take(uint16_t a, void *to, uint16_t n) { memcpy(to, image + a, n); }
uint8_t radio_byte(uint16_t a) { return bank[6][a & 0x3FFF]; }

static uint8_t in(uint16_t port)
{
    uint8_t v = 0xFF, h = port >> 8;
    if ((port & 0xFF) == 0x1F) return 0xFF;
    if (h == 0xDF) { if (keys & IN_LEFT) v &= ~2; if (keys & IN_RIGHT) v &= ~1; }
    if (h == 0xFD && keys & IN_GAS) v &= ~1;
    if (h == 0xFE && keys & IN_BRAKE) v &= ~2;
    if (h == 0x7F && keys & IN_GEAR) v &= ~4;
    if (h == 0xF7) v &= ~digits;
    return v;
}
static void out(uint16_t port, uint8_t v)
{
    if (port == 0xFFFD) ay_register = v;
    else if (port == 0xBFFD) ay[0][ay_n[0]++ & 0x3FFF] = ay_register << 8 | v;
    else if (port == 0x7FFD && (v & 7) != at_c000) {
        memcpy(bank[at_c000], z.m + 0xC000, 16384);
        at_c000 = v & 7;
        memcpy(z.m + 0xC000, bank[at_c000], 16384);
    }
}
static void step(void)
{
    if (z.m[z.pc] == 0xED && z.m[(uint16_t)(z.pc + 1)] == 0x5F) {
        z.a = randoms[random_n++] = dice();
        z.f = (z.f & 1) | (z.a ? 0 : 64);
        z.pc += 2;
        return;
    }
    z80_step();
}
static int until(uint16_t a, uint16_t b, long limit)
{
    do step(); while (z.pc != a && z.pc != b && --limit);
    return limit > 0;
}
static void call(uint16_t a)
{
    push_pc:
    z.sp -= 2;
    z.m[z.sp] = 8, z.m[z.sp + 1] = 0;
    z.pc = a;
    long n = 4000000;
    while (z.pc != 8 && --n) step();
    if (!n) { printf("the original does not return from %04x\n", a); exit(2); }
    (void)&&push_pc;
}

static int bad, shown_bad;
static int pass;
static void same(const char *what, int n, int original, int ours)
{
    if (original == ours) return;
    ++bad;
    if (++shown_bad < 40) printf("pass %d: %s %d is %d (%x), ours %d (%x)\n", pass, what, n, original, original, ours, ours);
}
#define B(a, f) same(#f, 0, z.m[a], (uint8_t)race.f)
#define W(a, f) same(#f, 0, z.m[a] | z.m[a + 1] << 8, race.f)

static void compare(void)
{
    int n;
    B(0x801D, mode); B(0x8EFD, false_starts); B(0xB553, finished); B(0xB33B, laps); B(0x801C, laps_left);
    B(0xB33D, tyres); B(0x8B39, dead); B(0x9B68, judged); W(0xB05A, track); B(0xA08C, cell); B(0xA089, last);
    B(0x9971, cell_wait); B(0x9972, cell_count); B(0x84D1, line_on); B(0x84D2, line_far); B(0x852D, pit_on);
    B(0x852E, pit_far); B(0x997A, bends); B(0x994A, phase); B(0x9995, phase_wait); B(0x8C57, sign_on);
    B(0x9057, horizon); B(0x9979, far_wait); B(0x9991, far_moved); B(0xB058, drift); B(0x7E1B, lane_step);
    B(0x9999, keys); B(0x9970, side); B(0x8763, lane); B(0x9975, steer); B(0x9976, steer_wait);
    B(0x9977, steer_by); B(0x9978, steer_key_wait); B(0x9C44, steer_back); B(0x8760, wheel); B(0x875D, slip);
    B(0x8761, revs); B(0x9996, rev_wait); B(0x8822, gear); B(0x8823, gear_wait); B(0x8B3B, shifting);
    B(0x9994, speed); B(0x9993, pace); B(0x8762, slow); B(0x9EAB, boost); B(0x9452, spin);
    B(0x996E, clock); B(0x996F, seconds); B(0x988D, clock2); B(0x7FD9, seconds2); B(0x8E1C, lights);
    B(0x8EFE, false_start); B(0xA28E, stop); B(0x9B15, stop_left); W(0x80D1, fuel); W(0x80CF, use);
    W(0x80D6, fuel_part); B(0x80CD, empty); B(0x80CE, empty_left); W(0x822C, range); W(0x822E, to_go);
    B(0x9D55, oil); B(0x9D9C, press); B(0x9E05, water); B(0x9E4C, turbo); B(0x9EA9, boost_bar);
    B(0x9D1E, fuel_bar); B(0x9D1D, running); B(0x9FA3, heat_wait); B(0xA02D, heat_told); B(0xB057, seen);
    B(0x7FD8, rival); B(0xB866, rival_secs); B(0x7FDA, best_c); B(0x7FDB, best); B(0xB868, radio);
    B(0xB869, radio_next); B(0xB86A, radio_cells); B(0xB86B, radio_left); B(0xB86C, radio_hold); W(0xB86F, say);
    B(0xB000, note_low); W(0xAFF9, note_to); W(0xAFFB, note); B(0xAFFD, mute); B(0xAFFF, note_wait); B(0xAEEB, bang);
    if (z.m[0x9452]) { B(0x944F, spin_at); B(0x9450, spin_by); B(0x9451, spin_wait); B(0x920F, spin_left); }
    if (z.m[0x801D] == 0xFF) B(0xB538, position);
    if (z.m[0xB33B] > 1 && !race.lane) { B(0x8078, mean); B(0x8077, mean_c); }
    if (z.m[0x8C57]) { B(0x50F8, sign_far); B(0x50F9, sign_kind); B(0x50FC, sign_x); }
    for (n = 0; n != 2; ++n)
        if (z.m[0x997A] & (n ? 0xF0 : 0x0F)) {
            const uint8_t *p = z.m + (n ? 0x9986 : 0x997B);
            const bend_t *b = &race.bend[n];
            same("bend from", n, p[0], b->from); same("bend most", n, p[1], b->most); same("bend deep", n, p[2], b->deep);
            same("bend left", n, p[3], b->left); same("bend wait", n, p[4], b->wait); same("bend row", n, p[6], b->row);
            same("bend hold", n, p[5], b->hold);
        }
    for (n = 0; n != 60; ++n) same("edge", n, z.m[0x4100 + n], (uint8_t)edge[n]);
    for (n = 0; n != 14; ++n) same("mirror edge", n, z.m[0xA965 + n], (uint8_t)mirror_edge[n]);
    for (n = 0; n != 8; ++n) {
        const uint8_t *p = z.m + 0x50E0 + 256 * n;
        car_t *c = &cars[n];
        same("car ahead", n, p[0] | p[1] << 8, c->ahead); same("car lane", n, p[3], (uint8_t)c->lane);
        same("car dodge", n, p[4], (uint8_t)c->dodge); same("car wait", n, p[5], c->wait); same("car dir", n, p[6], (uint8_t)c->dir);
        same("car speed", n, p[7], c->speed); if (race.mirror[n] < 30 || race.mirror[n] == 0xFF) same("car x", n, p[9], (uint8_t)c->x); same("car told", n, p[10], c->told);
        same("car recover", n, p[15], c->recover); same("car laps", n, p[18], c->laps); same("car cell", n, p[19], c->cell);
        same("car total", n, p[20] | p[21] << 8, (uint16_t)c->total); same("car top", n, p[16], c->top);
        same("car lane wait", n, p[17], c->lane_wait); same("car stopped", n, p[22], c->stopped);
        if (race.mirror[n] != 0xFF && race.mirror[n] >= 30) c->x = p[9];   /* the original reads before its table */
        if (getenv("CAR") && bad) printf("car %d: ahead %d lane %d x %d mirror %d seen %d\n", n, c->ahead, c->lane, c->x, race.mirror[n], race.seen >> n & 1);
        c->view = p[2];             /* only the look, and the original's is not its own */
    }
    if (ay_n[0] != ay_n[1]) same("sounds", 0, ay_n[0], ay_n[1]);
    for (n = 0; n != ay_n[0] && n != ay_n[1]; ++n) if (ay[0][n] != ay[1][n]) { same("sound", n, ay[0][n], ay[1][n]); break; }
    ay_n[0] = ay_n[1] = 0;
    if (random_at != random_n) same("random numbers", 0, random_n, random_at);
    random_at = random_n = 0;
}

/* Keys that drive. style 0: well. 1: at random. 2: well, and into the pits. 3: never brakes. */
static void drive(int style)
{
    static int hold;
    static uint8_t some;
    int want = 0, off = (int8_t)race.side;
    keys = digits = 0;
    if (style == 1) {
        if (!hold--) { some = dice() & 31; if (dice() < 90) some = (some | IN_GAS) & ~IN_BRAKE; hold = dice() & 15; }
        keys = some;
        if (dice() < 3) digits = 1 << (dice() & 3);
        return;
    }
    if (race.lights == 0 && race.mode == MODE_RACE) return;
    keys = IN_GAS;
    if (race.gear < 6 && race.revs > 92 && race.gear_wait == 1) keys |= IN_GEAR;
    if (!race.gear && race.revs > 40 && race.gear_wait == 1) keys |= IN_GEAR;
    if (race.gear > 1 && race.revs < 30 && race.gear_wait == 1) keys = IN_GEAR;
    if (race.dead) keys = 0;
    if (style != 3 && race.bends && race.speed > 150) keys &= ~IN_GAS;
    if (race.lane && race.pit_on == 0xFF && race.laps == 0) want = -1;
    if (style == 2 && race.pit_on == 0xFF && race.laps >= 2) { want = 1; if (race.speed > 60) keys = keys & ~IN_GAS; if (race.lane && race.speed > 90) keys |= IN_BRAKE; }
    else if (race.lane) want = -1;
    else if (off > 20) want = -1;
    else if (off < -20) want = 1;
    if (want > 0 && race.steer < 13) keys |= IN_RIGHT;
    if (want < 0 && race.steer > 3) keys |= IN_LEFT;
    if (dice() < 1) digits = 1 << (dice() & 3);
}

int main(int c, char **v)
{
    FILE *f = fopen(v[1], "rb");
    int passes = atoi(v[7]), style = atoi(v[8]) % 10, heal = atoi(v[8]) > 9, n, k;
    static int most_laps, spins, stops, seen_dead;
    if (c < 9 || !f || fread(bank, 16384, 8, f) != 8) return 2;
    fclose(f);
    memcpy(image + 0x4000, bank[5], 16384), memcpy(image + 0x8000, bank[2], 16384), memcpy(image + 0xC000, bank[0], 16384);
    memcpy(z.m, image, 65536);
    z80_in = in, z80_out = out;
    seed = atoi(v[6]) * 7919 + 1;
    race.mode = strtol(v[2], 0, 0), race.circuit = atoi(v[3]), race.distance = atoi(v[4]), race.grid = atoi(v[5]);
    z.m[0x801D] = race.mode, z.m[0x7849] = race.circuit, z.m[0x7B6C] = race.distance, z.m[0x784A] = race.grid;
    race.position = z.m[0xB538] = race.grid == 8 ? 8 : race.grid | 1;
    z.sp = 0xC000, z.pc = 0x76F4;
    if (!until(0x9A30, 0x76A4, 40000000)) { printf("no start: %04x\n", z.pc); return 2; }
    race_setup();
    compare();
    for (pass = 1; pass <= passes && !bad; ++pass) {
        for (n = 4 + (dice() & 1); n; --n) {
            drive(style);
            race.input = keys, race.digits = digits;
            uint16_t pc = z.pc;
            call(0x981E);
            z.pc = pc;
            race_frame();
        }
        z.pc = 0x9A30;
        k = until(0x9A30, 0x9AF9, 40000000);
        if (!k) { printf("pass %d: the original is lost at %04x\n", pass, z.pc); return 2; }
        race_pass();
        compare();
        if (heal && race.spin) {
            /* No spin: so that a race comes to its end. */
            race.spin = z.m[0x9452] = 0;
            if (!race.gear) race.gear = z.m[0x8822] = race.spin_gear;
            race.steer_by = z.m[0x9977] = 0;
        }
        most_laps = race.laps, spins += race.spin == 0xFF && race.spin_left == 19, stops += race.stop_left == 1, seen_dead |= race.dead;
        if (race.over || z.pc == 0x9AF9) { same("the end", 0, z.pc == 0x9AF9, race.over); ++pass; break; }
    }
    printf("%s: %d passes, %d laps, mode %02x, spins %d, stops %d, position %d, off %d\n", bad ? "DIFFERENT" : "equal", pass - 1, most_laps,
        race.mode, spins, stops, race.position, seen_dead != 0);
    return bad != 0;
}
