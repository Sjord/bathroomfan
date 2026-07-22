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
const int FAN_RELAY_PIN1 = 8;       // Physical fan control relay
const int FAN_RELAY_PIN2 = 7;       // Physical fan control relay
const int STATUS_LED_PIN = 13;     // Hot water detection indicator LED

// State Machine Flag (Found at RAM address 0x0106)
bool hotWaterActive = false;
int postShowerCount = 0;

typedef enum _fan_level { FAN_OFF, FAN_LOW, FAN_HIGH } fan_level;

// Function Declarations
float readSensor(int pin);
void switchFan(fan_level l);

void setup() {
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(FAN_RELAY_PIN1, OUTPUT);
  pinMode(FAN_RELAY_PIN2, OUTPUT);

  digitalWrite(STATUS_LED_PIN, LOW);
  switchFan(FAN_OFF);
}

void loop() {
  float pipeTemp = readSensor(PIPE_SENSOR_PIN);

  // --- Condition A: Hot water usage detected (>= 50.0°C) ---
  if (pipeTemp >= 50.0) {
    if (!hotWaterActive) {
      hotWaterActive = true;
    }
    switchFan(FAN_LOW);
    postShowerCount = 0; // Clear any pending overrun timer while showering

    // Status LED: Solid ON during shower
    digitalWrite(STATUS_LED_PIN, HIGH);
  }

  // --- Condition B: Shower ended and pipe cooled down (< 47.0°C) ---
  // (Gap between 50.0 and 47.0 prevents noise jitter)
  else if (pipeTemp < 47.0) {

    // Just finished showering -> Start overrun timer
    if (hotWaterActive) {
      switchFan(FAN_HIGH);
      hotWaterActive = false;

      // 20 minutes = 1200 seconds.
      // With a 1000ms loop tick, 1200 ticks = exactly 20 minutes.
      postShowerCount = 1200;
    }
    // Currently in the 20-minute post-shower window
    else if (postShowerCount > 0) {
      postShowerCount--;

      // Status LED: Fast heartbeat blink to show 20-min overrun is active
      digitalWrite(STATUS_LED_PIN, (postShowerCount % 2 == 0) ? HIGH : LOW);

      if (postShowerCount == 0) {
        switchFan(FAN_OFF);
        digitalWrite(STATUS_LED_PIN, LOW); // LED OFF when idle
      }
    }
    else {
      // System is completely idle
      digitalWrite(STATUS_LED_PIN, LOW);
    }
  }

  // Consistent 1-second ticks keep postShowerCount accurate to real-world seconds
  delay(1000);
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
  float temperatureC = (medianReading - 115) * 0.29;
  return temperatureC;
}

void switchFan(fan_level l) {
  switch (l) {
    case FAN_LOW:
      digitalWrite(FAN_RELAY_PIN1, HIGH);
      digitalWrite(FAN_RELAY_PIN2, LOW);
      break;
    case FAN_HIGH:
      digitalWrite(FAN_RELAY_PIN1, LOW);
      digitalWrite(FAN_RELAY_PIN2, LOW);
      break;
    default: // off
      digitalWrite(FAN_RELAY_PIN1, HIGH);
      digitalWrite(FAN_RELAY_PIN2, HIGH);
  }
}