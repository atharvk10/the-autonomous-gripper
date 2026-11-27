#include "Wire.h"
#include "tophat.h"

#define TOPHAT_SDA 1
#define TOPHAT_SCL 0

// by default all tophat addresses are 0x28
#define TOPHATADDRESS 0x28

uint8_t counter = 0;
uint8_t health = 100;

void setup_tophat() {
  //initializes i2c communication
  Wire.begin(TOPHAT_SDA, TOPHAT_SCL, 40000);
}

// count each WiFi (or Bluetooth) packet sent to the robot
void count_packet() {
  if (counter < 255) {
    counter++;
  }

}

// communicate with tophat at 2 Hz, return robot health
int updateTophat() {
  static unsigned long last_update_ms = 0;

  if (millis() - last_update_ms >= 500) {
    last_update_ms = millis();
    tophat_send(counter);
    counter = 0;
    health = tophat_receive();
    //Serial.printf("TOPHAT: health %d\n", health);   // testing only
  }
  return health;
}

// request health amount from tophat
uint8_t tophat_receive() {
  // used by the ESP to request 1 byte (current SP (0–100)) from the tophat
  Wire.requestFrom((uint8_t)TOPHATADDRESS, (uint8_t)1);
  // returns if the byte is available for retrieval from tophat with read()
  if (Wire.available()) {
    // reads the byte (current SP (0–100)) that was transmitted from tophat to ESP after a call to requestFrom()
    return Wire.read();
  }
  // return last known health value (backup if no new byte was provided)
  return health;
}

// send (from ESP to tophat) the amount of packets used since last send
void tophat_send(uint8_t data) {
  // begins a transmission to the tophat
  Wire.beginTransmission(TOPHATADDRESS);
  // queues bytes for transmission from ESP to tophat
  Wire.write(data);
  // ends transmission to tophat by transmitting the bytes that were queued by write()
  Wire.endTransmission();
}