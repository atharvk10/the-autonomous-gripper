#ifndef VIVE2TEST_H
#define VIVE2TEST_H

#include <Arduino.h>

extern uint16_t vive_x;
extern uint16_t vive_y;
extern uint16_t vive_x_filt;
extern uint16_t vive_y_filt;
extern bool     vive_is_valid;

void setup_vive();
void check_vive();

#endif