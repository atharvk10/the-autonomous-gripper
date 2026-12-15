#include "motor.h"

Encoder motorA; //LEFT MOTOR (WHEN LOOKING DOWN, TOF FACING FRONT)
Encoder motorB; //RIGHT MOTOR (WHEN LOOKING DOWN, TOF FACING FRONT)

/*

Wiring:
Red: Motor power + positive (change can control motor forward and reverse)
Black: Code power – negative (positive and negative can not be connected incorrectly 3.3-5V)
Yellow: Signal feedback (11 signals from the motor)
Green: Signal feedback (11 signals from the motor)
Blue: Encoder power + positive (positive and negative can not be connected incorrectly 3.3-5V)
White: Motor power – negative (change can control motor forward and reverse)

*/

float left_motor_RADS;
float right_motor_RADS;
bool  odom_ready    = false;
float last_ds_left  = 0.0f;
float last_ds_right = 0.0f;
float last_ctrl_dt  = 0.02f;

void setup_driver() {

  //1. SETTING UP DIRECTION PINS 
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  //2. SETTING UP PWM PINS
  ledcAttach(PWMA, FREQ, RES);
  ledcAttach(PWMB, FREQ, RES);

  delay(1000);
  Serial.println("\nMOTOR DRIVER SETUP.");

}

void move_left_motor(int direction, uint32_t left_motor_duty) {

  //1. SETTING PINS FOR LEFT MOTOR MOVING FORWARD
  if (direction == FORWARD) {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
  }

  //2. SETTING PINS FOR LEFT MOTOR MOVING BACKWARD
  if (direction == BACKWARD) {
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
  }

  //3. CALCULATING THE PWM VALUE WITH THE DUTY CYCLE AND WRITING
  uint32_t pwm = ((1 << RES) - 1) * left_motor_duty / 100;
  ledcWrite(PWMA, pwm);
}


void move_right_motor(int direction, uint32_t right_motor_duty) {
  //1. SETTING PINS FOR RIGHT MOTOR MOVING FORWARD
  if (direction == FORWARD) {
    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, LOW);
  }

  //2. SETTING PINS FOR RIGHT MOTOR MOVING BACKWARD
  if (direction == BACKWARD) {
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
  }

  //3. CALCULATING THE PWM VALUE WITH THE DUTY CYCLE AND WRITING
  uint32_t pwm = ((1 << RES) - 1) * right_motor_duty / 100;
  ledcWrite(PWMB, pwm);
}

void turn_to(int direction, uint32_t duty) {

  //1. TURNING ROBOT RIGHT
  if (direction == RIGHT) {
    move_left_motor(FORWARD, duty);
    move_right_motor(BACKWARD, duty);
  }

  //2. TURNING ROBOT LEFT
  if (direction == LEFT) {
    move_left_motor(BACKWARD, duty);
    move_right_motor(FORWARD, duty);
  }
}

void stop_motors() {

  //1. SETTING PINS FOR DIRECTION
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, LOW);

  //2. WRITING ZERO SPEED
  ledcWrite(PWMA, 0);
  ledcWrite(PWMB, 0);

}

void setup_encoders() {

  //1. SETTING DE-CODE MODE WITH INDEX (3 == x4)
  motorA.setMode(3); 
  motorB.setMode(3);

  //2. SPECIFYING MOTOR CHANNELS FOR ENCODERS
  motorA.setChannelA(ENC_A_A);
  motorA.setChannelB(ENC_A_B);
  motorB.setChannelA(ENC_B_A);
  motorB.setChannelB(ENC_B_B);

  //3. START READING THE ENCODERS
  motorA.begin();
  motorB.begin();

  //4. RESETTING ENCODER VALUES
  motorA.setDisplacement(0);
  motorB.setDisplacement(0);

}

void reset_encoder_values() {

  motorA.setDisplacement(0);
  motorB.setDisplacement(0);

}

// system constants 
const float v_max = 12.13;           // measured voltage across motor at 100% duty
const float EMA_alpha = 0.7;          // ema low-pass filter weight
const int ticks_per_rev = 1980;

// set controller gains (zeta = 1.0, wn = 15 rad/s)
float kP_A = 0.1342; float kI_A = 12.1823;
float kP_B = 0.1595; float kI_B = 13.0311;

