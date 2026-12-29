/* State of the banks that is in main memory: what two banks use, what pic_get
 * writes, and arrays that would be at a bank's first addresses. */
#include <stdint.h>
#include "view/view.h"
#include "front/front.h"

uint8_t car_x, car_y;
pic_t dash_pic, back_pic, mirror_pic;
state_t was, now;
int16_t way[LINES + FRAMES];
uint8_t depth[LINES];
uint8_t rows_near[80], rows_lane[65];
uint8_t things_order[CARS];
uint8_t order[9];
uint16_t value[9];
uint8_t radio_shown[42];
