#include "wall.h"
#include "link.h"
#include "motor.h"
#include "tof.h"

unsigned long start_state_ms = 0;
unsigned long last_run_ms = 0;

// IDLE: wall following is OFF
AutoState state = IDLE;

// helper for switching between states during autonom. ous wall following
void set_state(AutoState new_state) {
  state = new_state;
  start_state_ms = millis();
}

// helper for setting state (finding wall) via link frame arrival
void start_auto() {
    if (state != IDLE) {
      return;
    } else {
        set_state(FIND_WALL);
    }
}

// helper for setting state (stopping autonomous mode and robot) via link frame arrival
void stop_auto() {
  set_state(IDLE);
  set_speed_targets(0, 0);
}

// helper for link_rx
bool is_wall_follow_on() {
  return state != IDLE; 
}

void drive(float forward, float turn) {
  float left = forward + turn;
  float right = forward - turn;

  set_speed_targets(-left, -right);
}

// FSM: Wall Following Algo (called every loop())
void update_auto() {
  
  // distance from FL and BL ToFs to wall
  float dist;
  // controller turn command (+right, -left), corrects robot's distance and angle to wall
  float turn;
  // represents robot's angle to wall (+tilt = front points away from wall, -tilt = front points toward wall)
  float tilt;

  if (state == IDLE) {
    return;
  }
  if (millis() - last_run_ms < 40) {
    return;
  }

  last_run_ms = millis();

  bool obstacle_detected;
  bool no_obstacle;
  bool wall_detected;

  float F_low;
  float F_high;
  float FL;
  float BL;
  float FR;

  F_low = read_distance(tof_f_low, CH_F_LOW);
  F_high = read_distance(tof_f_high, CH_F_HIGH);
  FL = read_distance(tof_fl, CH_FL);
  BL = read_distance(tof_bl, CH_BL);
  FR = read_distance(tof_fr, CH_FR);

  #if WALL_DEBUG
  static unsigned long last_dbg_ms = 0;
  if (millis() - last_dbg_ms > 200) {          // 5 prints per second
    last_dbg_ms = millis();
    static const char* names[] = {"IDLE", "FIND_WALL", "FOLLOW_WALL",
                                  "TURN_RIGHT", "CORNER_PASS", "ARC_LEFT"};
    Serial.printf("%-12s Flow:%4.0f Fhigh:%4.0f FL:%4.0f BL:%4.0f FR:%4.0f\n",
                  names[state], F_low, F_high, FL, BL, FR);
  }
  #endif

  obstacle_detected = (F_low < FRONT_STOP || F_high < FRONT_STOP);
  no_obstacle = (F_low > FRONT_CLEAR && F_high > FRONT_CLEAR);
  wall_detected = (FL < WALL_MAX && BL < WALL_MAX);

  // check if obstacle is in front of robot
  if (state != TURN_RIGHT && obstacle_detected) { 
    // if obstacle detected, turn right in place
    set_state(TURN_RIGHT);
  }

  switch (state) {
    
    case FIND_WALL:
      // robot drives in a straight direction at constant speed until both the FL and BL ToFs detect the wall 
      drive(AUTO, 0);
      //check if wall detected
      if (wall_detected) {
        // once wall has been detected, switch to wall following state
        set_state(FOLLOW_WALL);
      }
    break;

    case FOLLOW_WALL:
      // check if front left ToF no longer detects wall
      if (FL > WALL_MAX) {
        // check if back left ToF no longer detects wall
        if (BL > WALL_MAX) {
          // if the wall is out of range of both the FL and BL ToF, switch states to arc left
          set_state(ARC_LEFT);
        }
        // if only the FL ToF no longer detects wall, move forward until back left ToF clears wall corner by switching states to CORNER_PASS
        else {
          set_state(CORNER_PASS);
        }
        // both left ToFs detect wall, regular wall following
      } else {
        dist = (FL + BL) / 2;
        tilt = FL - BL;
        // if the FL and BL ToFs detect widely different distances, assume robot is at an edge
        if (fabs(tilt) > TILT_MAX) {
          // disregard tilt
          tilt = 0;
          // use closer ToF detected distance for controller
          dist = min(FL,BL);
        }
        // controller eq:  match target distance (KP) and remain parallel to wall (KA)
        turn = constrain(-(KP * (dist - TARGET) + KA * tilt), -TURN_MAX, TURN_MAX);
        // move at constant speed with controlled orientation to avoid crashing into wall or drifting too far away from wall
        drive(AUTO, turn);
      }
    break;
    
    case TURN_RIGHT:
      // turn in place to the right at rate TURN until front is clear
      drive(0, +TURN);
      // keep checking until no obstacle is detected in front
      if (no_obstacle) {
        // check if both left ToFs detect the wall
        if (wall_detected) {
          // if wall detected, switch state to FOLLOW_WALL
          set_state(FOLLOW_WALL);
          // check if wall no longer detected
        } else {
          // switch state to FIND_WALL
          set_state(FIND_WALL);
        }
      }
    break;

    // front left ToF has lost detection, but back left ToF has not yet cleared wall/obstacle corner
    case CORNER_PASS:
      // continue moving forward until back left ToF clears corner
      drive(AUTO, 0);
      // check if FL detects wall
      if (FL < WALL_MAX) {
        // if FL detects wall, switch states to follow wall
        set_state(FOLLOW_WALL);
        // if FL and BL do not detect wall, robot has moved past the corner and needs to arc left
      } else if (BL > WALL_MAX) {
        set_state(ARC_LEFT);
      }
    break;

    // both the front left ToF and back left ToF have cleared corner of wall/obstacle
    case ARC_LEFT:
    // arc left: move forward while also turning left
      drive(ARC_FWD, -ARC_TURN);
      // once the FL ToF detects wall, stop arcing left and switch to wall following
      if (FL < WALL_MAX) {
        set_state(FOLLOW_WALL);
      }
      // if FL ToF fails to detect wall within allowable time of arcing, switch states to avoid circling 
      else if(millis() - start_state_ms > MAX_ARC_MS) {
          // reset to find wall state if robot is stuck arcing left for set time interval
          set_state(FIND_WALL);
      }
    break;

    default: break;
  }
}