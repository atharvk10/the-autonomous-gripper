#include "link.h"
#include "webpage.h"
#include "beacon.h"
#include "vive2test.h"

void setup() {
  Serial.begin(115200);
  setup_link();
  setup_tophat();
  setup_beacon();
  setup_vive();
  setup_wifi();
}

void loop() {
  process_requests();
  check_browser_timeout();

  health = updateTophat();
  if (health <= 0 && (last_left != 0 || last_right != 0)) {
    send_command(0, 0);
  }

  check_freq();
  check_vive();
  send_link_packet();
}