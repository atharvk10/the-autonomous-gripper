#ifndef motor_h
#define motor_h

#include <Arduino.h>
#include <QuadratureEncoder.h>

// MOTOR A encoder pins
#define ENC_A_A 1
#define ENC_A_B 0

// MOTOR B encoder pins
#define ENC_B_A 10
#define ENC_B_B 21     // change to 21 for final

#define LEFT_MOTOR 'A'
#define RIGHT_MOTOR 'B'

#define AIN1 4
#define AIN2 5
#define BIN1 6
#define BIN2 7

#define PWMA 19
#define PWMB 18

// Motor directions
#define FORWARD 1
#define RIGHT 2
#define BACKWARD 3
#define LEFT 4

// PWM configuration
#define FREQ 10000L
#define RES 10

extern float left_motor_RADS;
extern float right_motor_RADS;

void setup_driver();

void move_left_motor(int direction, uint32_t left_motor_duty);

void move_right_motor(char direction, uint32_t right_motor_duty);

void turn_to(char direction, uint32_t duty);

void stop_motors();

void setup_encoders();

void reset_encoder_values();

void velocity_controller();

void set_speed_targets(float left_speed, float right_speed);

#endif
