#ifndef LINK_H
#define LINK_H

#include <Arduino.h>

extern float last_left;
extern float last_right;

// same on both boards
#define LINK_BAUD  115200
#define LINK_HDR_1  0xAA
#define LINK_HDR_2  0x55
#define LINK_SEND_MS  15    
#define LINK_TIMEOUT_MS 300

#define send_command set_drive_cmd

#define FLAG_VIVE_VALID  (1 << 3) // 1 = vive locked and within valid range
#define FLAG_BEACON_HIGH (1 << 4) // 0 = 25 hz (low goal), 1 = 662 hz (high goal)
#define FLAG_JAW_CLOSE  (1 << 5) // 0 = jaw open, 1 = jaw closed
#define FLAG_WHISKER_ATK (1 << 6) // 1 = trigger whisker attack sweep
#define FLAG_TEAM_BLUE  (1 << 7) // 0 = red side, 1 = blue side

// packed 28-byte payload
struct __attribute__((packed)) LinkPacket {
  float left_cmd;     // -100 to 100%
  float right_cmd;    // -100 to 100%
  uint16_t vive_x;  // vive_x_filt (0 if invalid)
  uint16_t vive_y;   // vive_y_filt (0 if invalid)
  uint16_t tgt_u[3]; // 3 webpage-entered raw vive x targets
  uint16_t tgt_v[3]; // 3 webpage-entered raw vive y targets
  uint8_t  health;
  uint8_t  flags;  // vive valid, beacon, jaw, whisker, team
  uint8_t  mode;  // 0=manual, 1=3vive, 2=low, 3=high(ramp), 4=beacon+score, 5=wall, 6=find_beacon
  uint8_t  beacon_code;  // 0 = no signal, 1 = 25 Hz (low), 2 = 662 Hz (high)
};

// shared state on bottom board
extern LinkPacket rx_pkt;
extern bool link_alive;

// top board functions (link_tx.ino)
void setup_link();
void send_link_packet();
void set_drive_cmd(float left, float right);
void set_jaw_closed(bool closed);
void trigger_whisker();
void set_mode(uint8_t m);
void set_team_blue(bool is_blue);
void set_vive_targets(uint16_t u1, uint16_t v1, uint16_t u2, uint16_t v2, uint16_t u3, uint16_t v3);

// bottom board functions (link_rx.ino)
void read_link();
void check_link_watchdog();

#endif