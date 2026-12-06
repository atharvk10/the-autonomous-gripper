#ifndef WALL_H
#define WALL_H

#include <Arduino.h>

#define FRONT_STOP 200
#define FRONT_CLEAR 300 
#define WALL_MAX 400
#define AUTO 25 // increase to 40 after first run

#define TARGET 150
#define TILT_MAX 120
#define KP 0.2
#define KA 0.3
#define TURN_MAX 40
#define TURN 35
#define ARC_FWD 30
#define ARC_TURN 25
#define MAX_ARC_MS 1500

enum AutoState { IDLE, FIND_WALL, FOLLOW_WALL, TURN_RIGHT, CORNER_PASS, ARC_LEFT };
extern AutoState state;

void start_auto();
void stop_auto();
bool is_wall_follow_on();
void update_auto();

#endif