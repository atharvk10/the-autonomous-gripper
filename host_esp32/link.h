#ifndef LINK_H
#define LINK_H

#include <Arduino.h>

// same on both boards
#define LINK_BAUD 115200
#define LINK_START 0xFF
#define LINK_TIMEOUT_MS 300
#define LINK_HEARTBEAT_MS 100

extern float last_left;
extern float last_right;

// Top board functions (defined in link_tx.ino)
void setup_link();
void send_command(float left, float right);
void link_heartbeat();
void drive(float forward, float turn);

// Bottom board functions (defined in link_rx.ino)
void read_link();
void check_link_watchdog();

#endif
