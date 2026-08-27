// NAME: Venkata Aryan Sai Gunisetty
// ID: 2026B4PS0883H

#include <Adafruit_LiquidCrystal.h>

// ============================================================
// PIN ASSIGNMENTS
// ============================================================

const int button_pin = 3;
const int led_pin    = 4;
const int buzz_pin   = 5;
const int echo_pin   = 6;
const int trig_pin   = 7;
const int photo_pin  = A0;


// ============================================================
// SENSOR DATA
// ============================================================

int distance      = 0;
int last_distance = 0;

int light_value = 0;

bool button_state  = false;
bool button_toggle = false;

bool led_state    = false;
bool buzzer_state = false;


// ============================================================
// LCD DISPLAY
// ============================================================

Adafruit_LiquidCrystal lcd(0x20);


// ============================================================
// MAIN LOGIC / STATES
// ============================================================

enum State
{
    OPEN_SEA,
    ANCHOR_DROPPED,
    WRECKED,
    STORM,
    CHARYBDIS
};

State current_state = OPEN_SEA;
State prev_state    = WRECKED;


// ============================================================
// THRESHOLDS AND WARNING SETTINGS
// ============================================================

const int distance_threshold = 100;
const int light_threshold    = 900;

const long buzz_freq  = 300;
const long blink_freq = 300;

bool run_warning_light = false;
bool run_warning_sound = false;

unsigned long danger_start_time = 0;


// ============================================================
// SETUP
// ============================================================

void setup()
{
    pinMode(echo_pin, INPUT);
    pinMode(trig_pin, OUTPUT);

    pinMode(buzz_pin, OUTPUT);
    pinMode(led_pin, OUTPUT);
    pinMode(button_pin, INPUT);

    Serial.begin(9600);

    lcd.begin(16, 2);
}


// ============================================================
// MAIN LOOP
// ============================================================

void loop()
{
    get_ultrasonic_data();
    get_light_data();
    get_button_state();


    // --------------------------------------------------------
    // OPEN SEA LOGIC
    // --------------------------------------------------------

    if (current_state == State::OPEN_SEA)
    {
        // Starts Charybdis if in open sea
        // and resets the timer
        if (distance <= distance_threshold)
        {
            current_state = State::CHARYBDIS;
            danger_start_time = millis();
        }

        // Starts storm if in open sea
        // and resets the timer
        if (light_value <= light_threshold)
        {
            current_state = State::STORM;
            danger_start_time = millis();
        }
    }


    // --------------------------------------------------------
    // WRECKED LOGIC
    // --------------------------------------------------------

    // Wrecked if danger time exceeds 5 seconds
    if (millis() - danger_start_time >= 5000 &&
        (current_state == State::STORM ||
         current_state == State::CHARYBDIS))
    {
        current_state = State::WRECKED;
    }


    // --------------------------------------------------------
    // ANCHOR LOGIC
    // --------------------------------------------------------

    // Drops anchor
    if (current_state != State::WRECKED && button_toggle)
    {
        current_state = State::ANCHOR_DROPPED;
    }

    // Lifts anchor and sets open sea
    // so the top if statements can reset the timer
    if (current_state == State::ANCHOR_DROPPED && !button_toggle)
    {
        current_state = State::OPEN_SEA;
    }


    // --------------------------------------------------------
    // STORM / CHARYBDIS TRANSITIONS
    // --------------------------------------------------------

    // For the logic that if distance changes
    // in between the Charybdis or storm
    if (millis() - danger_start_time < 5000)
    {
        // Changes state to storm if Charybdis ends
        // and light is below threshold
        if (current_state == State::CHARYBDIS &&
            distance > distance_threshold &&
            light_value < light_threshold)
        {
            current_state = State::STORM;
        }

        // Changes state to Charybdis if storm ends
        // and distance is below threshold
        if (current_state == State::STORM &&
            distance < distance_threshold &&
            light_value > light_threshold)
        {
            current_state = State::CHARYBDIS;
        }

        // Changes state to open sea if none
        // of the above conditions are met
        if (distance > distance_threshold &&
            light_value > light_threshold &&
            current_state != State::ANCHOR_DROPPED &&
            current_state != State::WRECKED)
        {
            current_state = State::OPEN_SEA;
        }
    }


    // --------------------------------------------------------
    // WARNING OUTPUTS
    // --------------------------------------------------------

    // Sets the warning sound and lights
    // to their respective states
    run_warning_sound = current_state == State::CHARYBDIS;
    run_warning_light = current_state == State::STORM;

    handle_led();
    handle_buzzer();


    // --------------------------------------------------------
    // LCD STATE DISPLAY
    // --------------------------------------------------------

    if (prev_state != current_state)
    {
        switch (current_state)
        {
            case OPEN_SEA:
                lcd.setCursor(0, 0);
                lcd.print("    OPEN_SEA    ");
                break;

            case ANCHOR_DROPPED:
                lcd.setCursor(0, 0);
                lcd.print(" ANCHOR_DROPPED ");
                break;

            case WRECKED:
                lcd.setCursor(0, 0);
                lcd.print("    WRECKED     ");
                break;

            case STORM:
                lcd.setCursor(0, 0);
                lcd.print("     STORM      ");
                break;

            case CHARYBDIS:
                lcd.setCursor(0, 0);
                lcd.print("   CHARYBDIS    ");
                break;
        }
    }

    prev_state = current_state;

    delay(10);
}


