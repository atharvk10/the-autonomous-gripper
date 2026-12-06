#include "tof.h"

// One object per sensor. All stay at 0x29; the mux keeps them separate.
VL53L0X tof_f_low;    // front middle, bottom platform
VL53L0X tof_f_high;   // front middle, 2nd platform
VL53L0X tof_fl;       // front left  (pointing left)
VL53L0X tof_bl;       // back left   (pointing left)
VL53L0X tof_fr;       // front right (pointing right)

// Route the I2C bus to one sensor. Returns false if the mux doesn't answer.
bool mux_select(uint8_t channel) {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << channel);
  return Wire.endTransmission() == 0;
}

// Set up one sensor on its mux channel. Returns true if it's ready.
bool init_tof(VL53L0X &sensor, uint8_t channel, const char *name) {

  if (!mux_select(channel)) {
    Serial.printf("TOF %s: multiplexer not responding (ch %d)\n", name, channel);
    return false;
  }

  sensor.setTimeout(100);           // ms; keeps a dead sensor from freezing the loop

  if (!sensor.init()) {
    Serial.printf("TOF %s: init FAILED (ch %d)\n", name, channel);
    return false;
  }

  sensor.startContinuous();         // measure nonstop; reads grab the latest result
  Serial.printf("TOF %s: OK (ch %d)\n", name, channel);
  return true;
}

void setup_tof() {
  // No Wire.begin() here: setup_tophat() already started the I2C bus.
  int ok = 0;

  ok += init_tof(tof_f_low,  CH_F_LOW,  "F_low");
  ok += init_tof(tof_f_high, CH_F_HIGH, "F_high");
  ok += init_tof(tof_fl,     CH_FL,     "FL");
  ok += init_tof(tof_bl,     CH_BL,     "BL");
  ok += init_tof(tof_fr,     CH_FR,     "FR");

  Serial.printf("TOF: %d/5 OK\n", ok);
}

int read_distance(VL53L0X &sensor, uint8_t channel) {
  
  if (!mux_select(channel)) {
    return 9999;
  } 

  int distance = sensor.readRangeContinuousMillimeters();

  if (sensor.timeoutOccurred() || distance > 8000) {
    return 9999;
  } else {
    return distance;
  }
}

// reads all five sensors and stores the results in shared variables, such as five globals or a small struct declared extern in tof.h
//Call it once per 40 ms cycle, before the active behavior runs.
// Each behavior then uses the stored values instead of calling read_distance() itself.
//ADD THIS FUNCTION ONCE MULTIPLE AUTONOMOUS BEHAVIORS ARE IMPLEMENTED

//void read_all_tofs() {}