#include <Wire.h>
#include "link.h"
#include "motor.h"
#include "servos.h"
#include "loc.h"
#include "auto_nav.h"

#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, 400000);

  setup_driver();
  setup_encoders();
  setup_link();
  setup_gripper();
  setup_loc();
}

void loop() {
  read_link();
  check_link_watchdog();
  velocity_controller(left_motor_RADS, right_motor_RADS);

  if (odom_ready) {
    odom_ready = false;
    update_loc(last_ds_left, last_ds_right, last_ctrl_dt);
  }

  update_auto_nav();

  if (rx_pkt.mode == 0) {
    update_gripper((rx_pkt.flags & FLAG_JAW_CLOSE) != 0);
  } else {
    update_gripper(auto_jaw_close);
  }
}