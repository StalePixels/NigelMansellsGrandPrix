/* The state of a race, in main memory: every bank reads it. */
#include "rules/rules.h"
#include "rules/inside.h"

race_t race;
car_t cars[CARS];
int8_t edge[ROWS];
int8_t mirror_edge[14];
uint8_t radio_text[44];
/* Tables of the original that race_setup copies: inside.h. */
uint8_t notes[65];
uint8_t course[64];
uint8_t steps_row[34], rows_wide[74], steps_size[32], size_rows[9], mirror_wide[14];
int8_t shifts[2][ROWS];
uint8_t bend_force[16], steer_ways[8];
uint8_t pace_top[PACES], pace_steps[PACES + 1], pace_wait[PACES + 1];
