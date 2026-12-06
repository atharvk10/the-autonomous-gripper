#include "link.h"
#include "webpage.h"
#include "beacon.h"
#include "vive510.h"
#include "tof.h"
#include "wall.h"


void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  setup_link();
  setup_attacker();
  setup_tophat();
  setup_tof();
  setup_beacon();
  setup_vive();
  setup_wifi();
}

void loop() {
  // put your main code here, to run repeatedly:
  process_requests();
  check_browser_timeout();
  link_heartbeat();

  health = updateTophat();
  if (health <= 0 && (last_left != 0 || last_right != 0)) {
    send_command(0, 0);
  }

  check_freq();
  update_attacker();
  //check_vive(); // disabled: blocks loop (delay + sync), breaks 662 Hz
  update_auto();
  check_vive();


  
}