// ============================================================
// START SEQUENCE
// ============================================================

void run_start_sequence()
{
    lcd.setCursor(0, 0);
    lcd.print("     Hello      ");

    delay(2000);

    lcd.setCursor(0, 0);
    lcd.print("  This Took Me  ");

    lcd.setCursor(0, 1);
    lcd.print("   4 Days ;-;   ");

    delay(2000);

    lcd.setCursor(0, 0);
    lcd.print("     Enjoy!     ");

    lcd.setCursor(0, 1);
    lcd.print("                ");

    delay(2000);
}


// ============================================================
// ULTRASONIC SENSOR
// ============================================================

unsigned long prev_millis_ultrasonic = 0;

void get_ultrasonic_data()
{
    unsigned long curr_millis = millis();

    if (curr_millis - prev_millis_ultrasonic >= 100)
    {
        prev_millis_ultrasonic = curr_millis;


        // Depth Sensor Data
        // Send Command

        digitalWrite(trig_pin, LOW);
        delayMicroseconds(2);

        digitalWrite(trig_pin, HIGH);
        delayMicroseconds(10);

        digitalWrite(trig_pin, LOW);


        // Reading

        long duration = pulseIn(echo_pin, HIGH, 30000);

        distance = duration * 0.034 / 2;
    }
}


// ============================================================
// LIGHT SENSOR
// ============================================================

void get_light_data()
{
    light_value = analogRead(photo_pin);
}


// ============================================================
// BUTTON INPUT
// ============================================================

void get_button_state()
{
    bool prev_button_state = button_state;

    button_state = digitalRead(button_pin);

    if (!prev_button_state && button_state)
    {
        button_toggle = !button_toggle;
    }
}


// ============================================================
// WARNING LED
// ============================================================

unsigned long prev_millis_led = 0;

void handle_led()
{
    if (run_warning_light)
    {
        unsigned long curr_millis = millis();


        // LED logic for non-blocking blinking

        if (curr_millis - prev_millis_led >= blink_freq)
        {
            prev_millis_led = curr_millis;

            led_state = !led_state;

            digitalWrite(
                led_pin,
                led_state ? HIGH : LOW
            );
        }
    }
    else
    {
        digitalWrite(led_pin, LOW);
    }
}


// ============================================================
// WARNING BUZZER
// ============================================================

unsigned long prev_millis_buzzer = 0;

void handle_buzzer()
{
    if (run_warning_sound)
    {
        unsigned long curr_millis = millis();


        // Buzzer non-blocking logic

        if (curr_millis - prev_millis_buzzer >= buzz_freq)
        {
            prev_millis_buzzer = curr_millis;

            buzzer_state = !buzzer_state;

            if (buzzer_state == false)
            {
                tone(buzz_pin, 1000);
            }
            else
            {
                noTone(buzz_pin);
            }
        }
    }
    else
    {
        noTone(buzz_pin);
    }
}