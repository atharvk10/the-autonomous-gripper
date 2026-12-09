#include "link.h"
#include "motor.h"

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  delay(1000);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, 400000);

  setup_driver();
  setup_encoders();
  setup_link();
  setup_gripper();
}

void loop() {
  // put your main code here, to run repeatedly:
  read_link();  
  check_link_watchdog();  
  update_gripper();
  velocity_controller(left_motor_RADS, right_motor_RADS);
}

