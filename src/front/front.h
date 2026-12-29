#ifndef FRONT_H
#define FRONT_H

#include "game.h"
#include "mem/mem.h"

/* Inside the bank front. */
#define CYAN 1
#define YELLOW 2
#define WHITE 3
#define RED 4
#define GREEN 5
#define MAGENTA 6

/* A byte of bank 1 of the original, 0xC000 to 0xDB4F. */
#define text_byte(a) sp_peek((a) - 0xC000, DATA_TEXTS)

extern uint8_t order[9];                   /* a table: the cars, and their points */
extern uint16_t value[9];
extern uint8_t radio_shown[42];

void put(uint8_t row, uint8_t col, char c, uint8_t style);
uint16_t say_at(uint8_t row, uint8_t col, uint16_t a, uint8_t style);
void number_at(uint8_t row, uint8_t col, uint8_t n, uint8_t style);
void row_clear(uint8_t row);
void page_clear(void);

#endif
