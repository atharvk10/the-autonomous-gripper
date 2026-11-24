//MIGHTY MO VERSION

#include "motor.h"
#include "webpage.h"

void setup() {

  //1. STARTING SERIAL MONITOR
  Serial.begin(115200);
  delay(2000);
  Serial.println("BOTTOM ESP32 BOOTED UP.");

  //2. SETTING UP RESPECTIVE PERIPHERALS
  setup_wifi(); 
  setup_driver();
  setup_encoders();

}

void loop() {

  //1. PROCESSING WEB REQUESTS 
  process_requests(); 
  velocity_controller(left_motor_RADS, right_motor_RADS); //CONTROLLING VELOCITY OF MOTORS
  

}



