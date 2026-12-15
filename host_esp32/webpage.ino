#include "webpage.h"
//#include "motor.h"

#include <ESP32Servo.h>
#define ATTACK 6

Servo whisker_servo;
#define SWEEP_OUT 120      
#define SWEEP_HOME 0         
#define SWEEP_STEP_MS 500    

int sweep_step = 0;         
unsigned long last_sweep_ms = 0;


// CREATING SSID AND PASSWORD FOR ROBOT
const char* SSID = "GROUP_5_ROBOT";
const char* password = "groupfive";

WiFiServer server(80);

// HTML, CSS, AND JAVASCRIPT CODE

const char* body = R"rawliteral(
<!DOCTYPE html>
<html>

<head>

  <title>Robot Joystick Control</title>

  <meta name="viewport"
        content="width=device-width, initial-scale=1">

  <style>

    body {
      font-family: Arial, sans-serif;
      text-align: center;
      background-color: #eef1f5;
      margin: 0;
      padding: 20px;
    }

    .container {
      background: white;
      max-width: 450px;
      margin: auto;
      padding: 25px;
      border-radius: 15px;
      box-shadow: 0 4px 12px rgba(0,0,0,0.15);
    }

    h1 {
      color: #263238;
    }

    h3 {
      color: #37474f;
      margin-top: 25px;
    }

    /* JOYSTICK BACKGROUND */

    .joystick-area {
      width: 240px;
      height: 240px;
      background: #dce3eb;
      border-radius: 50%;
      margin: 25px auto;
      position: relative;
      touch-action: none;
      user-select: none;
      border: 3px solid #b0bec5;
    }

    /* JOYSTICK HANDLE */

    .joystick {
      width: 85px;
      height: 85px;
      background: #2196F3;
      border-radius: 50%;
      position: absolute;

      left: 50%;
      top: 50%;

      transform: translate(-50%, -50%);

      box-shadow: 0 4px 8px rgba(0,0,0,0.25);

      cursor: grab;
    }

    .joystick:active {
      background: #1565C0;
    }

    #status {
      color: #607d8b;
      font-size: 15px;
      margin-top: 20px;
    }

    #coordinates {
      color: #607d8b;
      font-size: 14px;
      margin-top: 10px;
    }

    .stop {
      background: #f44336;
      color: white;
      border: none;
      border-radius: 10px;
      padding: 12px 30px;
      font-size: 16px;
      font-weight: bold;
      margin-top: 15px;
      cursor: pointer;
    }

    .stop:active {
      background: #c62828;
    }

    .auto {
      background: #FF9800;
      color: white;
      border: none;
      border-radius: 10px;
      padding: 12px 30px;
      font-size: 16px;
      font-weight: bold;
      margin-top: 15px;
      cursor: pointer;
    }

    .auto.on {
      background: #4CAF50;
    }

    button:disabled {
      background: #b0bec5 !important;
      cursor: not-allowed;
    }

    .joystick-area.locked {
      opacity: 0.4;
    }

    .freq-box {
      display: inline-block;
      min-width: 140px;
      padding: 10px 20px;
      border-radius: 10px;
      font-weight: bold;
      color: white;
      background: #9e9e9e;
    }

    #viveCoords {
      color: #607d8b;
      font-size: 14px;
      margin-top: 10px;
    }

  </style>

</head>


<body>

<div class="container">

  <h1>Robot Control</h1>

  <h3>Joystick Control</h3>

  <p>Move the joystick to control the robot.</p>

  <div class="joystick-area" id="joystickArea">

    <div class="joystick" id="joystick"></div>

  </div>

  <div id="status">
    Robot stopped
  </div>

  <div id="coordinates">
    X: 0 | Y: 0
  </div>

  <button class="stop" id="whiskerBtn"
          style="background:#2196F3"
          onclick="pressWhisker()">
    WHISKER
  </button>

  <button class="auto" id="autoBtn" onclick="toggleAuto()">
    WALL FOLLOW
  </button>

  <h3>Beacon Frequency</h3>
  <div id="freqBox" class="freq-box">No signal</div>

  <h3>Vive Location</h3>
  <div id="viveCoords">X: 0 | Y: 0</div>

</div>


<script>

// JOYSTICK ELEMENTS

const joystickArea =
  document.getElementById("joystickArea");

const joystick =
  document.getElementById("joystick");


// JOYSTICK VARIABLES

let joystickX = 0;
let joystickY = 0;

let isDragging = false;

