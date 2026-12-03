
#ifndef WEB_CONTROL_H
#define WEB_CONTROL_H

#include <Arduino.h>
#include <WiFi.h>
//#include "motor.h"
#include "link.h"
#include "tophat.h"

#include "beacon.h"
#include "vive2test.h"


//WIFI AND PASSWORD
extern const char* SSID;
extern const char* password;

//SERVER AND CLIENT 
extern WiFiServer server;
//extern WiFiClient client;

extern const char* body;

//PID CONTROL
//extern long tick_count;
//extern float revolutions_count;

//METHODS FOR WIFI CONTROL
void process_requests();
void setup_wifi();
void check_browser_timeout();

//WHISKER SWITCH ATTACKER
void setup_attacker();
void update_attacker();

#endif
