#include "link.h"
#include "motor.h"
#include "wall.h"
#include <string.h>
#include <math.h>

#define LINK_RX_PIN 20
#define LED_PIN 2

uint8_t rx_buf[LINK_FRAME_LEN];
uint8_t received_mode = MODE_MANUAL;
int rx_count = 0;

unsigned long last_frame_ms = 0;
bool link_alive = false;

void setup_link() {
  Serial1.begin(LINK_BAUD, SERIAL_8N1, LINK_RX_PIN, -1);
  rgbLedWrite(LED_PIN, 0, 0, 0);
}

void read_link() {

  while (Serial1.available()) {

    uint8_t b = Serial1.read();

    if (rx_count == 0 && b != LINK_START) {
      continue;
    }

    rx_buf[rx_count] = b;
    rx_count++;

    if (rx_count == LINK_FRAME_LEN) {

      rx_count = 0;

      uint8_t checksum = 0;

      for (int i = 1; i < 10; i++) {
        checksum ^= rx_buf[i];
      }

      float received_left;
      float received_right;

      memcpy(&received_left, &rx_buf[1], sizeof(float));
      memcpy(&received_right, &rx_buf[5], sizeof(float));

      bool valid = (checksum == rx_buf[10] &&
                    rx_buf[9] <= MODE_WALL &&
                    isfinite(received_left) &&
                    isfinite(received_right) &&
                    received_left >= -100.0 &&
                    received_left <= 100.0 &&
                    received_right >= -100.0 &&
                    received_right <= 100.0);

      if (valid) {

        last_frame_ms = millis();
        link_alive = true;
        received_mode = rx_buf[9];

        if (received_mode == MODE_WALL) {
          start_auto();                   
        } else {
          if (is_wall_follow_on()) {
            stop_auto();
          }
          set_speed_targets(received_left, received_right);
        }

        if (received_left != 0 || received_right != 0) {
          rgbLedWrite(LED_PIN, 0, 40, 0);
        } else {
          rgbLedWrite(LED_PIN, 0, 0, 0);
        }

      } else {

        rgbLedWrite(LED_PIN, 40, 0, 0);

      }
    }
  }
}

void check_link_watchdog() {

  if (link_alive && millis() - last_frame_ms > LINK_TIMEOUT_MS) {

    link_alive = false;

    if (is_wall_follow_on()) {
      stop_auto();
    }  

    set_speed_targets(0, 0);

    rgbLedWrite(LED_PIN, 0, 0, 255);
  }
}
