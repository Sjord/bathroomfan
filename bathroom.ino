/**
 * Reconstructed Bathroom Fan Controller (With Overrun Timer)
 * Target Hardware: Arduino Uno
 * Sensor Type: Linear Temp Sensors (e.g., TMP36/LM35 variant)
 * * Logic Sequence:
 * 1. While hot water runs (Pipe >= 53°C), turn on the status LED.
 * 2. When hot water stops (Pipe < 50°C), turn off the LED, 
 * turn ON the fan, and run it for a hard-coded 20-minute cycle.
 */

// Pin Definitions
const int PIPE_SENSOR_PIN = A0;    // Tracks hot water usage
const int AMBIENT_SENSOR_PIN = A1; // Tracks casing internal temperature
const int FAN_RELAY_PIN = 8;       // Physical fan control relay
const int STATUS_LED_PIN = 13;     // Built-in Arduino LED

// Global State Tracking (Found at RAM address 0x0106)
bool isFanRunning = false;

// Function Declarations
float readSensor(int pin);
void handleStatusActive();
void runFanOverrun();

void setup() {
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(FAN_RELAY_PIN, OUTPUT);
  
  digitalWrite(FAN_RELAY_PIN, LOW);
  digitalWrite(STATUS_LED_PIN, LOW);
}

void loop() {
  float pipeTemp = readSensor(PIPE_SENSOR_PIN);
  float ambientTemp = readSensor(AMBIENT_SENSOR_PIN);

  // Check Activation Threshold: Hot water running
  if (pipeTemp >= 53.0 && ambientTemp < 50.0) {
    if (!isFanRunning) {
      handleStatusActive();
      isFanRunning = true;
    }
  } 
  // Check Deactivation Threshold: Pipe cools down, trigger overrun cycle
  else if (pipeTemp < 50.0) {
    if (isFanRunning) {
      runFanOverrun();
      isFanRunning = false;
    }
  }
}

/**
 * Corresponds to assembly block 0x112
 * Turns on the indicator LED when water is actively hot.
 */
void handleStatusActive() {
  digitalWrite(STATUS_LED_PIN, HIGH);
}

/**
 * Corresponds to assembly block 0x11c
 * Turns off the status indicator, activates the fan, and 
 * traps execution in a 20-minute blocking delay loop.
 */
void runFanOverrun() {
  digitalWrite(STATUS_LED_PIN, LOW);   // Address 0x11c
  digitalWrite(FAN_RELAY_PIN, HIGH);   // Address 0x124
  
  // 1,200,000 milliseconds = 20 minutes (Address 0x134)
  delay(1200000UL); 
  
  digitalWrite(FAN_RELAY_PIN, LOW);    // Address 0x138
}

/**
 * Reads an analog pin and converts the raw value to Celsius.
 * Reconstructed from assembly block 0x142.
 */
float readSensor(int pin) {
  int rawReading = analogRead(pin);
  float temperatureC = (rawReading - 82) * 0.25;
  return temperatureC;
}