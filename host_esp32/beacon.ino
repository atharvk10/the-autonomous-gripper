// set up variables to keep track of rises and drops in phototransistor output 
int IR_current_state = 0;
int IR_previous_state = 0;
unsigned long IR_previous_time = 0; // store the last time a rising edge was detected

int beacon_state = 0; // 0 = low goal, 1 = high (ramp top) 
int beacon_freq = 0;

// tracking frequency
int IR_curr_signal_freq = 0;
int IR_prev_signal_freq = 0;
int IR_prev2_signal_freq = 0;


void setup_beacon() {

    // configure pin 4 as an input pin
    pinMode(IR_signal_pin, INPUT);

    // configure pin 5 as an output pin to control the red LED (25 hz)
    pinMode(IR_red_led, OUTPUT);
    digitalWrite(IR_red_led, LOW); // start with the output low 

    // configure pin 6 as an output pin to control the green LED (662 hz)
    pinMode(IR_green_led, OUTPUT);
    digitalWrite(IR_green_led, LOW); // start with the output low
}

void check_freq() {
    // check if phototransistor is illuminated 
    IR_current_state = digitalRead(IR_signal_pin);       

    if (IR_current_state == HIGH && IR_previous_state == LOW) {     // check for a rising edge
        unsigned long current_time = micros();                // get current time in microseconds
        unsigned long ticks_elapsed = current_time - IR_previous_time;
        IR_previous_time = current_time;                         // reset the timer after reading 
        
        if (ticks_elapsed > 0) {
            // 1e6 microseconds / elapsed = frequency
            IR_curr_signal_freq = 1000000 / ticks_elapsed;
            //Serial.println(IR_curr_signal_freq);
            //Serial.println("^^ raw signal:");

        // digital low pass filter to smooth out digital noise
            if (((IR_prev2_signal_freq - 662) < 25) && ((662 - IR_prev2_signal_freq) < 25) &&
            ((IR_prev_signal_freq - 662) < 25) && ((662 - IR_prev_signal_freq) < 25) &&
             ((IR_curr_signal_freq - 662) < 25) && ((662 - IR_curr_signal_freq) < 25)) {

                beacon_state = 1; // update beacon state for high goal
                beacon_freq = 662;
                digitalWrite(IR_green_led, HIGH); // if 662 Hz detected, turn on the green LED
                digitalWrite(IR_red_led, LOW);    // turn off the red LED
            }

            else if (((IR_prev2_signal_freq - 25) < 10) && ((25 - IR_prev2_signal_freq) < 10) &&
            ((IR_prev_signal_freq - 25) < 10) && ((25 - IR_prev_signal_freq) < 10) &&
             ((IR_curr_signal_freq - 25) < 10) && ((25 - IR_curr_signal_freq) < 10)) {
                
                beacon_state = 0; // update beacon state for high 
                beacon_freq = 25;
                digitalWrite(IR_red_led, HIGH);   // if 25 Hz detected, turn on the red LED
                digitalWrite(IR_green_led, LOW);  // turn off the green led
            }
            else {
                beacon_freq = 0;  
                digitalWrite(IR_green_led, LOW);  // turn off the green LED
                digitalWrite(IR_red_led, LOW);    // turn off the red LED
            }
            //  update the state variables
            IR_prev2_signal_freq = IR_prev_signal_freq;
            IR_prev_signal_freq = IR_curr_signal_freq;

        }
    }   
    IR_previous_state = IR_current_state;

    // if more than 150,000 microseconds (0.15s) pass without a pulse, signal is lost
    if (micros() - IR_previous_time > 150000) {
        beacon_freq = 0; 
        digitalWrite(IR_green_led, LOW);      // turn off the green LED
        digitalWrite(IR_red_led, LOW);        // turn off the red LED
    }
}