#include "loc.h"
#include "link.h"
#include "field_map.h"
#include <Wire.h>
#include <Adafruit_LSM6DS.h>
#include <vl53l4cd_class.h>

#define TCA_ADDR 0x70

// flip to -1.0f if CCW rotation decreases theta
const float GYRO_SIGN = 1.0f;

Adafruit_LSM6DS lsm;
VL53L4CD tof_dev(&Wire, -1);

float est_x = 0.0f, est_y = 0.0f, est_theta = 0.0f;
static float gyro_z_bias = 0.0f;

uint16_t tof_front_mm = 9999;
uint16_t tof_left_mm  = 9999;
uint16_t tof_rl_mm    = 9999;
uint16_t tof_right_mm = 9999;

// mux channels 
const uint8_t CH_FL = 5, CH_RL = 6, CH_R = 2, CH_FRONT_LOW = 3, CH_FRONT_HIGH = 4;

static void tca_sel(uint8_t ch) {
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
}

static void tca_off() {
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(0x00);
  Wire.endTransmission();
}

static float wrap_pi(float a) {
  while (a >  PI) a -= 2.0f * PI;
  while (a < -PI) a += 2.0f * PI;
  return a;
}

void setup_loc() {
  tca_off();
  if (!lsm.begin_I2C(0x6A, &Wire)) { 
    Serial.println("ERR: lsm6dso not found");
  } else {
    lsm.setGyroRange(LSM6DS_GYRO_RANGE_500_DPS);
    lsm.setGyroDataRate(LSM6DS_RATE_208_HZ);

    // bias calibration on startup
    float sum = 0.0f;
    sensors_event_t a, g, t;
    for (int i = 0; i < 120; i++) {
      lsm.getEvent(&a, &g, &t);
      sum += g.gyro.z;
      delay(5);
    }
    gyro_z_bias = sum / 120.0f;
  }

  // initialize  5 TOFs in parallel continuous ranging
  const uint8_t chs[5] = { CH_FL, CH_RL, CH_R, CH_FRONT_LOW, CH_FRONT_HIGH };
  for (int i = 0; i < 5; i++) {
    tca_sel(chs[i]);
    if (tof_dev.InitSensor(0x52) == 0) {
      tof_dev.VL53L4CD_SetRangeTiming(15, 0);
      tof_dev.VL53L4CD_StartRanging();
    }
  }
  tca_off();
}

void reset_loc(float x0, float y0, float theta0) {
  est_x     = x0;
  est_y     = y0;
  est_theta = wrap_pi(theta0);
}

static uint16_t poll_tof(uint8_t ch, uint16_t prev_mm) {
  tca_sel(ch);
  uint8_t ready = 0;
  tof_dev.VL53L4CD_CheckForDataReady(&ready);
  if (ready) {
    VL53L4CD_Result_t res;
    tof_dev.VL53L4CD_GetResult(&res);
    tof_dev.VL53L4CD_ClearInterrupt();
    if (res.range_status == 0 && res.distance_mm > 10 && res.distance_mm < 1000) {
      return res.distance_mm;
    }
    return 9999;
  }
  return prev_mm;
}

void update_loc(float ds_left, float ds_right, float dt) {
  // integrate gyro for heading
  tca_off();
  sensors_event_t a, g, t;
  lsm.getEvent(&a, &g, &t);
  float wz = GYRO_SIGN * (g.gyro.z - gyro_z_bias);
  est_theta = wrap_pi(est_theta + wz * dt);

  // propagate x and y using wheel odometry
  float ds = 0.5f * (ds_left + ds_right);
  est_x += ds * cosf(est_theta);
  est_y += ds * sinf(est_theta);

  // fuse with vive when valid 
  if (rx_pkt.flags & FLAG_VIVE_VALID) {
    float wx, wy;
    if (vive_to_world(rx_pkt.vive_x, rx_pkt.vive_y, wx, wy)) {
      if (hypotf(wx - est_x, wy - est_y) < 0.40f) {
        est_x = 0.70f * est_x + 0.30f * wx;
        est_y = 0.70f * est_y + 0.30f * wy;
      }
    }
  }

  // poll TOFs
  static uint16_t fl_mm = 9999, rl_mm = 9999, r_mm = 9999, f_lo = 9999, f_hi = 9999;
  fl_mm = poll_tof(CH_FL, fl_mm);
  rl_mm = poll_tof(CH_RL, rl_mm);
  r_mm  = poll_tof(CH_R, r_mm);
  f_lo  = poll_tof(CH_FRONT_LOW, f_lo);
  f_hi  = poll_tof(CH_FRONT_HIGH, f_hi);
  tca_off();

  tof_left_mm  = fl_mm;
  tof_rl_mm    = rl_mm;
  tof_right_mm = r_mm;
  tof_front_mm = min(f_lo, f_hi);
}