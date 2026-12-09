#ifndef SERVOS_H
#define SERVOS_H

#include <Arduino.h>

// PCA9685 servo channels
#define SERVO_JAW_CH     0
#define SERVO_LIFT_CH    1
#define SERVO_WHISKER_CH 2

void setup_gripper();
void update_gripper();
void stop_gripper();
bool is_lift_idle();

#endif