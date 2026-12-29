#ifndef VIEW_H
#define VIEW_H

#include "game.h"
#include "mem/mem.h"

/* Inside the bank view. The picture is made of the state after the last pass and
 * the one before it: `part` says how far it is from the one to the other. */

#define LINES 48                /* rows of the road, from the horizon */
#define TOP 32                  /* the screen's line of the first */
#define FRAMES 14               /* rows of a mirror, 13 of them seen */

typedef struct {
    int8_t edge[LINES];         /* road_make takes both arrays as one */
    int8_t mirror[FRAMES];
    uint8_t line_on, line_far;
    uint8_t pit_on, pit_far;
    uint8_t sign_on, sign_far;
} state_t;
extern state_t was, now;
extern pic_t dash_pic, back_pic, mirror_pic;
extern uint8_t things_order[CARS];         /* the cars in the view, the nearest first */

extern uint8_t base;                        /* the first page of the hidden picture */
extern int16_t way[LINES + FRAMES];         /* the road's middle in each row is 128 less this. Then the mirrors, at twice their way */
extern uint8_t travel;                      /* 128 is a light stripe and a dark one */
extern uint8_t depth[LINES];
extern uint8_t rows_near[80];               /* 0x8440 */
extern uint8_t rows_lane[65];               /* 0x8490 */

/* Copies `len` bytes, 1 to 256, with the zxnDMA. dma_ready comes first, once in a picture. */
void dma_ready(void);
void dma_copy(uint16_t from, uint16_t to, uint16_t len) __z88dk_callee __preserves_regs(iyl,iyh);
int16_t between(int16_t a, int16_t b);      /* by `part` */
uint8_t *line_at(uint8_t y);                /* maps the hidden picture's line at TO */

/* road.c */
void road_make(void);
void road_draw(void);
void horizon_draw(void);
void mirrors_draw(void);
void road_colours(void);

/* dash.c */
void dash_first(void);
void dash_draw(void);

/* tiles.c */
typedef struct {
    uint8_t w, h;               /* pixels */
    uint8_t across, down;       /* tiles */
    uint16_t first;             /* tile */
    uint8_t left;               /* from the thing's place to its left edge */
} shape_t;
#define HEIGHTS 20              /* 2 to 21 */
extern shape_t car_shape_room[7 * HEIGHTS], sign_shape_room[5 * HEIGHTS], own_shape_room[14], lamp_shape_room[1];
extern shape_t *car_shape, *sign_shape, *own_shape, *lamp_shape;

/* things.c */
void things_first(void);
void things_make(void);
void things_send(void);

#endif
