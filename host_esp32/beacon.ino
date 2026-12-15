// beacon.ino
#include "beacon.h"

int IR_current_state  = 0;
int IR_previous_state = 0;
unsigned long IR_previous_time = 0;

int beacon_state = 0;
int beacon_freq  = 0;
uint8_t beacon_code  = 0;

int IR_curr_signal_freq = 0;
int IR_prev_signal_freq  = 0;
int IR_prev2_signal_freq = 0;

void setup_beacon() {
  pinMode(IR_signal_pin, INPUT);
}

void check_freq() {
  IR_current_state = digitalRead(IR_signal_pin);

  if (IR_current_state == HIGH && IR_previous_state == LOW) {
    unsigned long current_time  = micros();
    unsigned long ticks_elapsed = current_time - IR_previous_time;
    IR_previous_time = current_time;

    if (ticks_elapsed > 0) {
      IR_curr_signal_freq = 1000000 / ticks_elapsed;

      if (abs(IR_prev2_signal_freq - 662) < 25 &&
          abs(IR_prev_signal_freq  - 662) < 25 &&
          abs(IR_curr_signal_freq  - 662) < 25) {
        beacon_state = 1;
        beacon_freq  = 662;
        beacon_code  = 2;
      } else if (abs(IR_prev2_signal_freq - 25) < 10 &&
                 abs(IR_prev_signal_freq  - 25) < 10 &&
                 abs(IR_curr_signal_freq  - 25) < 10) {
        beacon_state = 0;
        beacon_freq  = 25;
        beacon_code  = 1;
      }

      IR_prev2_signal_freq = IR_prev_signal_freq;
      IR_prev_signal_freq  = IR_curr_signal_freq;
    }
  }
  IR_previous_state = IR_current_state;

  // signal lost after 0.25 s without a rising edge
  if (micros() - IR_previous_time > 250000) {
    beacon_freq = 0;
    beacon_code = 0;
  }
}