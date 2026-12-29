#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The rules of a race. docs/map.md describes them. The numbers in the comments
 * are the places of the original. No rule draws or reads the screen. */

/* race.mode, 0x801D */
#define MODE_FREE 0x00          /* practice from the first menu */
#define MODE_PRACTICE 0x0F      /* practice in a championship */
#define MODE_QUALIFY 0x80
#define MODE_QUIT 0xF0
#define MODE_RESULTS 0xF8       /* the race is over before its end */
#define MODE_RACE 0xFF

/* race.keys, 0x9999 */
#define IN_LEFT 1
#define IN_RIGHT 2
#define IN_GAS 4
#define IN_BRAKE 8
#define IN_GEAR 16
#define IN_RESUME 64
#define IN_HOLD 128

#define CARS 8
#define ROWS 60                 /* of the road's edges. 48 are in the view */

/* Another car, 0x50E0 and each 256 bytes. */
typedef struct {
    uint16_t ahead;             /* steps in front of the player, round the lap */
    uint8_t view;               /* 0 to 6 */
    int8_t lane;                /* -5 to 6 */
    int8_t dodge;
    uint8_t wait;
    int8_t dir;
    uint8_t speed;
    uint8_t gap;
    int8_t x;                   /* across the view, in 2 pixels, from the middle */
    uint8_t told;
    uint8_t brake, brake_wait;
    uint8_t recover;
    uint8_t top;
    uint8_t lane_wait;
    uint8_t laps;
    uint8_t cell;
    int16_t total;              /* steps in front in the whole race */
    uint8_t stopped;
} car_t;

/* A bend on its way to the player, 0x997B and 0x9986. */
typedef struct {
    uint8_t from;               /* rows up to its start */
    uint8_t most, deep;         /* its width, at the end and now */
    uint8_t left;               /* 0xFF for a bend to the left */
    uint8_t wait;
    uint8_t hold;
    uint8_t row;
    uint8_t hold_first;
    uint8_t mask;               /* the bit pattern of the other bend */
    int8_t *shift;              /* 60 rows, in 2 pixels */
} bend_t;

