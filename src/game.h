#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "spooge.h"
#include "bank.h"
#include "rules/rules.h"

/* Banks and pages of the game. src/spooge.h has the ones of the start-up, and
 * gfx/pictures.json those of the original's data and pictures. */
#define BANK_VIEW 12            /* pages 24, 25 */
#define BANK_FRONT 13           /* pages 26, 27 */
#define BANK_RULES 16           /* pages 32, 33 */
#define BANK_SHADOW 17          /* pages 34 to 39: the second Layer 2 picture */
#define PAGE_CHEQUER 44         /* 44 to 46: the start line, 2 patterns of 48 rows of 256 */
#define PAGE_PLAIN 47           /* rows of the mirrors, and rows of one colour */
#define PAGE_ROAD 58            /* to 67: 96 rows of 768. They go over the pictures of group main */
#define PAGE_TILES 80           /* to 95: sprite tiles, 64 in each page */

/* The windows of the drawing: what is written, and what is read. */
#define TO 0x0000               /* MMU0 */
#define FROM 0x2000             /* MMU1 */

/* The original's memory from 0x4000 to 0xBFFF is in region main, and a page there
 * is a page here. */
#define ORIG_PAGE(a) ((uint8_t)(DATA_MAIN - 2 + (uint8_t)((a) >> 13)))

/* main.c */
extern volatile uint8_t frames;         /* counts the interrupts */
extern uint8_t sixty;                   /* 1: 60 pictures a second */
extern uint8_t shown;                   /* 0 or 1: the Layer 2 picture on the screen */
extern uint8_t part;                    /* of the way from the last pass to the next, 0 to 255 */
extern uint8_t since;                   /* 1/600 seconds since the last picture */
extern pic_t info;                      /* for pic_get, which wants it below 0xE000 */
void frame_wait(void);
void windows_back(void);

/* keys.c: the character of a key as the original's menus have it, or 0. */
uint8_t key_read(void);
#define KEY_DELETE 0x7F
#define KEY_ENTER 13
#define KEY_BREAK 0x1B
#define KEY_DOWN 6
#define KEY_UP 7
void input_read(void);                  /* race.input and race.digits */
uint8_t break_down(void);
uint8_t hold_down(void);

/* card.c: the nine saved championships, in a file beside the program. */
typedef struct {
    uint8_t used;               /* SAVED */
    char name[16];
    uint8_t points[9];          /* of each car, the player's is the last */
    uint8_t circuit;
    uint8_t distance;
} saved_t;
#define SAVED 0x5A
extern saved_t champion;                /* the championship of now */
extern saved_t slots[9];
uint8_t slots_read(void);               /* 0: done, or there is no file yet */
uint8_t slots_write(void);
extern uint8_t champion_on;             /* 0xC005 */

/* Bank rules. */
void *rules_setup(void);
void *rules_frame(void);
extern uint8_t pass_part;               /* of rules_part, 0 to 2 */
void *rules_part(void);
void *rules_hold(void);
void *rules_resume(void);

/* Bank view. */
void *tiles_first(void);                /* once: cuts the pictures into sprite tiles */
void *road_first(void);                 /* once, after it: the rows of the road */
void *view_first(void);                 /* for a race */
void *view_pass(void);                  /* after each pass */
void *view_draw(void);                  /* the hidden picture */
void *view_show(void);                  /* what must change with the flip */
void *view_off(void);
void *car_show(void);                   /* the player's car as a picture of a page, at car_x, car_y */
extern uint8_t car_x, car_y;

/* Bank front. */
void *menus(void);                      /* from the end of a race to the next: sets the mode, the circuit and the distance */
void *panel_first(void);
void *panel_draw(void);
void *panel_off(void);

#endif
