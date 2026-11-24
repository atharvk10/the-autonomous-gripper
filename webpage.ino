#include "webpage.h"
#include "motor.h"

// CREATING SSID AND PASSWORD FOR ROBOT
const char* SSID = "GROUP_5_ROBOT";
const char* password = "groupfive";

WiFiServer server(80);

// HTML, CSS, AND JAVASCRIPT CODE
float left_motor_RADS = 0;
float right_motor_RADS = 0;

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

  <button class="stop" onclick="stopRobot()">
    STOP
  </button>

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

  isDragging = true;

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

  sendJoystick();

}


joystickArea.addEventListener("pointerup", releaseJoystick);

joystickArea.addEventListener("pointercancel", releaseJoystick);


// SEND JOYSTICK DATA TO ESP32

let requestInProgress = false;
let pendingRequest = false;

function sendJoystick() {

  if (requestInProgress) {
    pendingRequest = true;
    return;
  }

  requestInProgress = true;

  fetch("/JOYSTICK?x=" + joystickX +
        "&y=" + joystickY)

    .catch(error => {
      console.log("Connection error:", error);
    })

    .finally(() => {

      requestInProgress = false;

      if (pendingRequest) {
        pendingRequest = false;
        sendJoystick();
      }

    });

}


// SEND DATA EVERY 100 ms

setInterval(function() {

  if (isDragging) {

    sendJoystick();

  }

}, 100);


// STOP BUTTON

function stopRobot() {

  joystickX = 0;
  joystickY = 0;

  isDragging = false;

  joystick.style.left = "50%";
  joystick.style.top = "50%";

  document.getElementById("coordinates").innerHTML =
    "X: 0 | Y: 0";

  document.getElementById("status").innerHTML =
    "Robot stopped";

  sendJoystick();

}

</script>

</body>
</html>

)rawliteral";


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
  while (client.connected() && !client.available()) delay(1);

  // 3. READ REQUEST
  String requestLine = client.readStringUntil('\r');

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

    // 1. GETTING X AND Y VALUES
    float xIndex = requestLine.indexOf("x=");
    float yIndex = requestLine.indexOf("y=");

    float x_speed = 0;
    float y_speed = 0;

    if (xIndex != -1) x_speed = requestLine.substring(xIndex + 2).toFloat();
    if (yIndex != -1) y_speed = requestLine.substring(yIndex + 2).toFloat();

    // 2. ADDING DEADZONE AND CONSTRAINING THE SPEEDS
    if (abs(x_speed) < 10.0) x_speed = 0;
    if (abs(y_speed) < 10.0) y_speed = 0;

    x_speed = constrain(x_speed, -100.0, 100.0);
    y_speed = constrain(y_speed, -100.0, 100.0);

    //3. CALCULATING DIFFERENCE BETWEEN SPEEDS TO MOVE THE MOTORS
    float left_motor_speed = x_speed - y_speed;
    float right_motor_speed = -x_speed - y_speed;

    //4. MAPPING MOTOR SPEEDS TO LEFT AND RIGHT RADS
    left_motor_RADS = (left_motor_speed * 14.65) / 100;
    right_motor_RADS = (right_motor_speed * 13.45) / 100;

    // 5. SEND RESPONSE
    client.println("HTTP/1.1 200 OK");
    client.println("Connection: close");
    client.println();
    client.println("OK");

  }

  // 6. CLOSE CLIENT
  client.stop();

}
