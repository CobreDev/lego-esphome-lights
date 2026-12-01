// AW9523 light test: both headlights + amber ID lights
// Left  headlight: bulbs 1-4 on pins 1, 2, 3, 4
// Right headlight: bulbs 1-4 on pins 0, 11, 10, 9
// Amber ID lights: left on pin 5, right on pin 6 (alternate throughout)
// Brake/tail bar: red COB filament on pin 8
// Board: ESP32-C3 Zero  |  SDA = GPIO 5, SCL = GPIO 6
// Library: "Adafruit AW9523"
// Arduino IDE: Board "ESP32C3 Dev Module", Tools > USB CDC On Boot: Enabled

#include <Wire.h>
#include <Adafruit_AW9523.h>

const uint8_t SDA_PIN = 5;
const uint8_t SCL_PIN = 6;

const uint8_t LEFT[]  = {1, 2, 3, 4};    // bulb 1..4
const uint8_t RIGHT[] = {0, 11, 10, 9};  // bulb 1..4
const uint8_t N = 4;

const uint8_t ID_LEFT  = 5;
const uint8_t ID_RIGHT = 6;
const uint8_t TAIL     = 8;    // red COB filament (brake/tail bar)

const uint8_t LEVEL_TAIL  = 60;   // dim running tail light
const uint8_t LEVEL_BRAKE = 255;  // full brake (~37 mA, AW9523 max)

const uint8_t LEVEL_TEST   = 100;  // ~15 mA, per-LED check
const uint8_t LEVEL_NORMAL = 40;   // normal running brightness
const uint8_t LEVEL_DIP    = 10;   // near-off between flash pulses
const uint8_t LEVEL_FLASH  = 135;  // ~20 mA flash peak (brief only)
const uint8_t LEVEL_ID     = 100;  // ~15 mA cap for the ambers

const unsigned long ID_BLINK_MS = 2000;  // swap sides every 2 s

Adafruit_AW9523 aw;

bool idOn = false;
unsigned long idLastToggle = 0;

// Toggles the ID lights when their interval has passed. Non-blocking.
void updateIdLights() {
  unsigned long now = millis();
  if (now - idLastToggle >= ID_BLINK_MS) {
    idLastToggle = now;
    idOn = !idOn;
    // Alternate: left on while right off, then swap
    aw.analogWrite(ID_LEFT,  idOn ? LEVEL_ID : 0);
    aw.analogWrite(ID_RIGHT, idOn ? 0 : LEVEL_ID);
    Serial.println(idOn ? "  [ID] LEFT on (pin 5)" : "  [ID] RIGHT on (pin 6)");
  }
}

// Use instead of delay(): waits while keeping the ID lights blinking.
void wait(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    updateIdLights();
    delay(1);
  }
}

void setSide(const uint8_t *pins, uint8_t v) {
  for (uint8_t i = 0; i < N; i++) aw.analogWrite(pins[i], v);
}

void setBoth(uint8_t v) {
  setSide(LEFT, v);
  setSide(RIGHT, v);
}

void walkSide(const char *name, const uint8_t *pins) {
  for (uint8_t i = 0; i < N; i++) {
    Serial.printf("%s bulb %u (pin %u)\n", name, i + 1, pins[i]);
    aw.analogWrite(pins[i], LEVEL_TEST);
    wait(1200);
    aw.analogWrite(pins[i], 0);
    wait(250);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\nLight test: headlights + blinking ID lights");

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!aw.begin(0x58, &Wire)) {
    Serial.println("AW9523 not found at 0x58. Halting.");
    while (true) delay(1000);
  }
  for (uint8_t i = 0; i < N; i++) {
    aw.pinMode(LEFT[i], AW9523_LED_MODE);
    aw.pinMode(RIGHT[i], AW9523_LED_MODE);
  }
  aw.pinMode(ID_LEFT, AW9523_LED_MODE);
  aw.pinMode(ID_RIGHT, AW9523_LED_MODE);
  aw.pinMode(TAIL, AW9523_LED_MODE);
  setBoth(0);
  aw.analogWrite(TAIL, 0);
  aw.analogWrite(ID_LEFT, 0);
  aw.analogWrite(ID_RIGHT, 0);
}

void testTail() {
  Serial.println("Tail fade up to 255 (pin 8)");
  for (int v = 0; v <= 255; v++) {
    aw.analogWrite(TAIL, v);
    wait(8);
  }
  wait(1500);

  Serial.println("Tail running (60)");
  aw.analogWrite(TAIL, LEVEL_TAIL);
  wait(2000);

  Serial.println("Brake x3");
  for (int i = 0; i < 3; i++) {
    aw.analogWrite(TAIL, LEVEL_BRAKE);
    wait(700);
    aw.analogWrite(TAIL, LEVEL_TAIL);
    wait(500);
  }
  // Tail stays at running level for the rest of the loop
}

void loop() {
  // 0. Brake/tail bar
  testTail();

  // 1. Each bulb alone, in bulb order: check pin-to-bulb mapping
  walkSide("Left", LEFT);
  walkSide("Right", RIGHT);

  // 2. Matching bulbs together (L1+R1, L2+R2, ...): check left/right symmetry
  for (uint8_t i = 0; i < N; i++) {
    Serial.printf("Both bulb %u\n", i + 1);
    aw.analogWrite(LEFT[i], LEVEL_TEST);
    aw.analogWrite(RIGHT[i], LEVEL_TEST);
    wait(1000);
    aw.analogWrite(LEFT[i], 0);
    aw.analogWrite(RIGHT[i], 0);
    wait(200);
  }

  // 3. All eight at the same level: compare brightness and tint
  Serial.println("All 8 at 100 - compare matching");
  setBoth(LEVEL_TEST);
  wait(3000);

  // 4. Flash demo: normal -> two pulses with a dip -> back to normal
  Serial.println("Normal (40)");
  setBoth(LEVEL_NORMAL);
  wait(2000);

  Serial.println("Flash x2");
  for (int i = 0; i < 2; i++) {
    setBoth(LEVEL_FLASH);
    wait(90);
    setBoth(LEVEL_DIP);
    wait(90);
  }
  setBoth(LEVEL_NORMAL);
  wait(2000);

  setBoth(0);
  Serial.println("Off\n");
  wait(1500);
}
