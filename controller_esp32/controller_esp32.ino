#include "link.h"
#include "motor.h"
#include "tof.h"
#include "wall.h"

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  delay(1000);

  setup_driver();  
  setup_encoders();  
  setup_link();
  setup_tof();

}

void loop() {
  // put your main code here, to run repeatedly:
  read_link();  
  check_link_watchdog();  
  update_auto();

  // // TEMP DIRECTION TEST: run with the TOP BOARD OFF and wheels off the ground. Remove after.
  // unsigned long t = millis();
  // if      (t < 5000) drive(0, 0);     // 5 s to get ready
  // else if (t < 7000) drive(30, 0);    // expect: wheels turn to move robot TOWARD the front ToF
  // else if (t < 9000) drive(0, 30);    // expect: robot spins RIGHT (clockwise from above)
  // else               drive(0, 0);
  // //
  
  velocity_controller(left_motor_RADS, right_motor_RADS);

}

