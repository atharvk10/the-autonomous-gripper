#include "wall.h"
#include "link.h"
#include "tophat.h"
#include "tof.h"

unsigned long start_state_ms = 0;
unsigned long last_run_ms = 0;
AutoState state = IDLE;

void set_state(AutoState new_state) {

  state = new_state;
  start_state_ms = millis();
}

void start_auto() {
    if (health == 0 || state != IDLE) {
      return;
    } else {
        set_state(FIND_WALL);
    }
}

void stop_auto() {
  set_state(IDLE);
  send_command(0,0);
}

bool is_wall_follow_on() {
  return state != IDLE; 
}

void update_auto() {

  float dist;
  float turn;
  float tilt;

  if (state == IDLE) {
    return;
  }

  if (health == 0) {
    stop_auto();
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

  
  obstacle_detected = (F_low < FRONT_STOP || F_high < FRONT_STOP);
  no_obstacle = (F_low > FRONT_CLEAR && F_high > FRONT_CLEAR);
  wall_detected = (FL < WALL_MAX && BL < WALL_MAX);

  if (state != TURN_RIGHT && obstacle_detected) { 
    set_state(TURN_RIGHT);
  }

  switch (state) {
    
    case FIND_WALL:
      drive(AUTO, 0);
      if (wall_detected) {
        set_state(FOLLOW_WALL);
      }
    break;

    case FOLLOW_WALL:

      if (FL > WALL_MAX) {
        if (BL > WALL_MAX) {
          set_state(ARC_LEFT);
        }
        else {
          set_state(CORNER_PASS);
        }
      } else {
        
        dist = (FL + BL) / 2;
        tilt = FL - BL;

        if (fabs(tilt) > TILT_MAX) {
          tilt = 0;
          dist = min(FL,BL);
        }
        turn = constrain(-(KP * (dist - TARGET) + KA * tilt), -TURN_MAX, TURN_MAX);
        drive(AUTO, turn);
      }
    break;

    case TURN_RIGHT:
      drive(0, +TURN);
      if (no_obstacle) {
        if (wall_detected) {
          set_state(FOLLOW_WALL);
        } else {
          set_state(FIND_WALL);
        }
      }
    break;

    case CORNER_PASS:
      drive(AUTO, 0);
      if (FL < WALL_MAX) {
        set_state(FOLLOW_WALL);
      } else if (BL > WALL_MAX) {
        set_state(ARC_LEFT);
      }
    break;

    case ARC_LEFT:
      drive(ARC_FWD, -ARC_TURN);
      if (FL < WALL_MAX) {
        set_state(FOLLOW_WALL);
      }
      else if(millis() - start_state_ms > MAX_ARC_MS) {
          set_state(FIND_WALL);
      }
    break;

    default: break;
  }
}