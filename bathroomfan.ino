/**
 * Reconstructed Bathroom Fan Controller (With Corrected State Variable)
 * Target Hardware: Arduino Uno
 * Sensor Type: Linear Temp Sensors (e.g., TMP36/LM35 variant)
 * * State Logic:
 * - Idle: Waiting for hot water. LED Off, Fan Off.
 * - Hot Water Active: Pipe hits >= 53°C. LED turns ON to indicate detection.
 * - Overrun Cycle: Pipe cools below 50°C. LED turns OFF, Fan runs for 20 mins.
 */

// Pin Definitions
const int PIPE_SENSOR_PIN = A0;    // Tracks hot water usage
const int AMBIENT_SENSOR_PIN = A1; // Tracks casing internal temperature
const int FAN_RELAY_PIN = 8;       // Physical fan control relay
const int STATUS_LED_PIN = 13;     // Hot water detection indicator LED

// State Machine Flag (Found at RAM address 0x0106)
bool hotWaterActive = false; 

// Function Declarations
float readSensor(int pin);
void indicateHotWaterDetected();
void runPostShowerExhaust();

void setup() {
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(FAN_RELAY_PIN, OUTPUT);
  
  digitalWrite(FAN_RELAY_PIN, LOW);
  digitalWrite(STATUS_LED_PIN, LOW);
}

void loop() {
  float pipeTemp = readSensor(PIPE_SENSOR_PIN);
  float ambientTemp = readSensor(AMBIENT_SENSOR_PIN);

  // Condition A: Hot water usage detected
  if (pipeTemp >= 53.0 && ambientTemp < 50.0) {
    if (!hotWaterActive) {
      indicateHotWaterDetected();
      hotWaterActive = true; // Lock into the "Active" state
    }
  } 
  // Condition B: Shower is finished, pipe has cooled down
  else if (pipeTemp < 50.0) {
    if (hotWaterActive) {
      runPostShowerExhaust();
      hotWaterActive = false; // Reset back to the "Idle" state
    }
  }

  delay(100);
}

/**
 * Reconstructed from assembly block 0x112
 * Lights up the status LED to confirm hot water is actively detected.
 */
void indicateHotWaterDetected() {
  digitalWrite(STATUS_LED_PIN, HIGH);
}

/**
 * Reconstructed from assembly block 0x11c
 * Extracted 20-minute blocking overrun loop.
 */
void runPostShowerExhaust() {
  digitalWrite(STATUS_LED_PIN, LOW);   // Turn off hot water indicator
  digitalWrite(FAN_RELAY_PIN, HIGH);   // Turn ON the exhaust fan

  // 1,200,000 ms blocking delay to pull out moisture
  delay(1200000UL);

  digitalWrite(FAN_RELAY_PIN, LOW);    // Turn OFF the exhaust fan
}

/**
 * Upgraded readSensor with a 5-sample Median Filter
 * Eliminates isolated EMI spikes.
 */
float readSensor(int pin) {
  const int SAMPLES = 29;
  int readings[SAMPLES];

  // 1. Take 5 readings with a tiny delay between them
  for (int i = 0; i < SAMPLES; i++) {
    readings[i] = analogRead(pin);
    delay(10); // Give the ADC sample capacitor time to settle
  }

  // 2. Sort the array (Simple Bubble Sort for 5 elements)
  for (int i = 0; i < SAMPLES - 1; i++) {
    for (int j = i + 1; j < SAMPLES; j++) {
      if (readings[i] > readings[j]) {
        int temp = readings[i];
        readings[i] = readings[j];
        readings[j] = temp;
      }
    }
  }

  // 3. Pick the median (the middle element, index 2)
  int medianReading = readings[SAMPLES / 2];

  // 4. Perform original mathematical conversion
  float temperatureC = (medianReading - 82) * 0.25;
  return temperatureC;
}
