#ifndef motor_h
#define motor_h

#include <Arduino.h>
#include <QuadratureEncoder.h>

// MOTOR A encoder pins
#define ENC_A_A 0   // green, was 1, swapped based on soldered circuit
#define ENC_A_B 1   // yellow, was 0, swapped based on soldered circuit

// MOTOR B encoder pins
#define ENC_B_A 10   // green, swapped based on soldered circuit
#define ENC_B_B 21   // yellow, swapped based on soldered circuit

#define LEFT_MOTOR 'A'
#define RIGHT_MOTOR 'B'

#define AIN1 4
#define AIN2 5
#define BIN1 6
#define BIN2 7

#define PWMA 18    // was 19, swapped based on soldered circuit
#define PWMB 19   // was 18, swapped based on soldered circuit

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

extern bool  odom_ready;
extern float last_ds_left;
extern float last_ds_right;
extern float last_ctrl_dt;

void setup_driver();
void move_left_motor(int direction, uint32_t left_motor_duty);
void move_right_motor(int direction, uint32_t right_motor_duty);
void turn_to(int direction, uint32_t duty);
void stop_motors();
void setup_encoders();
void reset_encoder_values();
void velocity_controller(float command_vel_A, float command_vel_B);
void set_speed_targets(float left_speed, float right_speed);

#endif
