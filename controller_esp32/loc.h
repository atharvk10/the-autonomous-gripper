#ifndef LOC_H
#define LOC_H

#include <Arduino.h>

extern float est_x;     // meters (red origin, +X toward blue side)
extern float est_y;     // meters (red origin, +Y toward ramp)
extern float est_theta; // radians (0 = +X, pi/2 = +Y), wrapped [-pi, pi]

extern uint16_t tof_front_mm; // min of front low/high TOFs 
extern uint16_t tof_left_mm;  // front-left ToF
extern uint16_t tof_rl_mm;    // rear-left ToF 
extern uint16_t tof_right_mm; // right ToF

void setup_loc();
void reset_loc(float x0, float y0, float theta0);
void update_loc(float ds_left, float ds_right, float dt);
static float wrap_pi(float a);
#endif