#include "vive2test.h"
#include "vive510.h"

#define VIVE_SIGNAL_PIN 18
Vive510 vive1(VIVE_SIGNAL_PIN);

uint16_t vive_x = 0;
uint16_t vive_y = 0;
uint16_t vive_x_filt = 0;
uint16_t vive_y_filt = 0;
bool vive_is_valid = false;

static uint32_t med3filt(uint32_t a, uint32_t b, uint32_t c) {
  if ((a <= b) && (a <= c)) return (b <= c) ? b : c;
  else if ((b <= a) && (b <= c)) 
  return (a <= c) ? a : c;
  else return (a <= b) ? a : b;
}

void setup_vive() {
  vive1.begin();
}

void check_vive() {
  static unsigned long last_sync_ms = 0;

  if (vive1.status() == VIVE_RECEIVING) {
    static uint16_t x0 = 0, y0 = 0, oldx1 = 0, oldx2 = 0, oldy1 = 0, oldy2 = 0;
    oldx2 = oldx1; oldy2 = oldy1;
    oldx1 = x0;    oldy1 = y0;

    x0 = vive1.xCoord();
    y0 = vive1.yCoord();

    uint16_t fx = med3filt(x0, oldx1, oldx2);
    uint16_t fy = med3filt(y0, oldy1, oldy2);

    if (fx >= 1000 && fx <= 8000 && fy >= 1000 && fy <= 8000) {
      vive_x_filt = fx;
      vive_y_filt = fy;
      vive_x = fx;
      vive_y = fy;
      vive_is_valid = true;
    } else {
      vive_is_valid = false;
    }
  } else {
    vive_is_valid = false;
    if (millis() - last_sync_ms > 200) {
      last_sync_ms = millis();
      vive1.sync(5);
    }
  }
}