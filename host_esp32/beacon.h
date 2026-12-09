#ifndef BEACON_H
#define BEACON_H

#include <Arduino.h>

// pin assignments
#define IR_signal_pin 4 // input from comparator
#define IR_red_led 5  // 25 Hz indicator
#define IR_green_led 10 // 662 Hz indicator

extern int beacon_state;
extern int beacon_freq; 


void setup_beacon();
void check_freq();

#endif