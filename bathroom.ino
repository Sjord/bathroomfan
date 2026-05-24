/**
 * Reconstructed Bathroom Fan Controller
 * * Target Hardware: Arduino Uno
 * Sensor Type: Linear Temp Sensors (e.g., TMP36/LM35 variant)
 * * Extracted Formula: Temp (°C) = (analogRead - 82) * 0.25
 * Activation Rules: Turn ON if Pipe >= 53°C AND Ambient < 50°C
 * Deactivation Rules: Turn OFF if Pipe < 50°C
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

void setup() {
  // Configured at addresses 0x100 - 0x10c via pinMode()
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(FAN_RELAY_PIN, OUTPUT);
  
  // Ensure the fan starts in the OFF state
  digitalWrite(FAN_RELAY_PIN, LOW);
  digitalWrite(STATUS_LED_PIN, LOW);
}

void loop() {
  // 1. Read temperatures from the sensors (Addresses 0x176 - 0x194)
  float pipeTemp = readSensor(PIPE_SENSOR_PIN);
  float ambientTemp = readSensor(AMBIENT_SENSOR_PIN);

  // 2. Evaluation Logic (Addresses 0x19a - 0x1f2)
  
  // Check Activation Threshold: Pipe >= 53.0°C and Ambient < 50.0°C
  if (pipeTemp >= 53.0 && ambientTemp < 50.0) {
    if (!isFanRunning) {
      digitalWrite(FAN_RELAY_PIN, HIGH); // Turn on fan relay
      digitalWrite(STATUS_LED_PIN, HIGH); // Turn on status indicator
      isFanRunning = true;
    }
  } 
  // Check Deactivation Threshold with Hysteresis: Pipe drops below 50.0°C
  else if (pipeTemp < 50.0) {
    if (isFanRunning) {
      digitalWrite(FAN_RELAY_PIN, LOW);   // Turn off fan relay
      digitalWrite(STATUS_LED_PIN, LOW);  // Turn off status indicator
      isFanRunning = false;
    }
  }
  
  // Note: The assembly code loops instantly without an artificial delay,
  // meaning it samples as fast as the ATmega328P ADC allows. 
  // If you want to reduce CPU wear, you can safely add a delay(1000); here.
}

/**
 * Reads an analog pin and converts the raw 10-bit value to Celsius.
 * Reconstructed from assembly block 0x142.
 */
float readSensor(int pin) {
  // Call analogRead (Assembly address 0x208)
  int rawReading = analogRead(pin);
  
  // Perform extracted mathematical conversion:
  // Subtract offset of 82, then multiply by 0.25 (equivalent to dividing by 4)
  float temperatureC = (rawReading - 82) * 0.25;
  
  return temperatureC;
}