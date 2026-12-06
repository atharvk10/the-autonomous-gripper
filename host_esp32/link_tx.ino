#include "link.h"
#define LINK_TX_PIN 19

float last_left = 0.0;
float last_right = 0.0;

unsigned long last_send_ms = 0;

void setup_link() {
  // -1 since no RX pin
  Serial1.begin(LINK_BAUD, SERIAL_8N1, -1, LINK_TX_PIN);
}

void send_command(float left, float right) {
  last_left = constrain(left, -100.0f, 100.0f);
  last_right = constrain(right, -100.0f, 100.0f);

  // 10 bytes of info
  uint8_t frame[10] = {LINK_START};

  memcpy(&frame[1], &last_left, sizeof(float));
  memcpy(&frame[5], &last_right, sizeof(float));

  uint8_t checksum = 0;

  for (int i = 1; i < 9; i++) {
    checksum ^= frame[i];
  }

  frame[9] = checksum;

  Serial1.write(frame, 10);
  last_send_ms = millis();

  // For testing
  //Serial.printf("TX: L=%.3f R=%.3f\n", last_left, last_right);
}

void drive(float forward, float turn) {
  float left = forward + turn;
  float right = forward - turn;

  send_command(left,right);
}

void link_heartbeat() {
  if (millis() - last_send_ms >= LINK_HEARTBEAT_MS) {
    send_command(last_left, last_right);
  }
}
