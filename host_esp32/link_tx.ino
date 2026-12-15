#include "link.h"
#define LINK_TX_PIN 19

float last_left = 0.0;
float last_right = 0.0;

uint8_t link_mode = MODE_MANUAL;

unsigned long last_send_ms = 0;

void setup_link() {
  // -1 since no RX pin
  Serial1.begin(LINK_BAUD, SERIAL_8N1, -1, LINK_TX_PIN);
}

void send_command(float left, float right) {
  last_left = constrain(left, -100.0f, 100.0f);
  last_right = constrain(right, -100.0f, 100.0f);

  // 11 bytes of info
  uint8_t frame[LINK_FRAME_LEN] = {LINK_START};

  memcpy(&frame[1], &last_left, sizeof(float));
  memcpy(&frame[5], &last_right, sizeof(float));
  frame[9] = link_mode;

  uint8_t checksum = 0;
  for (int i = 1; i < 10; i++) {
    checksum ^= frame[i];
  }
  frame[10] = checksum;

  Serial1.write(frame, LINK_FRAME_LEN);
  last_send_ms = millis();

  // For testing
  //Serial.printf("TX: L=%.3f R=%.3f\n", last_left, last_right);
}

void set_link_mode(uint8_t mode) {
  link_mode = mode;
  send_command(0, 0);
}

void link_heartbeat() {
  if (millis() - last_send_ms >= LINK_HEARTBEAT_MS) {
    send_command(last_left, last_right);
  }
}
