
#ifndef WEB_CONTROL_H
#define WEB_CONTROL_H

#include <Arduino.h>
#include <WiFi.h>
#include "motor.h"
#define STOP 0

#define FORWARD 1
#define RIGHT 2
#define BACKWARD 3
#define LEFT 4

//WIFI AND PASSWORD
extern const char* SSID;
extern const char* password;

//SERVER AND CLIENT 
extern WiFiServer server;
extern WiFiClient client;

extern const char* body;

//PID CONTROL
extern long tick_count;
extern float revolutions_count;

extern float left_motor_RADS;
extern float right_motor_RADS;

//METHODS FOR WIFI CONTROL
void process_requests();
void setup_wifi();

#endif
