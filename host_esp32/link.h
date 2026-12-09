#ifndef LINK_H
#define LINK_H

#include <Arduino.h>

extern float last_left;
extern float last_right;

// same on both boards
#define LINK_BAUD        115200
#define LINK_HDR_1       0xAA
#define LINK_HDR_2       0x55
#define LINK_SEND_MS     10    // 100 hz update rate
#define LINK_TIMEOUT_MS  300  

// bitmasks for LinkPacket.flags
#define FLAG_SW_BOT      (1 << 0) // 1 = bottom limit switch pressed
#define FLAG_SW_MID      (1 << 1) // 1 = low-goal limit switch pressed
#define FLAG_SW_TOP      (1 << 2) // 1 = top limit switch pressed
#define FLAG_VIVE_VALID  (1 << 3) // 1 = vive locked and within valid range
#define FLAG_BEACON_HIGH (1 << 4) // 0 = 25 hz (low goal), 1 = 662 hz (high goal)
#define FLAG_JAW_CLOSE   (1 << 5) // 0 = jaw open, 1 = jaw closed
#define FLAG_WHISKER_ATK (1 << 6) // 1 = trigger whisker attack sweep

// lift target commands (LinkPacket.lift_cmd)
enum LiftTarget : uint8_t {
  LIFT_TGT_STOP = 0,
  LIFT_TGT_HOME = 1, // picking height (~25 mm jaw bottom)
  LIFT_TGT_LOW  = 2, // low goal height (~75 mm jaw bottom)
  LIFT_TGT_HIGH = 3  // high goal height (~225 mm jaw bottom)
};

// packed 16-byte payload 
struct __attribute__((packed)) LinkPacket {
  float    left_cmd;   // -100 to 100%
  float    right_cmd;  // -100 to 100%
  uint16_t vive_x;     // vive_x_filt (0 if invalid)
  uint16_t vive_y;     // vive_y_filt (0 if invalid)
  uint8_t  health;     
  uint8_t  flags;      // limit switches, vive valid, beacon, jaw, whisker
  uint8_t  mode;       // task ID (0 = manual)
  uint8_t  lift_cmd;   // LiftTarget enum
};

// shared state on bottom board 
extern LinkPacket rx_pkt;
extern bool link_alive;

// top board functions (link_tx.ino)
void setup_link();
void send_link_packet();
void set_drive_cmd(float left, float right);
void set_lift_cmd(uint8_t target);
void set_jaw_closed(bool closed);
void trigger_whisker();

// bottom board functions (link_rx.ino)
void read_link();      // update shared state
void check_link_watchdog();

#endif