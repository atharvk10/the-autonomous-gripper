// beacon.h
#ifndef BEACON_H
#define BEACON_H

#include <Arduino.h>

#define IR_signal_pin 5 // input from comparator

extern int beacon_state; // 0 = low goal, 1 = high goal
extern int beacon_freq;  // 0, 25, or 662 (for webpage)
extern uint8_t beacon_code;  // 0 = none, 1 = 25 Hz, 2 = 662 Hz

void setup_beacon();
void check_freq();

#endif