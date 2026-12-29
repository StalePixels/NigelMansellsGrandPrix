#ifndef INSIDE_H
#define INSIDE_H

#include "rules/rules.h"

/* Inside the bank rules. */

/* Tables of the original, that race_setup copies. */
extern uint8_t notes[65];                   /* 0xB01B: by the revs / 2 */
extern uint8_t course[64];                  /* the bytes of the circuit */
/* 0x83D4, 0x83F6, 0x976A, 0x978A and 0xA949: rows and sizes by the steps in front. */
extern uint8_t steps_row[34], rows_wide[74], steps_size[32], size_rows[9], mirror_wide[14];
/* 0x89F2: for each range of the speed, from 1 on, its end, the passes and the time. The
 * original has them as numbers in its code. Entry 0 is for a car that stands. */
#define PACES 20
extern uint8_t pace_top[PACES], pace_steps[PACES + 1], pace_wait[PACES + 1];
extern uint8_t bend_force[16];              /* 0x92A6: by the rows to the bend */
extern uint8_t steer_ways[8];               /* 0x881A: the way across for each place of the wheel */
extern int8_t shifts[2][ROWS];              /* 0x4200, 0x4300: what each bend moves a row */
uint16_t orig_word(uint16_t a);

/* radio.c. A message is its address in bank 6 of the original. */
void radio_frame(void);
void radio_away(void);
void say(uint16_t a);                       /* not when the engine is off */
void say_dead(uint16_t a);
void say_both(uint16_t a, uint16_t b);
void say_both_dead(uint16_t a, uint16_t b);
void say_now(uint16_t a);
void engine_mute(void);
void engine_start(void);
void engine_frame(void);
void engine_revs(uint8_t falls);
void engine_bang(void);

/* player.c */
#define PACE_NONE 0x80
uint8_t pace_of(uint8_t speed, uint8_t *slow);
void steering(void);
void gears(void);
void steer_keys(void);
void revs_down(void);
void engine_hurt(void);
void wheel_place(void);
void gear_to(uint8_t gear);
void spin_step(void);
uint8_t crash(int8_t x, car_t *c);

/* fuel.c */
void gauges(void);
void gauges_frame(void);
void gauges_first(void);
void fuel_second(void);
void consumption(void);
void lap_time(void);
void heat(void);

/* others.c */
void cars_first(void);
void cars_pass(uint8_t n, uint8_t end);     /* the cars from n to the one before `end` */
void cars_behind(void);

/* rules.c */
void judge(void);
int8_t lane_place(uint8_t wide, int8_t lane, int8_t centre);

#endif
