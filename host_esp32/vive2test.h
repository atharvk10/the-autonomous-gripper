#ifndef VIVE2TEST
#define VIVE2TEST

#include <arduino.h>

void setup_vive();             
uint32_t med3filt(uint32_t a, uint32_t b, uint32_t c);                  
void check_vive();

extern uint16_t vive_x;
extern uint16_t vive_y;

#endif