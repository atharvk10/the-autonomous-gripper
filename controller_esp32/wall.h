#ifndef WALL_H
#define WALL_H
#include <Arduino.h>

#define WALL_DEBUG 1   // 1 = print state + ToF readings to Serial, 0 = off

// ToF SENSOR THRESHOLDS  (Distances in mm)
// obstacle detected ahead if either front ToFs read below this 
#define FRONT_STOP 200
// front is clear only when both front ToFs read above this 
#define FRONT_CLEAR 300 
// if both FL and BL ToFs read below this: wall detected, if either read above it: no wall detected
#define WALL_MAX 400

// SPEEDS (motor commands, range: -100 to 100 = % of max wheel speed, +turn = right, -turn = left)
// Forward speed maintained by robot for FIND_WALL, FOLLOW_WALL, or CORNER_PASS
#define AUTO 25 // increase to 40 after first run
// Set spin rate (on the -100 to 100 motor scale) for TURN_RIGHT (turn in place, spins until front is clear, not a fixed angle)
#define TURN 35


// WALL FOLLOW CONTROLLER PARAMETERS
// Desired distance from left ToFs to the wall (to be maintained over the course of wall following)
#define TARGET 150
// max tilt considered by controller, anything greater is ignored/treated as wall edge
#define TILT_MAX 120
// Distance gain: turn command per mm of distance to wall error
#define KP 0.2
// Angle (tilt) gain: turn command per mm of tilt (FL-BL), keeps robot parallel to wall
#define KA 0.3
// max turn command the controller can set
#define TURN_MAX 40

// ARC LEFT
// forward speed maintained during left arc
#define ARC_FWD 30
// turn rate during left arc
#define ARC_TURN 25
// max allowable time interval in left arc state (to avoid arcing left forever) before switching to FIND_WALL
#define MAX_ARC_MS 1500

enum AutoState { IDLE, FIND_WALL, FOLLOW_WALL, TURN_RIGHT, CORNER_PASS, ARC_LEFT };
extern AutoState state;

void start_auto();
void stop_auto();
bool is_wall_follow_on();
void update_auto();

#endif