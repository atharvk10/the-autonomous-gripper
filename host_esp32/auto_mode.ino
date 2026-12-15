#include "auto_mode.h"
#include "link.h"
#include "tophat.h"


void start_auto() {
  if (health == 0 || link_mode == MODE_WALL) {
    return;
  }
  set_link_mode(MODE_WALL);
}

void stop_auto() {
  set_link_mode(MODE_MANUAL);
}

bool is_wall_follow_on() {
  return link_mode == MODE_WALL;
}