let autoOn = false;     // set from /STATUS (robot is the source of truth)
let sweeping = false;   // whisker mid-motion, from /STATUS

const radius = 75;


// UPDATE JOYSTICK POSITION

function moveJoystick(event) {

  if (!isDragging) return;

  const rect = joystickArea.getBoundingClientRect();

  const centerX = rect.left + rect.width / 2;
  const centerY = rect.top + rect.height / 2;

  let x = event.clientX - centerX;
  let y = event.clientY - centerY;

  // LIMIT JOYSTICK MOVEMENT TO CIRCLE

  let distance = Math.sqrt(x*x + y*y);

  if (distance > radius) {

    x = x * radius / distance;
    y = y * radius / distance;

  }

  // CONVERT TO -100 TO +100

  joystickX = Math.round(x / radius * 100);

  joystickY = Math.round(-y / radius * 100);

  // UPDATE VISUAL POSITION

  joystick.style.left =
    (50 + x / 240 * 100) + "%";

  joystick.style.top =
    (50 + y / 240 * 100) + "%";


  // UPDATE COORDINATES

  document.getElementById("coordinates").innerHTML =
    "X: " + joystickX + " | Y: " + joystickY;


  // UPDATE STATUS

  if (Math.abs(joystickX) < 5 &&
      Math.abs(joystickY) < 5) {

    document.getElementById("status").innerHTML =
      "Robot stopped";

  }

  else {

    document.getElementById("status").innerHTML =
      "Robot moving";

  }

}


// START JOYSTICK MOVEMENT

joystickArea.addEventListener("pointerdown", function(event) {

  if (autoOn) return;   // joystick disabled during wall following

  isDragging = true;

  updateButtons();

  joystickArea.setPointerCapture(event.pointerId);

  moveJoystick(event);

});


// CONTINUE JOYSTICK MOVEMENT

joystickArea.addEventListener("pointermove", function(event) {

  moveJoystick(event);

});


// RELEASE JOYSTICK

function releaseJoystick() {

  isDragging = false;

  joystickX = 0;
  joystickY = 0;

  joystick.style.left = "50%";
  joystick.style.top = "50%";

  document.getElementById("coordinates").innerHTML =
    "X: 0 | Y: 0";

  document.getElementById("status").innerHTML =
    "Robot stopped";

  if (!autoOn) sendJoystick();

  updateButtons();
}

joystickArea.addEventListener("pointerup", releaseJoystick);

joystickArea.addEventListener("pointercancel", releaseJoystick);


// SEND JOYSTICK DATA TO ESP32

let requestInProgress = false;
let pendingRequest = false;


// PACKET SAVING SETTINGS

const STEP = 10;            // speed resolution sent to robot (5 = finer, more packets)

let lastSentX = 0;
let lastSentY = 0;

function quantize(v) {
  return Math.round(v / STEP) * STEP;
}

function sendJoystick() {

  if (requestInProgress) {
    pendingRequest = true;
    return;
  }

  requestInProgress = true;

  const qx = quantize(joystickX);
  const qy = quantize(joystickY);

  lastSentX = qx;
  lastSentY = qy;

  fetch("/JOYSTICK?x=" + qx +
        "&y=" + qy)

    .catch(error => {
      console.log("Connection error:", error);
      lastSentX = null;
    })

    .finally(() => {

      requestInProgress = false;

      if (pendingRequest) {
        pendingRequest = false;
        sendJoystick();
      }

    });

}


// CHECK EVERY 100 ms, BUT ONLY SEND IF CHANGED

setInterval(function() {

  if (autoOn) return;

  if (!isDragging && lastSentX !== null) return;

  const changed = (lastSentX === null ||
                   Math.abs(joystickX - lastSentX) > STEP * 0.75 ||
                   Math.abs(joystickY - lastSentY) > STEP * 0.75);

  if (changed) {
    sendJoystick();
  }

}, 100);


// STOP BUTTON (removed for now)

// function stopRobot() {

//   joystickX = 0;
//   joystickY = 0;

//   isDragging = false;

//   joystick.style.left = "50%";
//   joystick.style.top = "50%";

//   document.getElementById("coordinates").innerHTML =
//     "X: 0 | Y: 0";

//   document.getElementById("status").innerHTML =
//     "Robot stopped";

//   sendJoystick();

// }


// WHISKER BUTTON

function pressWhisker() {
  if (autoOn) return;
  fetch("/WHISKER");
}


// WALL FOLLOW BUTTON

