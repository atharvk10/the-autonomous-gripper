#ifndef FIELD_MAP_H
#define FIELD_MAP_H

#include <Arduino.h>

// measured vive translation offset 
const float VIVE_OFF_X = -0.1033f;
const float VIVE_OFF_Y =  0.0743f;

// field dimensions in meters (origin = red, bottom-left corner)
const float FIELD_LEN_X = 3.6576f; // 144 in
const float FIELD_LEN_Y = 1.5240f; // 60 in

const float RAMP_Y_FRONT = 1.0287f; // 60 - 19.5 = 40.5 in
const float RAMP_X_L_START = 0.4191f; // 16.5 in
const float RAMP_X_TOP_START = 1.3716f; // 16.5 + 37.5 = 54 in
const float RAMP_X_TOP_END = 2.2860f; // 54 + 36 = 90 in
const float RAMP_X_R_END = 3.2385f; // 90 + 37.5 = 127.5 in

const float GOAL_BOX_DEPTH_X = 0.2540f; // 10 in
const float GOAL_BOX_Y_MIN = 0.2540f; // 10 in
const float GOAL_BOX_Y_MAX = 0.8890f; // 35 in
const float LOW_GOAL_Y_CTR = 0.5715f; // 22.5 in.


// static wall segments for wall matching using TOFs
struct WallSegment {
  float x1, y1;
  float x2, y2;
  float nx, ny; // inward normal (pointing toward open floor)
};

// field walls 
const WallSegment STATIC_WALLS[6] = {
  // bottom wall (y = 0)
  {0.0f, 0.0f, FIELD_LEN_X, 0.0f, 0.0f, 1.0f },
  // red end wall (x = 0)
  {0.0f, 0.0f, 0.0f, FIELD_LEN_Y, 1.0f, 0.0f },
  // blue end wall (x = 3.6576)
  {FIELD_LEN_X, 0.0f, FIELD_LEN_X, FIELD_LEN_Y, -1.0f,  0.0f },
  // top wall (y = 1.524, behind ramp)
  { 0.0f, FIELD_LEN_Y, FIELD_LEN_X, FIELD_LEN_Y,  0.0f, -1.0f },
  // front face of ramp (between x = 0.419 and 3.239)
  {RAMP_X_L_START, RAMP_Y_FRONT, RAMP_X_R_END, RAMP_Y_FRONT, 0.0f, -1.0f },
  // side faces of ramp 
  {RAMP_X_L_START, RAMP_Y_FRONT, RAMP_X_L_START, FIELD_LEN_Y, -1.0f,  0.0f }
};

// wayponts (defined wrt red team)
struct Waypoint {
  float x;
  float y;
  float theta; // target heading in rads (0 = +x, pi/2 = +y)
};

// TODO: put 147 deg angle here!
const Waypoint WP_RED_START = {0.20f, 0.57f, 0.0f};
const Waypoint WP_RED_CUBE_ZONE = {1.60f, 0.50f, 0.0f};
const Waypoint WP_RED_LOW_GOAL = {3.40f, 0.72f, 0.0f};       // opponent end low goal
const Waypoint WP_RED_HIGH_GOAL = {2.05f, 0.80f, 1.5708f};    // TODO: verify this + 147 deg offset
const Waypoint WP_RED_RAMP_ENTRY = {0.25f, 1.28f, 0.0f};
const Waypoint WP_RED_RAMP_TOP = {2.05f, 1.28f, -1.5708f}; // top of ramp aligned with opponent high goal, facing -y

// mirror red waypoint to blue
inline Waypoint mirror_for_blue(Waypoint wp) {
  Waypoint m;
  m.x = FIELD_LEN_X - wp.x;
  m.y = wp.y;
  m.theta = PI - wp.theta;

  // wrap to [-pi, pi]
  while (m.theta >  PI) {
    m.theta -= 2.0f * PI;
  }
  while (m.theta < -PI) {
    m.theta += 2.0f * PI;
  }
return m;
}

// vive calibration 
const float VIVE_U0    = 3855.99f;
const float VIVE_V0    = 3844.12f;
const float VIVE_SCALE = 2652.5824f; // 1e6 / (2 * pi * 60 Hz) us/rad

// vive homogenous transform
const float VIVE_H[3][3] = {
  { -1.56717351f, -0.15693569f,  1.94098702f },
  { -0.00311805f, -1.55371239f,  0.69379068f },
  { -0.02462214f, -0.08897366f,  1.00000000f }
};

// convert vive measurement to world coordinates
// return false if reading looks corrupted/flipped or out of field bounds
inline bool vive_to_world(uint16_t raw_u, uint16_t raw_v, float &wx, float &wy) {
  if (raw_u < 1500 || raw_u > 7000 || raw_v < 1500 || raw_v > 7000) return false;
  if (abs((int)raw_u - (int)raw_v) < 35) return false;

  float tx = tanf(((float)raw_u - VIVE_U0) / VIVE_SCALE);
  float ty = tanf(((float)raw_v - VIVE_V0) / VIVE_SCALE);

  float w  = VIVE_H[2][0] * tx + VIVE_H[2][1] * ty + VIVE_H[2][2];
  if (fabsf(w) < 1e-4f) return false;
  
  wx = (VIVE_H[0][0] * tx + VIVE_H[0][1] * ty + VIVE_H[0][2]) / w + VIVE_OFF_X;
  wy = (VIVE_H[1][0] * tx + VIVE_H[1][1] * ty + VIVE_H[1][2]) / w + VIVE_OFF_Y;

  // reject readings outside field + 15 cm margin
  if (wx < -0.15f || wx > FIELD_LEN_X + 0.15f ||
      wy < -0.15f || wy > FIELD_LEN_Y + 0.15f) return false;

  return true;
}



#endif