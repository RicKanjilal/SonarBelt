/*
 * SonarBelt: assistive obstacle detection belt for visually impaired users
 *
 * An ultrasonic sensor mounted at waist height continuously measures the
 * distance to whatever is in front of the wearer. A piezo buzzer beeps
 * with rising pitch and rising frequency as objects get closer, giving
 * the wearer an intuitive "audio depth" of what's ahead.
 *
 * Range: ~3cm to 100cm. Below 3cm is the sensor's blind spot. Beyond
 * 100cm the buzzer stays silent so the user isn't constantly hearing it.
 *
 * Hardware:
 *   HC-SR04 ultrasonic sensor    TRIG → D9, ECHO → D10
 *   Piezo buzzer (active)        +    → D8,  -    → GND
 *   9V battery via Arduino's     barrel jack (regulated to 5V on board)
 *   Optional: power LED on D13   (built-in, lights when running)
 *
 * Author : Ric Kanjilal · Class 6 (rebuilt)
 * License: MIT
 */

// ============================================================
// PINS
// ============================================================
const int TRIG_PIN   = 9;
const int ECHO_PIN   = 10;
const int BUZZER_PIN = 8;
const int LED_PIN    = 13;   // built-in LED, lights when system is on

// ============================================================
// CONFIG
// ============================================================
const int   MIN_DIST_CM       = 3;     // sensor's lower limit
const int   MAX_DIST_CM       = 100;   // beyond this = silent
const int   PULSE_TIMEOUT_US  = 25000; // 25ms = ~4m max range, safe ceiling

// Tone settings (Hz)
const int   TONE_LOW_HZ       = 400;   // pitch when object is far
const int   TONE_HIGH_HZ      = 2000;  // pitch when object is at MIN_DIST_CM

// Beep timing (ms). Faster as object gets closer
const int   BEEP_INTERVAL_FAR_MS  = 600;  // ~1.6 beeps/sec
const int   BEEP_INTERVAL_NEAR_MS = 80;   // ~12 beeps/sec
const int   BEEP_DURATION_MS      = 40;   // length of each beep

// Reading smoothing (averages last N samples to reduce sensor jitter)
const int   SMOOTHING_WINDOW = 3;

// ============================================================
// STATE
// ============================================================
int   distanceBuffer[SMOOTHING_WINDOW] = {MAX_DIST_CM};
int   bufferIndex = 0;
unsigned long lastBeepStart = 0;
bool  beepActive = false;

// ============================================================
// SETUP
// ============================================================
void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  digitalWrite(LED_PIN, HIGH);   // power-on indicator
  digitalWrite(TRIG_PIN, LOW);

  Serial.begin(9600);
  Serial.println(F("SonarBelt online"));

  // Pre-fill the smoothing buffer with "far" so we don't beep on startup
  for (int i = 0; i < SMOOTHING_WINDOW; i++) {
    distanceBuffer[i] = MAX_DIST_CM;
  }
}

// ============================================================
// READ DISTANCE FROM HC-SR04
// ============================================================
// Returns distance in cm, or MAX_DIST_CM if no echo / out of range.
// HC-SR04 protocol:
//   - 10us pulse on TRIG
//   - sensor emits 8 cycles of 40kHz, then pulls ECHO high
//   - ECHO stays high until echo returns (or timeout)
//   - distance_cm = pulse_duration_us / 58.0
int readDistanceCm() {
  // Send trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure echo pulse width
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, PULSE_TIMEOUT_US);

  if (duration == 0) {
    // Timeout, no echo detected, treat as max range
    return MAX_DIST_CM;
  }

  int cm = duration / 58;
  if (cm < MIN_DIST_CM) cm = MIN_DIST_CM;
  if (cm > MAX_DIST_CM) cm = MAX_DIST_CM;
  return cm;
}

// ============================================================
// SMOOTH READINGS
// ============================================================
// HC-SR04 readings can spike briefly. A 3-sample moving average
// kills 90% of the spurious "hey I'm 5cm away from a wall that
// is actually 2 meters off" jitter without adding noticeable lag.
int getSmoothedDistance() {
  distanceBuffer[bufferIndex] = readDistanceCm();
  bufferIndex = (bufferIndex + 1) % SMOOTHING_WINDOW;

  long sum = 0;
  for (int i = 0; i < SMOOTHING_WINDOW; i++) {
    sum += distanceBuffer[i];
  }
  return sum / SMOOTHING_WINDOW;
}

// ============================================================
// MAP DISTANCE TO TONE + INTERVAL
// ============================================================
// Linear interpolation: closer object → higher pitch, faster beeps.
// Uses Arduino's built-in map() function.
int distanceToTone(int distance_cm) {
  // Inverted: small distance → high tone
  return map(distance_cm, MIN_DIST_CM, MAX_DIST_CM, TONE_HIGH_HZ, TONE_LOW_HZ);
}

int distanceToInterval(int distance_cm) {
  return map(distance_cm, MIN_DIST_CM, MAX_DIST_CM,
             BEEP_INTERVAL_NEAR_MS, BEEP_INTERVAL_FAR_MS);
}

// ============================================================
// MAIN LOOP
// ============================================================
void loop() {
  int distance = getSmoothedDistance();
  unsigned long now = millis();

  // Out of range? Stay silent.
  if (distance >= MAX_DIST_CM) {
    noTone(BUZZER_PIN);
    beepActive = false;
    delay(50);
    return;
  }

  int tone_hz  = distanceToTone(distance);
  int interval = distanceToInterval(distance);

  // Non-blocking beep scheduler:
  // Each "beep cycle" lasts `interval` ms. The buzzer is on for the
  // first BEEP_DURATION_MS of the cycle and off for the rest.
  unsigned long elapsed = now - lastBeepStart;

  if (elapsed >= interval) {
    // Time to start a new beep
    tone(BUZZER_PIN, tone_hz);
    beepActive = true;
    lastBeepStart = now;
  } else if (beepActive && elapsed >= BEEP_DURATION_MS) {
    // Current beep has played its duration, silence the buzzer
    noTone(BUZZER_PIN);
    beepActive = false;
  }

  // Optional: log to serial for debugging on a laptop
  static unsigned long lastLog = 0;
  if (now - lastLog > 200) {
    Serial.print(F("dist="));
    Serial.print(distance);
    Serial.print(F("cm  tone="));
    Serial.print(tone_hz);
    Serial.print(F("Hz  interval="));
    Serial.print(interval);
    Serial.println(F("ms"));
    lastLog = now;
  }

  delay(20);  // ~50Hz update rate, plenty for human hearing
}
