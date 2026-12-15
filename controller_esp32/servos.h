#ifndef SERVOS_H
#define SERVOS_H

#include <Arduino.h>

// PCA9685 servo channels
#define SERVO_JAW_CH     0
#define SERVO_WHISKER_CH 2

void setup_gripper();
void update_gripper(bool cmd_jaw_close);
void stop_gripper();

#endif