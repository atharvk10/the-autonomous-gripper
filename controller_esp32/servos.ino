#include "servos.h"
#include "link.h"
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pca(0x40);

// jaw servo 
const uint16_t JAW_CLOSE_US = 1800; // jaw closed on cube
const uint16_t JAW_OPEN_US  = 2000; // jaw open

// whisker attacker servo 
const uint16_t WHISKER_HOME_US = 500;  // retracted
const uint16_t WHISKER_OUT_US  = 2000; // extended 
const unsigned long WHISKER_STEP_MS = 500;

static int whisker_step = 0;
static unsigned long last_whisker_ms = 0;

void stop_gripper() {
  whisker_step = 0;
  pca.writeMicroseconds(SERVO_WHISKER_CH, WHISKER_HOME_US);
}

void setup_gripper() {
  pca.begin();
  pca.setOscillatorFrequency(27000000);
  pca.setPWMFreq(50);

  delay(10);
  pca.writeMicroseconds(SERVO_JAW_CH, JAW_OPEN_US);
  pca.writeMicroseconds(SERVO_WHISKER_CH, WHISKER_HOME_US);
}

void update_gripper(bool cmd_jaw_close) {
  // immobilize whisker if link lost or tophat health is 0
  if (!link_alive || rx_pkt.health == 0) {
    stop_gripper();
    return;
  }

  // jaw control 
  pca.writeMicroseconds(SERVO_JAW_CH, cmd_jaw_close ? JAW_CLOSE_US : JAW_OPEN_US);

  // whisker attacker sweep
  if ((rx_pkt.flags & FLAG_WHISKER_ATK) && whisker_step == 0) {
    whisker_step = 4;
    last_whisker_ms = millis() - WHISKER_STEP_MS;
  }
  if (whisker_step > 0 && (millis() - last_whisker_ms >= WHISKER_STEP_MS)) {
    pca.writeMicroseconds(SERVO_WHISKER_CH,
                          (whisker_step % 2 == 0) ? WHISKER_OUT_US : WHISKER_HOME_US);
    whisker_step--;
    last_whisker_ms = millis();
  }
}