function toggleAuto() {
  if (isDragging) return;
  if (!autoOn && sweeping) return;

  fetch(autoOn ? "/AUTO_OFF" : "/AUTO_ON")
    .then(() => updateStatus())          // refresh button right away
    .catch(error => console.log("Auto error:", error));
}


// ENABLE/DISABLE CONTROLS BASED ON ROBOT STATE

function updateButtons() {
  const autoBtn = document.getElementById("autoBtn");
  const whiskerBtn = document.getElementById("whiskerBtn");

  autoBtn.innerHTML = autoOn ? "STOP WALL FOLLOW" : "WALL FOLLOW";
  autoBtn.classList.toggle("on", autoOn);
  autoBtn.disabled = !autoOn && (isDragging || sweeping);

  whiskerBtn.disabled = autoOn || sweeping;

  joystickArea.classList.toggle("locked", autoOn);
}


// POLL BEACON + VIVE STATUS EVERY 500 ms

function updateStatus() {

  fetch("/STATUS")
    .then(r => r.json())
    .then(d => {

      const box = document.getElementById("freqBox");

      if (d.freq == 662) {
        box.innerHTML = "662 Hz";
        box.style.background = "#4CAF50";   // green
      }
      else if (d.freq == 25) {
        box.innerHTML = "25 Hz";
        box.style.background = "#f44336";   // red
      }
      else {
        box.innerHTML = "No signal";
        box.style.background = "#9e9e9e";   // grey
      }

      document.getElementById("viveCoords").innerHTML =
        "X: " + d.x + " | Y: " + d.y;
      
      autoOn = (d.auto == 1);
      sweeping = (d.sweep == 1);
      updateButtons();
    })
    .catch(error => {
      console.log("Status error:", error);
    });

}

updateStatus();   
setInterval(updateStatus, 500);

</script>

</body>
</html>

)rawliteral";

unsigned long last_joystick_ms = 0;

// WIFI SETUP
void setup_wifi() {

  // 1. LAUNCH ACCESS POINT
  WiFi.softAP(SSID, password);
  Serial.println("\nAP IP address: http://");
  Serial.print(WiFi.softAPIP());

  // 2. STARTING SERVER
  server.begin();

}


