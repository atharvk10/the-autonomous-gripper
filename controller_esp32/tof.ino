#include "tof.h"

// One object per sensor. All stay at 0x29; the mux keeps them separate.
VL53L4CD tof_f_low;    // front middle, bottom platform
VL53L4CD tof_f_high;   // front middle, 2nd platform
VL53L4CD tof_fl;       // front left  (pointing left)
VL53L4CD tof_bl;       // back left   (pointing left)
VL53L4CD tof_fr;       // front right (pointing right)

// Last good reading per mux channel (index = channel 0-7)
static int last_mm[8];
static unsigned long last_update_ms[8];

#define TOF_BUDGET_MS 33    // ranging time per measurement (10-200 ms); new data every ~33 ms
#define TOF_STALE_MS  200   // no new data for this long -> treat sensor as dead

// Route the I2C bus to one sensor. Returns false if the mux doesn't answer.
bool mux_select(uint8_t channel) {
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << channel);
  return Wire.endTransmission() == 0;
}

// Set up one sensor on its mux channel. Returns true if it's ready.
bool init_tof(VL53L4CD &sensor, uint8_t channel, const char *name) {

  if (!mux_select(channel)) {
    Serial.printf("TOF %s: multiplexer not responding (ch %d)\n", name, channel);
    return false;
  }

  sensor.setTimeout(100);           // ms; keeps a dead sensor from freezing the loop

  if (!sensor.init()) {
    Serial.printf("TOF %s: init FAILED (ch %d)\n", name, channel);
    return false;
  }

  sensor.setRangeTiming(TOF_BUDGET_MS, 0);   // 0 = start the next measurement right away
  sensor.startContinuous();                  // measure nonstop; reads grab the latest result
  Serial.printf("TOF %s: OK (ch %d)\n", name, channel);
  return true;
}

void setup_tof() {
  Wire.begin(8, 9, 100000);   // SDA = GPIO 8, SCL = GPIO 9, 100 kHz

  // Start every channel as "no reading" so a failed sensor never reads as 0 mm
  for (int i = 0; i < 8; i++) {
    last_mm[i] = TOF_NONE;
    last_update_ms[i] = 0;
  }

  int ok = 0;

  ok += init_tof(tof_f_low,  CH_F_LOW,  "F_low");
  ok += init_tof(tof_f_high, CH_F_HIGH, "F_high");
  ok += init_tof(tof_fl,     CH_FL,     "FL");
  ok += init_tof(tof_bl,     CH_BL,     "BL");
  ok += init_tof(tof_fr,     CH_FR,     "FR");

  Serial.printf("TOF: %d/5 OK\n", ok);
}

// Non-blocking: grabs a new measurement if one is ready, otherwise returns the last one.
// Returns TOF_NONE (9999) if the reading is invalid or the sensor has stopped updating.
int read_distance(VL53L4CD &sensor, uint8_t channel) {

  if (!mux_select(channel)) {
    return TOF_NONE;
  }

  if (sensor.dataReady()) {
    sensor.read(false);   // safe: data is ready, so this doesn't wait

    // range_status 0 = valid; anything else (nothing in range, weak signal, etc.) = no reading
    if (sensor.ranging_data.range_status == 0) {
      last_mm[channel] = sensor.ranging_data.range_mm;
    } else {
      last_mm[channel] = TOF_NONE;
    }
    last_update_ms[channel] = millis();
  }

  if (millis() - last_update_ms[channel] > TOF_STALE_MS) {
    return TOF_NONE;      // sensor unplugged or never initialized
  }

  return last_mm[channel];
}

// reads all five sensors and stores the results in shared variables, such as five globals or a small struct declared extern in tof.h
// Call it once per 40 ms cycle, before the active behavior runs.
// Each behavior then uses the stored values instead of calling read_distance() itself.
// ADD THIS FUNCTION ONCE MULTIPLE AUTONOMOUS BEHAVIORS ARE IMPLEMENTED

//void read_all_tofs() {}