typedef struct {
    /* the race */
    uint8_t circuit;            /* 0x7849 */
    uint8_t grid;               /* 0x784A, 0 to 8 */
    uint8_t distance;           /* 0x7B6C: 5, 10, 20 or 255 */
    uint8_t mode;
    uint8_t false_starts;       /* 0x8EFD */
    uint8_t position;           /* 0xB538 */
    uint8_t finished;           /* 0xB553 */
    uint8_t laps;               /* 0xB33B */
    uint8_t laps_all;           /* 0xB33C */
    uint8_t laps_left;          /* 0x801C */
    uint8_t tyres;              /* 0xB33D */
    uint8_t dead;               /* 0x8B39: the engine is off */
    uint8_t dead_told;          /* 0x8B3A */
    uint8_t judged;             /* 0x9B68 */
    uint8_t qualify_max, qualify_step;      /* 0xB4B9, 0xB4B8 */
    uint16_t track;             /* 0xB05A: steps in a lap */
    uint8_t cells;              /* 0xB5C2 */
    uint16_t lap_metres;        /* 0x8018 */
    uint8_t lap_km, lap_part;   /* 0x801A, 0x801B */
    /* the course */
    uint8_t at;                 /* 0x9973 */
    uint8_t cell;               /* 0xA08C */
    uint8_t last;               /* 0xA089: the last byte of the course */
    uint8_t cell_wait, cell_count;          /* 0x9971, 0x9972 */
    uint8_t line_on, line_far;  /* 0x84D1, 0x84D2: the start line */
    uint8_t pit_on, pit_far;    /* 0x852D, 0x852E */
    uint8_t bends;              /* 0x997A: 0x0F and 0xF0 */
    uint8_t tight[2];           /* 0xA087 */
    bend_t bend[2];
    uint8_t phase, phase_wait;  /* 0x994A, 0x9995 */
    uint8_t sign_on;            /* 0x8C57 */
    uint8_t sign_far, sign_kind;            /* 0x50F8 */
    int8_t sign_side, sign_x;
    uint8_t horizon;            /* 0x9057: the horizon, 0 to 127 */
    uint8_t far_wait, far_moved;            /* 0x9979, 0x9991 */
    int8_t drift;               /* 0xB058 */
    uint8_t lane_step;          /* 0x7E1B */
    /* the car */
    uint8_t keys;
    uint8_t input, digits;      /* from the caller: the next keys, and a bit for each of 1 to 4 */
    uint8_t side;               /* 0x9970: across the road, signed */
    uint8_t lane;               /* 0x8763: how far in the pit lane */
    int8_t side8;               /* 0xB059 */
    uint8_t steer;              /* 0x9975, 0 to 15 */
    uint8_t steer_wait, steer_by, steer_key_wait, steer_back;       /* 0x9976 to 0x9978, 0x9C44 */
    uint8_t steer_size, wheel, bend_by;     /* 0x875F, 0x8760, 0x9C85 */
    uint8_t slip;               /* 0x875D */
    uint8_t push;               /* 0x9186 */
    uint8_t revs, revs_was;     /* 0x8761, 0x8825 */
    uint8_t rev_wait;           /* 0x9996 */
    uint8_t gear, gear_was, gear_wait;      /* 0x8822, 0x8B3C, 0x8823 */
    uint8_t shifting, rev_to;   /* 0x8B3B, 0x8824 */
    uint8_t speed, speed_part;  /* 0x9994, 0x7EDF */
    uint8_t pace, slow;         /* 0x9993, 0x8762 */
    uint8_t boost;              /* 0x9EAB, 1 to 4 */
    uint8_t spin;               /* 0x9452 */
    uint8_t spin_at, spin_by, spin_wait;    /* 0x944F to 0x9451 */
    uint8_t spin_gear, spin_revs, spin_steer, spin_left;            /* 0x920C to 0x920F */
    /* the clocks */
    uint8_t clock, seconds;     /* 0x996E, 0x996F */
    uint8_t clock2, seconds2;   /* 0x988D, 0x7FD9 */
    uint8_t hold;               /* 0x999A */
    /* the start */
    uint8_t lights;             /* 0x8E1C: 0 red, 0x80 green, 0xFF off */
    uint8_t false_start;        /* 0x8EFE */
    uint8_t second_told;        /* 0x8EA9 */
    /* the pits */
    uint8_t stop;               /* 0xA28E */
    uint8_t stop_left;          /* 0x9B15 */
    /* fuel, heat and oil */
    uint16_t fuel, fuel_was, use, fuel_part;                        /* 0x80D1, 0x80D3, 0x80CF, 0x80D6 */
    uint8_t tank;               /* 0x80D5 */
    uint8_t empty, empty_left, shakes;      /* 0x80CD, 0x80CE, 0x9CF7 */
    uint16_t range, to_go;      /* 0x822C, 0x822E: km */
    uint8_t range_c, to_go_c;   /* and 1/100 */
    uint8_t oil, oil_wait;      /* 0x9D55: temperature */
    uint8_t press, press_wait;  /* 0x9D9C */
    uint8_t water, water_wait;  /* 0x9E05 */
    uint8_t turbo, turbo_wait;  /* 0x9E4C */
    uint8_t boost_bar;          /* 0x9EA9 */
    uint8_t fuel_bar;           /* 0x9D1E */
    uint8_t running;            /* 0x9D1D */
    uint8_t heat_wait, heat_told;           /* 0x9FA3, 0xA02D */
    /* other cars */
    uint8_t seen;               /* 0xB057: a bit for each car in the view */
    uint8_t rival, rival_secs;  /* 0x7FD8, 0xB866 */
    /* the panel: laps are seconds and 1/100 */
    uint8_t lap_s, lap_c, mean, mean_c, best_c, best;               /* 0x8077, 0x7FDA */
    uint8_t lap_new;            /* counts the laps with a time */
    uint8_t rate, rate_c;       /* the consumption */
    /* the radio */
    uint8_t radio;              /* 0xB868 */
    uint8_t radio_next, radio_cells, radio_left, radio_hold;        /* 0xB869 to 0xB86C */
    uint8_t radio_two, radio_two_next;      /* 0xB86D, 0xB86E */
    uint16_t say, say_two, say_next, say_two_next;                  /* 0xB86F to 0xB875 */
    uint8_t radio_time;         /* 0xB79A */
    /* the engine's sound */
    uint8_t note_low, note_set; /* 0xB000, 0xAF34 */
    uint8_t shape;              /* 0xAEEA */
    uint8_t bang;               /* 0xAEEB */
    uint16_t note_to, note;     /* 0xAFF9, 0xAFFB */
    uint8_t mute, note_wait;    /* 0xAFFD, 0xAFFF */
    uint8_t mixer;              /* 0xAFA5 */
    uint8_t mirror[CARS];       /* steps behind the player, 0xFF: not in the mirrors */
    uint8_t over;               /* 1: the race is at its end */
} race_t;

extern race_t race;
extern car_t cars[CARS];
extern int8_t edge[ROWS];                   /* 0x4100: the way of each row to the left, in 2 pixels */
extern int8_t mirror_edge[14];              /* the same in the mirrors, 0xA965 */
extern uint8_t radio_text[44];              /* the characters on the panel */

void race_setup(void);          /* once for a circuit and a mode, 0x7721 */
void race_frame(void);          /* each 1/50 second, 0x981E */
void race_part(uint8_t n);      /* a part of a pass of the main loop, 0x9A30: 0, 1, then 2 */
void race_pass(void);           /* all three, for the tests */
void race_hold(void);           /* the game is on hold, 0x9A8C */
void race_resume(void);         /* and goes on, 0x9ABA */

/* From the caller. */
uint8_t rnd(void);                          /* 0 to 127: the Z80's R */
void ay_out(uint8_t r, uint8_t v);
void orig_take(uint16_t a, void *to, uint16_t n);       /* bytes of the original's memory */
uint8_t radio_byte(uint16_t a);             /* a byte of its messages, bank 6 */

#endif
