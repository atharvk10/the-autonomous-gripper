#include "gripper.h"
#include "link.h"
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// initialize servo driver
Adafruit_PWMServoDriver pca(0x40);

// TODO: calibrate pulse widths 
const uint16_t JAW_OPEN_US     = 1100; // 180 deg servo open angle [calibrate to 45-70 deg]
const uint16_t JAW_CLOSE_US    = 1500; // 180 deg servo closed on cube (0 deg)

// TODO: calibrate cont servo
const uint16_t LIFT_STOP_US    = 1500; 
const uint16_t LIFT_UP_US      = 1750; // spin direction that raises slider
const uint16_t LIFT_DOWN_US    = 1250; // spin direction that lowers slider

const uint16_t WHISKER_HOME_US = 600;
const uint16_t WHISKER_OUT_US  = 1800;

const unsigned long LIFT_TIMEOUT_MS = 4500; 

enum LiftState : uint8_t {
  LIFT_IDLE,
  LIFT_MOVING_HOME,
  LIFT_MOVING_LOW_UP,
  LIFT_MOVING_LOW_DOWN,
  LIFT_MOVING_HIGH
};

enum LiftLevel : uint8_t {
  LEVEL_UNKNOWN,  
  LEVEL_HOME,     // block picking level
  LEVEL_LOW,      // low goal level
  LEVEL_HIGH      // high goal level
};

// initialize gripper system state
static LiftState lift_state = LIFT_IDLE;
static LiftLevel current_level = LEVEL_UNKNOWN;
static uint8_t last_lift_cmd = LIFT_TGT_STOP;
static bool pending_low = false;
static bool lift_fault = false;
static unsigned long lift_start_ms = 0;

// initialize whisker attacker state
static int whisker_step = 0;
static unsigned long last_whisker_ms = 0;

static void drive_lift_us(uint16_t us) {
  pca.writeMicroseconds(SERVO_LIFT_CH, us);
}

void stop_gripper() {
  drive_lift_us(LIFT_STOP_US);
  lift_state = LIFT_IDLE;
  pending_low = false;
}

bool is_lift_idle() {
  return (lift_state == LIFT_IDLE);
}

void setup_gripper() {
  pca.begin();
  pca.setOscillatorFrequency(27000000);
  pca.setPWMFreq(50);

  delay(10);
  pca.writeMicroseconds(SERVO_JAW_CH, JAW_OPEN_US);
  pca.writeMicroseconds(SERVO_LIFT_CH, LIFT_STOP_US);
  pca.writeMicroseconds(SERVO_WHISKER_CH, WHISKER_HOME_US);
}

void update_gripper() {
  // stop all servos if link is lost or health is 0
  if (!link_alive || rx_pkt.health == 0) {
    stop_gripper();
    whisker_step = 0;
    return;
  }

  bool sw_bot = (rx_pkt.flags & FLAG_SW_BOT) != 0;
  bool sw_mid = (rx_pkt.flags & FLAG_SW_MID) != 0;
  bool sw_top = (rx_pkt.flags & FLAG_SW_TOP) != 0;

  // control jaw
  bool jaw_close = (rx_pkt.flags & FLAG_JAW_CLOSE) != 0;
  pca.writeMicroseconds(SERVO_JAW_CH, jaw_close ? JAW_CLOSE_US : JAW_OPEN_US);

  // control whisker attacker 
  if ((rx_pkt.flags & FLAG_WHISKER_ATK) && whisker_step == 0) {
    whisker_step = 4;
    last_whisker_ms = millis() - 500;
  }
  if (whisker_step > 0 && (millis() - last_whisker_ms >= 500)) {
    pca.writeMicroseconds(SERVO_WHISKER_CH,
                        (whisker_step % 2 == 0) ? WHISKER_OUT_US : WHISKER_HOME_US);
    whisker_step--;
    last_whisker_ms = millis();
  }

  // check for new lift command
  uint8_t cmd = rx_pkt.lift_cmd;
  if (cmd != last_lift_cmd) {
    last_lift_cmd = cmd;
    lift_fault = false; 
    pending_low = false;

    if (cmd == LIFT_TGT_STOP) {
      stop_gripper();
      return;
    } else if (cmd == LIFT_TGT_HOME && current_level != LEVEL_HOME) {
      lift_state = LIFT_MOVING_HOME;
      lift_start_ms = millis();
    } else if (cmd == LIFT_TGT_HIGH && current_level != LEVEL_HIGH) {
      lift_state = LIFT_MOVING_HIGH;
      lift_start_ms = millis();
    } else if (cmd == LIFT_TGT_LOW && current_level != LEVEL_LOW) {
      if (current_level == LEVEL_HOME) {
        lift_state = LIFT_MOVING_LOW_UP;
      } else if (current_level == LEVEL_HIGH) {
        lift_state = LIFT_MOVING_LOW_DOWN;
      } else {
        // if unknown position, home to bottom first, then climb to low goal
        pending_low = true;
        lift_state = LIFT_MOVING_HOME;
      }
      lift_start_ms = millis();
    }
  }

  if (lift_state == LIFT_IDLE || lift_fault) {
    drive_lift_us(LIFT_STOP_US);
    return;
  }

  if (millis() - lift_start_ms > LIFT_TIMEOUT_MS) {
    stop_gripper();
    lift_fault = true;
    current_level = LEVEL_UNKNOWN;
    Serial.println("lift timeout");
    return;
  }

  //  lift state machine
  switch (lift_state) {
    case LIFT_MOVING_HOME:
      if (sw_bot) {
        drive_lift_us(LIFT_STOP_US);
        current_level = LEVEL_HOME;
        if (pending_low) {
          pending_low = false;
          lift_state = LIFT_MOVING_LOW_UP;
          lift_start_ms = millis();
        } else {
          lift_state = LIFT_IDLE;
        }
      } else {
        drive_lift_us(LIFT_DOWN_US);
      }
      break;

    case LIFT_MOVING_LOW_UP:
      if (sw_mid) {
        drive_lift_us(LIFT_STOP_US);
        current_level = LEVEL_LOW;
        lift_state = LIFT_IDLE;
      } else if (sw_top) {

        // if mid switch missed, stop at top hard limit
        drive_lift_us(LIFT_STOP_US);
        current_level = LEVEL_HIGH;
        lift_state = LIFT_IDLE;
      } else {
        drive_lift_us(LIFT_UP_US);
      }
      break;

    case LIFT_MOVING_LOW_DOWN:
      if (sw_mid) {
        drive_lift_us(LIFT_STOP_US);
        current_level = LEVEL_LOW;
        lift_state = LIFT_IDLE;
      } else if (sw_bot) {
        // if missed mid switch, stop at bottom hard limit
        drive_lift_us(LIFT_STOP_US);
        current_level = LEVEL_HOME;
        lift_state = LIFT_IDLE;
      } else {
        drive_lift_us(LIFT_DOWN_US);
      }
      break;

    case LIFT_MOVING_HIGH:
      if (sw_top) {
        drive_lift_us(LIFT_STOP_US);
        current_level = LEVEL_HIGH;
        lift_state = LIFT_IDLE;
      } else {
        drive_lift_us(LIFT_UP_US);
      }
      break;

    default:
      stop_gripper();
      break;
  }
}