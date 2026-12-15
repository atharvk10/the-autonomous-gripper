#include "auto_nav.h"
#include "link.h"
#include "motor.h"
#include "servos.h"
#include "field_map.h"
#include "loc.h"
#include <math.h>

// geometry constants
const float WHEEL_R  = 0.030f;
const float TRACK_L = 0.195f;
const float OMEGA_MAX = 13.95f;
const float DRIVE_SIGN  = -1.0f;
const float GRIPPER_CCW_OFFSET = 147.0f * PI / 180.0f;
const float TOF_LEFT_BASE_M = 0.12f; // distance between FL and RL TOFs 

// low goal waypoint (red team scoring on blue side)
const Waypoint SCORE_LOW_RED = {3.45f, 0.57f, 0.0f};

bool auto_jaw_close = false;

static Waypoint vive_targets[3];
static int num_vive_targets = 0;
static uint8_t active_mode = 0;
static int step = 0;
static bool pausing = false;
static bool  wall_turning = false;
static unsigned long step_t0_ms = 0;
static bool target_high = false;
static bool beacon_locked = false;
static Waypoint ramp_entry_wp;
static Waypoint goal_wp;


// diff-drive kinematics
static void drive_vw(float v, float w) {
  float vr = v + w * (TRACK_L * 0.5f);
  float vl = v - w * (TRACK_L * 0.5f);

  float wl = vl / WHEEL_R;
  float wr = vr / WHEEL_R;

  float peak = max(fabsf(wl), fabsf(wr));
  if (peak > OMEGA_MAX) {
    wl *= OMEGA_MAX / peak;
    wr *= OMEGA_MAX / peak;
  }
  set_speed_targets(DRIVE_SIGN * (wl / OMEGA_MAX) * 100.0f,
  DRIVE_SIGN * (wr / OMEGA_MAX) * 100.0f);
}

static bool turn_to_angle(float target_theta, float tol_rad = 0.06f) {
  float err = wrap_pi(target_theta - est_theta);
  if (fabsf(err) < tol_rad) {
    set_speed_targets(0.0f, 0.0f);
    return true;
  }
  float w = constrain(2.2f * err, -2.0f, 2.0f);
  if (fabsf(w) < 0.45f) w = (w > 0.0f) ? 0.45f : -0.45f;
  drive_vw(0.0f, w);
  return false;
}

static bool drive_to_point(float tx, float ty, float tol_m = 0.07f,
              bool avoid_obs = true, float v_min = 0.12f) {
  float dx = tx - est_x;
  float dy = ty - est_y;
  float dist = hypotf(dx, dy);

  if (dist < tol_m) {
    set_speed_targets(0.0f, 0.0f);
    return true;
  }

  float des_theta = atan2f(dy, dx);
  float err       = wrap_pi(des_theta - est_theta);

  if (avoid_obs && dist > 0.25f && tof_front_mm < 240) {
    float steer_dir = (tof_left_mm > tof_right_mm) ? 1.0f : -1.0f;
    drive_vw(0.06f, steer_dir * 1.4f);
    return false;
  }

  if (fabsf(err) > 0.44f) {
    float w = constrain(2.0f * err, -1.8f, 1.8f);
    if (fabsf(w) < 0.45f) w = (w > 0.0f) ? 0.45f : -0.45f;
    drive_vw(0.0f, w);
  } else {
    float v = constrain(0.65f * dist, v_min, 0.30f);
    float w = constrain(2.2f * err, -1.5f, 1.5f);
    drive_vw(v, w);
  }
  return false;
}

static void assign_goal_waypoints(bool is_blue) {
  ramp_entry_wp = is_blue ? mirror_for_blue(WP_RED_RAMP_ENTRY) : WP_RED_RAMP_ENTRY;
  Waypoint base_goal = target_high ? WP_RED_RAMP_TOP : SCORE_LOW_RED;
  goal_wp = is_blue ? mirror_for_blue(base_goal) : base_goal;
}

static void start_auto_mode(uint8_t mode) {
  active_mode = mode;
  step = 0;
  pausing = false;
  wall_turning  = false;
  beacon_locked = false;
  step_t0_ms = millis();

  bool is_blue = (rx_pkt.flags & FLAG_TEAM_BLUE) != 0;
  Waypoint start_wp = is_blue ? mirror_for_blue(WP_RED_START) : WP_RED_START;

  float sx = start_wp.x, sy = start_wp.y;
  if (rx_pkt.flags & FLAG_VIVE_VALID) {
    vive_to_world(rx_pkt.vive_x, rx_pkt.vive_y, sx, sy);
  }
  reset_loc(sx, sy, start_wp.theta);

  // convert vive targets to world coordinates for mode 1
  if (mode == 1) {
    num_vive_targets = 0;
    for (int i = 0; i < 3; i++) {
      float wx, wy;
      // convert vive targets to world coordinates
      if (vive_to_world(rx_pkt.tgt_u[i], rx_pkt.tgt_v[i], wx, wy)) {
        vive_targets[num_vive_targets].x = wx;
        vive_targets[num_vive_targets].y = wy;
        vive_targets[num_vive_targets].theta = 0.0f;
        num_vive_targets++;
      }
    }
  }

  // set scoring goal for modes 2, 3, 4
  if (mode == 2) {
    target_high = false;
    beacon_locked = true;
  } else if (mode == 3) {
    target_high = true;
    beacon_locked = true;
  } else if (mode == 4 && rx_pkt.beacon_code != 0) {
    target_high = (rx_pkt.beacon_code == 2);
    beacon_locked = true;
  }

  assign_goal_waypoints(is_blue);
}

