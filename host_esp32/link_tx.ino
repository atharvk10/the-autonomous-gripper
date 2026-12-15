#include "link.h"
#include "tophat.h"
#include "beacon.h"
#include "vive2test.h"

#define LINK_TX_PIN 19

float last_left  = 0.0f;
float last_right = 0.0f;

LinkPacket tx_pkt = {0};
unsigned long last_send_ms = 0;

void setup_link() {
  Serial1.begin(LINK_BAUD, SERIAL_8N1, -1, LINK_TX_PIN);
  tx_pkt.health = 100;
}

void set_mode(uint8_t m) {
  tx_pkt.mode = m;
}

void set_team_blue(bool is_blue) {
  if (is_blue) {tx_pkt.flags |= FLAG_TEAM_BLUE;}
  else {tx_pkt.flags &= ~FLAG_TEAM_BLUE;}
}

void set_drive_cmd(float left, float right) {
  last_left = constrain(left,  -100.0f, 100.0f);
  last_right = constrain(right, -100.0f, 100.0f);
  tx_pkt.left_cmd  = last_left;
  tx_pkt.right_cmd = last_right;
}

void set_jaw_closed(bool closed) {
  if (closed) { tx_pkt.flags |= FLAG_JAW_CLOSE; }
  else        { tx_pkt.flags &= ~FLAG_JAW_CLOSE; }
}

void trigger_whisker() {
  tx_pkt.flags |= FLAG_WHISKER_ATK;
}

void set_vive_targets(uint16_t u1, uint16_t v1, uint16_t u2, uint16_t v2, uint16_t u3, uint16_t v3) {
  tx_pkt.tgt_u[0] = u1; tx_pkt.tgt_v[0] = v1;
  tx_pkt.tgt_u[1] = u2; tx_pkt.tgt_v[1] = v2;
  tx_pkt.tgt_u[2] = u3; tx_pkt.tgt_v[2] = v3;
}

void send_link_packet() {
  if (millis() - last_send_ms < LINK_SEND_MS) return;
  last_send_ms = millis();

  // preserve latched flags (jaw, whisker, team side)
  uint8_t flags = tx_pkt.flags & (FLAG_JAW_CLOSE | FLAG_WHISKER_ATK | FLAG_TEAM_BLUE);
  if (vive_is_valid)    flags |= FLAG_VIVE_VALID;
  if (beacon_code == 2) flags |= FLAG_BEACON_HIGH;

  tx_pkt.flags = flags;
  tx_pkt.health = health;
  tx_pkt.vive_x = vive_x_filt;
  tx_pkt.vive_y  = vive_y_filt;
  tx_pkt.beacon_code = beacon_code;

  if (tx_pkt.health == 0) {
    tx_pkt.left_cmd = 0.0f;
    tx_pkt.right_cmd = 0.0f;
  }

  // assemble frame: [0xAA, 0x55, payload(28), checksum(1)]
  uint8_t frame[sizeof(LinkPacket) + 3];
  frame[0] = LINK_HDR_1;
  frame[1] = LINK_HDR_2;
  memcpy(&frame[2], &tx_pkt, sizeof(LinkPacket));

  uint8_t checksum = 0;
  for (size_t i = 0; i < sizeof(LinkPacket); i++) {
    checksum ^= frame[2 + i];
  }
  frame[sizeof(LinkPacket) + 2] = checksum;

  Serial1.write(frame, sizeof(frame));

  // clear whisker trigger 
  tx_pkt.flags &= ~FLAG_WHISKER_ATK;
}