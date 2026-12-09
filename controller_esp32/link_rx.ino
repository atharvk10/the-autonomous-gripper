#include "link.h"
#include "motor.h"
#include "gripper.h"
#include <string.h>
#include <math.h>

#define LINK_RX_PIN 20
#define LED_PIN     2

LinkPacket rx_pkt = {0};
bool link_alive = false;

static uint8_t rx_buf[sizeof(LinkPacket) + 3];
static size_t  rx_idx = 0;
static unsigned long last_frame_ms = 0;

void setup_link() {
  Serial1.begin(LINK_BAUD, SERIAL_8N1, LINK_RX_PIN, -1);
  rgbLedWrite(LED_PIN, 0, 0, 0);
}

// update shared state
void read_link() {
  const size_t frame_len = sizeof(LinkPacket) + 3;

  while (Serial1.available()) {
    uint8_t b = Serial1.read();

    // sync on 2-byte header
    if (rx_idx == 0) {
      if (b == LINK_HDR_1) rx_buf[rx_idx++] = b;
      continue;
    }
    if (rx_idx == 1) {
      if (b == LINK_HDR_2) {
        rx_buf[rx_idx++] = b;
      } else if (b != LINK_HDR_1) {
        rx_idx = 0;
      }
      continue;
    }

    rx_buf[rx_idx++] = b;

    if (rx_idx == frame_len) {
      rx_idx = 0;

      // verify xor checksum
      uint8_t checksum = 0;
      for (size_t i = 0; i < sizeof(LinkPacket); i++) {
        checksum ^= rx_buf[2 + i];
      }

      if (checksum == rx_buf[frame_len - 1]) {
        LinkPacket tmp;
        memcpy(&tmp, &rx_buf[2], sizeof(LinkPacket));

        bool valid = isfinite(tmp.left_cmd) && isfinite(tmp.right_cmd) &&
                     tmp.left_cmd >= -100.0f && tmp.left_cmd <= 100.0f &&
                     tmp.right_cmd >= -100.0f && tmp.right_cmd <= 100.0f;

        if (valid) {
          rx_pkt = tmp;
          last_frame_ms = millis();
          link_alive = true;

          // stop motors and gripper when health is 0
          if (rx_pkt.health == 0) {
            set_speed_targets(0.0f, 0.0f);
            stop_gripper();
            rgbLedWrite(LED_PIN, 40, 25, 0); // yellow = dead
          } else {
            if (rx_pkt.mode == 0) {
              set_speed_targets(rx_pkt.left_cmd, rx_pkt.right_cmd);
            }
            rgbLedWrite(LED_PIN, 0, 40, 0); // green = good
          }
        }
      } else {
        rgbLedWrite(LED_PIN, 40, 0, 0); // red = bad checksum
      }
    }
  }
}

void check_link_watchdog() {
  if (link_alive && (millis() - last_frame_ms > LINK_TIMEOUT_MS)) {
    link_alive = false;
    set_speed_targets(0.0f, 0.0f);
    stop_gripper();
    rgbLedWrite(LED_PIN, 0, 0, 255); // blue = link lost
  }
}