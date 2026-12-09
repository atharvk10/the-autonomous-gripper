
#include "link.h"
#include "tophat.h"

#define LINK_TX_PIN 19

// limit switch pins on top ESP (NO pin)
#define SW_BOT_PIN  5
#define SW_MID_PIN  6
#define SW_TOP_PIN  7


float last_left = 0.0;
float last_right = 0.0;

void setup_link() {
  // -1 since no RX pin
  Serial1.begin(LINK_BAUD, SERIAL_8N1, -1, LINK_TX_PIN);
}

// external state from beacon.ino and vive2test.ino
extern int beacon_state;
extern uint16_t vive_x_filt;
extern uint16_t vive_y_filt;
extern bool vive_is_valid;

LinkPacket tx_pkt = {0};
unsigned long last_send_ms = 0;

void setup_link() {
  Serial1.begin(LINK_BAUD, SERIAL_8N1, -1, LINK_TX_PIN);
  // initialize limit switch input pins
  pinMode(SW_BOT_PIN, INPUT_PULLUP);
  pinMode(SW_MID_PIN, INPUT_PULLUP);
  pinMode(SW_TOP_PIN, INPUT_PULLUP);

  tx_pkt.health = 100;
  tx_pkt.lift_cmd = LIFT_TGT_STOP;
}

// set velocity commands
void set_drive_cmd(float left, float right) {
  tx_pkt.left_cmd  = constrain(left, -100.0f, 100.0f);
  tx_pkt.right_cmd = constrain(right, -100.0f, 100.0f);
}

// set lift servo command
void set_lift_cmd(uint8_t target) {
  tx_pkt.lift_cmd = target;
}

// set jaw servo command
void set_jaw_closed(bool closed) {
  if (closed) { tx_pkt.flags |= FLAG_JAW_CLOSE; }
  else        { tx_pkt.flags &= ~FLAG_JAW_CLOSE; }
}

// set whisker attacker servo command
void trigger_whisker() {
  tx_pkt.flags |= FLAG_WHISKER_ATK;
}

void send_link_packet() {
  if (millis() - last_send_ms < LINK_SEND_MS) return;
  last_send_ms = millis();

  // read active-low limit switches
  uint8_t flags = tx_pkt.flags & (FLAG_JAW_CLOSE | FLAG_WHISKER_ATK);
  if (digitalRead(SW_BOT_PIN) == LOW) flags |= FLAG_SW_BOT;
  if (digitalRead(SW_MID_PIN) == LOW) flags |= FLAG_SW_MID;
  if (digitalRead(SW_TOP_PIN) == LOW) flags |= FLAG_SW_TOP;

  if (vive_is_valid) flags |= FLAG_VIVE_VALID;
  if (beacon_state == 1) flags |= FLAG_BEACON_HIGH;

  tx_pkt.flags  = flags;
  tx_pkt.health = health;
  tx_pkt.vive_x = vive_x_filt;
  tx_pkt.vive_y = vive_y_filt;

  // stop motors when health is 0
  if (tx_pkt.health == 0) {
    tx_pkt.left_cmd  = 0.0f;
    tx_pkt.right_cmd = 0.0f;
  }

  // assemble 19-byte frame [header (2), payload (16), checksum (1)]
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

  // clear whisker trigger after sending
  tx_pkt.flags &= ~FLAG_WHISKER_ATK;
}