// PROCESS WIFI REQUESTS
void process_requests() {

  // 1. CREATE CLIENT OBJECT
  WiFiClient client = server.available();

  if (!client) return;

  // 2. WAIT FOR REQUEST
  unsigned long wait_start = millis();
  while (client.connected() && !client.available() && millis() - wait_start < 20) {
    delay(1);
  }
  if (!client.available()) { 
    client.stop();
    return;
  }

  // 3. READ REQUEST
  String requestLine = client.readStringUntil('\r');
  if (!requestLine.startsWith("GET /STATUS")) {
    count_packet();
  }

  // 4. SEND WEBPAGE
  if (requestLine.startsWith("GET / ")) {

    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();

    client.print(body);

  }

  // 5. JOYSTICK CONTROL
  else if (requestLine.startsWith("GET /JOYSTICK")) {

    if (!is_wall_follow_on()) {

      // 1. GETTING X AND Y VALUES
      int xIndex = requestLine.indexOf("x=");
      int yIndex = requestLine.indexOf("y=");

      float x_speed = 0;
      float y_speed = 0;

      if (xIndex != -1) x_speed = requestLine.substring(xIndex + 2).toFloat();
      if (yIndex != -1) y_speed = requestLine.substring(yIndex + 2).toFloat();

      x_speed = constrain(x_speed, -100.0, 100.0);
      y_speed = constrain(y_speed, -100.0, 100.0);

      // 2. ROBOT CONSTANTS
      const float WHEEL_R = 0.030; // wheel radius (m)
      const float TRACK_L = 0.195; // wheel separation l (m) (measured yesterday)
      const float OMEGA_MAX = 13.95; // max wheel speed (rad/s) - same as in motor.ino
      const float V_MAX = OMEGA_MAX * WHEEL_R; // max body speed (m/s)
      const float DEADZONE = 10.0;   

      // as a fraction of V_MAX. 0.3 = gentle arcs, 0.5 = moderate, 1.0 = pivot-heavy.
      const float TURN_RATIO = 0.4;
      const float W_MAX = 2.0 * TURN_RATIO * V_MAX / TRACK_L; // max body turn rate (rad/s)

      float left_motor_speed = 0;
      float right_motor_speed = 0;

      if (sqrt(x_speed * x_speed + y_speed * y_speed) >= DEADZONE) {

        // 3. STICK -> BODY MOTION
        float v = (y_speed / 100.0) * V_MAX;  // forward speed (m/s)
        float w = -(x_speed / 100.0) * W_MAX;  // turn rate (rad/s) (negative sign for proper turning direction)

        // 4. APPLYING EQUATIONS
        float Vr = v + w * TRACK_L / 2.0;
        float Vl = v - w * TRACK_L / 2.0;

        // 5. WHEEL LINEAR SPEED -> WHEEL ANGULAR SPEED (rad/s)
        float wheel_r = Vr / WHEEL_R;
        float wheel_l = Vl / WHEEL_R;

        // 6. IF EITHER WHEEL EXCEEDS ITS LIMIT, SCALE BOTH
        float peak = max(fabs(wheel_l), fabs(wheel_r));
        if (peak > OMEGA_MAX) {
          wheel_l *= OMEGA_MAX / peak;
          wheel_r *= OMEGA_MAX / peak;
        }

        // 7. BACK TO PERCENT FOR set_speed_targets
        left_motor_speed = -(wheel_l / OMEGA_MAX) * 100.0; 
        right_motor_speed = -(wheel_r / OMEGA_MAX) * 100.0;
      }

      if (health == 0) {
        send_command(0, 0);
      } else {
        send_command(left_motor_speed, right_motor_speed);
      }
      last_joystick_ms = millis();
    }

    // 8. SEND RESPONSE
    client.println("HTTP/1.1 200 OK");
    client.println("Connection: close");
    client.println();
    client.println("OK");
  }

  // 6. ATTACKER TOGGLE
  else if (requestLine.startsWith("GET /WHISKER")) {
      if (sweep_step == 0 && !is_wall_follow_on()) {                        
      sweep_step = 4;                               
      last_sweep_ms = millis() - SWEEP_STEP_MS;    
    }

    client.println("HTTP/1.1 200 OK");
    client.println("Connection: close");
    client.println();
    client.println("OK");
  }

  // 7. WALL FOLLOW ON (only if stopped and whisker idle)
  else if (requestLine.startsWith("GET /AUTO_ON")) {
    if (last_left == 0 && last_right == 0 && sweep_step == 0) {
      start_auto();                     // also refuses if health == 0
    }
    client.println("HTTP/1.1 200 OK");
    client.println("Connection: close");
    client.println();
    client.println("OK");
  }

  // 8. WALL FOLLOW OFF
  else if (requestLine.startsWith("GET /AUTO_OFF")) {
    stop_auto();                        // sets IDLE and sends (0, 0)
    client.println("HTTP/1.1 200 OK");
    client.println("Connection: close");
    client.println();
    client.println("OK");
  }

  // 7. STATUS (BEACON + VIVE)
  else if (requestLine.startsWith("GET /STATUS")) {
    last_joystick_ms = millis();
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: application/json");
    client.println("Connection: close");
    client.println();
    client.print("{\"freq\":");  client.print(beacon_freq);
    client.print(",\"x\":");     client.print(vive_x);
    client.print(",\"y\":");     client.print(vive_y);
    client.print(",\"auto\":");  client.print(is_wall_follow_on() ? 1 : 0);
    client.print(",\"sweep\":"); client.print(sweep_step > 0 ? 1 : 0);
    client.println("}");
  }
  
  // 8. CLOSE CLIENT
  client.stop();
}

void setup_attacker() {
  whisker_servo.setPeriodHertz(50);            
  whisker_servo.attach(ATTACK, 500, 2400);  
  whisker_servo.write(SWEEP_HOME);                        
}

void update_attacker() {
  if (health == 0) {                       // dead: park the whisker and stop the sequence
    if (sweep_step != 0) {
      sweep_step = 0;
      whisker_servo.write(SWEEP_HOME);
    }
    return;
  }

  if (sweep_step <= 0) return;             // no sweep in progress
  if (millis() - last_sweep_ms < SWEEP_STEP_MS) return;

  whisker_servo.write(sweep_step % 2 == 0 ? SWEEP_OUT : SWEEP_HOME);
  sweep_step--;
  last_sweep_ms = millis();
}

void check_browser_timeout() {
  if (millis() - last_joystick_ms > 1500) {
    if (is_wall_follow_on()) {
      stop_auto();                              // page disconnected during auto
    } else if (last_left != 0 || last_right != 0) {
      send_command(0, 0);                       // page disconnected while driving
    }
  }
}