void update_auto_nav() {
  uint8_t cmd_mode = rx_pkt.mode;

  if (cmd_mode == 0 || !link_alive || rx_pkt.health == 0) {
    active_mode = 0;
    return;
  }

  if (cmd_mode != active_mode) {
    start_auto_mode(cmd_mode);
  }

  // mode 1: drive to 3 specified vive locations
  if (active_mode == 1) {
    if (step >= num_vive_targets) {
      set_speed_targets(0.0f, 0.0f);
      return;
    }
    if (!pausing) {
      if (drive_to_point(vive_targets[step].x, vive_targets[step].y, 0.07f, true)) {
        pausing    = true;
        step_t0_ms = millis();
      }
      // pause for 5 s at each location
    } else if (millis() - step_t0_ms >= 5000) {
      pausing = false;
      step++;
    }
    return;
  }

  // modes 2, 3, 4: autonomous grasp and score
  if (active_mode >= 2 && active_mode <= 4) {
    // mode 4: if beacon not yet seen at start, slowly pivot until locked
    if (active_mode == 4 && !beacon_locked) {
      if (rx_pkt.beacon_code != 0) {
        target_high   = (rx_pkt.beacon_code == 2);
        beacon_locked = true;
        bool is_blue  = (rx_pkt.flags & FLAG_TEAM_BLUE) != 0;
        assign_goal_waypoints(is_blue);
        set_speed_targets(0.0f, 0.0f);
        step_t0_ms = millis();
      } else {
        drive_vw(0.0f, 0.65f);
      }
      return;
    }

    switch (step) {
      case 0: // grasp cube placed in gripper jaws
        set_speed_targets(0.0f, 0.0f);
        auto_jaw_close = true;
        if (millis() - step_t0_ms >= 600) {
          step = target_high ? 1 : 2;
        }
        break;

      case 1: // drive to ramp entry for scoring high goal
        if (drive_to_point(ramp_entry_wp.x, ramp_entry_wp.y, 0.08f, true)) {
          step = 2;
        }
        break;

      case 2: // drive to goal
        if (drive_to_point(goal_wp.x, goal_wp.y, 0.08f, !target_high, target_high ? 0.18f : 0.12f)) {
          step = 3;
        }
        break;

      case 3: { // rotate 147 deg CCW to align rear-right gripper with goal
        float align_theta = wrap_pi(goal_wp.theta + GRIPPER_CCW_OFFSET);
        if (turn_to_angle(align_theta, 0.06f)) {
          auto_jaw_close = false; // open jaw to drop cube
          step_t0_ms = millis();
          step = 4;
        }
        break;
      }

      case 4: // wait for drop, then slightly pull away 
        if (millis() - step_t0_ms < 600) {
          set_speed_targets(0.0f, 0.0f);
        } else if (millis() - step_t0_ms < 1000) {
          drive_vw(0.15f, 0.0f);
        } else {
          set_speed_targets(0.0f, 0.0f);
          step = 5;
        }
        break;

      default:
        set_speed_targets(0.0f, 0.0f);
        break;
    }
    return;
  }

  // mode 5: wall following
  if (active_mode == 5) {
    const float WALL_TARGET_MM = 150.0f;

    if (tof_front_mm < 220) {
      wall_turning = true;
    } else if (wall_turning && tof_front_mm > 280) {
      wall_turning = false;
    }
    if (wall_turning) {
      drive_vw(0.0f, -1.4f);
      return;
    }

    if (tof_left_mm > 400 && tof_rl_mm > 400) {
      drive_vw(0.16f, 0.95f);
      return;
    }

    float d_avg_mm = (float)tof_left_mm;
    float e_theta  = 0.0f;
    if (tof_left_mm < 400 && tof_rl_mm < 400) {
      d_avg_mm = 0.5f * (tof_left_mm + tof_rl_mm);
      e_theta  = atan2f((tof_left_mm - tof_rl_mm) * 0.001f, TOF_LEFT_BASE_M);
    } else if (tof_left_mm > 400 && tof_rl_mm < 400) {
      d_avg_mm = tof_rl_mm;
    }

    float e_dist = (d_avg_mm - WALL_TARGET_MM) * 0.001f;
    float w = constrain(3.5f * e_dist + 1.5f * e_theta, -1.4f, 1.4f);
    drive_vw(0.22f, w);
    return;
  }

  // mode 6: autonomous turn and find beacon
  if (active_mode == 6) {
    if (rx_pkt.beacon_code != 0) {
      set_speed_targets(0.0f, 0.0f);
    } else {
      drive_vw(0.0f, 0.65f);
    }
    return;
  }
}