// // motor velocity controller
void velocity_controller(float command_vel_A, float command_vel_B) {

  // set time step for 50 Hz control loop
  static unsigned long prev_time = 0;
  unsigned long curr_time = micros();
  float dt = (curr_time - prev_time) * 1e-6; 

  if (dt >= 0.02) { 
    // read current encoder counts
    int32_t curr_count_A = -1 * motorA.getDisplacement();
    int32_t curr_count_B = motorB.getDisplacement();
    static int32_t prev_count_A = 0;
    static int32_t prev_count_B = 0;
    
    // expose wheel linear displacements (m) for localization
    const float wheel_radius = 0.030f;
    last_ds_left  = (float)(curr_count_A - prev_count_A) * (2.0f * PI * wheel_radius / ticks_per_rev);
    last_ds_right = (float)(curr_count_B - prev_count_B) * (2.0f * PI * wheel_radius / ticks_per_rev);
    last_ctrl_dt  = dt;
    odom_ready    = true;

    // convert ticks/sec to rad/sec
    float raw_vel_A = ((curr_count_A - prev_count_A) / dt) * (2.0 * PI / ticks_per_rev);
    float raw_vel_B = ((curr_count_B - prev_count_B) / dt) * (2.0 * PI / ticks_per_rev);
    // apply EMA filter
    static float filt_vel_A = 0.0;
    static float filt_vel_B = 0.0;

    filt_vel_A = EMA_alpha * raw_vel_A  + (1 - EMA_alpha) * filt_vel_A;
    filt_vel_B = EMA_alpha * raw_vel_B  + (1 - EMA_alpha) * filt_vel_B;

    // compute errors = target - actual
    float vel_error_A = command_vel_A - filt_vel_A;
    float vel_error_B = command_vel_B - filt_vel_B;

    // integrate error
    static float int_vel_error_A = 0.0;
    static float int_vel_error_B = 0.0;
    int_vel_error_A += vel_error_A * dt;
    int_vel_error_B += vel_error_B * dt;

    // compute controls (volts) using PI  
    float u_A = kP_A * vel_error_A + kI_A * int_vel_error_A;
    float u_B = kP_B * vel_error_B + kI_B * int_vel_error_B;

    // clamp control voltage and prevent integrator windup
    if (u_A > v_max) { u_A = v_max; int_vel_error_A -= vel_error_A * dt; }
    else if (u_A < -v_max) { u_A = -v_max; int_vel_error_A -= vel_error_A * dt; }

    if (u_B > v_max) { u_B = v_max; int_vel_error_B -= vel_error_B * dt; }
    else if (u_B < -v_max) { u_B = -v_max; int_vel_error_B -= vel_error_B * dt; }

    // convert voltage effort to 0-100% duty cycle
    float duty_A = (u_A / v_max) * 100.0;
    float duty_B = (u_B / v_max) * 100.0;

    // apply controls to motors
    if (duty_A >= 0) { move_left_motor(FORWARD, (uint32_t)duty_A); }
    else { move_left_motor(BACKWARD, (uint32_t)(-duty_A)); }

    if (duty_B >= 0) { move_right_motor(FORWARD, (uint32_t)duty_B); }
    else { move_right_motor(BACKWARD, (uint32_t)(-duty_B)); }

  // print out to serial plotter
    // Serial.print("cmd_A:"); Serial.print(command_vel_A);
    // Serial.print(",cmd_B:"); Serial.print(command_vel_B);

    // Serial.print(",vel_A:"); Serial.print(filt_vel_A);
    // Serial.print(",vel_B:"); Serial.print(filt_vel_B);
    // Serial.print(",u_A:"); Serial.print(u_A);
    // Serial.print(",u_B:"); Serial.println(u_B);

  //   // update states
    prev_count_A = curr_count_A;
    prev_count_B = curr_count_B;
    prev_time = curr_time;
  }
}

void set_speed_targets(float left_speed, float right_speed) {

  const float OMEGA_MAX = 13.95; // must match OMEGA_MAX in the joystick handler

  left_speed  = constrain(left_speed,  -100, 100);
  right_speed = constrain(right_speed, -100, 100);

  left_motor_RADS  = (left_speed  * OMEGA_MAX) / 100;
  right_motor_RADS = (right_speed * OMEGA_MAX) / 100;
}
