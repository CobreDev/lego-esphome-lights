// Showcase: all lights on, steady
// Left headlight:  pins 1, 2, 3, 4
// Right headlight: pins 0, 11, 10, 9
// Amber ID lights: 5 (left), 6 (right)
// Brake/tail bar:  pin 8
// Board: ESP32-C3 Zero  |  SDA = GPIO 5, SCL = GPIO 6
// Library: "Adafruit AW9523"
// Arduino IDE: Board "ESP32C3 Dev Module", Tools > USB CDC On Boot: Enabled

#include <Wire.h>
#include <Adafruit_AW9523.h>

const uint8_t SDA_PIN = 5;
const uint8_t SCL_PIN = 6;

// --- Brightness levels (raw AW9523 values, 255 = ~37 mA) ---
const uint8_t LEVEL_HEADLIGHT = 100;  // ~15 mA, full beam
const uint8_t LEVEL_ID        = 100;  // ~15 mA
const uint8_t LEVEL_TAIL      = 255;  // ~37 mA, full

struct Light { uint8_t pin; uint8_t level; };

const Light LIGHTS[] = {
  {1, LEVEL_HEADLIGHT}, {2, LEVEL_HEADLIGHT}, {3, LEVEL_HEADLIGHT}, {4, LEVEL_HEADLIGHT},
  {0, LEVEL_HEADLIGHT}, {11, LEVEL_HEADLIGHT}, {10, LEVEL_HEADLIGHT}, {9, LEVEL_HEADLIGHT},
  {5, LEVEL_ID}, {6, LEVEL_ID},
  {8, LEVEL_TAIL},
};
const uint8_t NUM_LIGHTS = sizeof(LIGHTS) / sizeof(LIGHTS[0]);

const uint16_t FADE_IN_MS = 600;  // quick fade-in at power-up

Adafruit_AW9523 aw;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nShowcase: all lights on");

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!aw.begin(0x58, &Wire)) {
    Serial.println("AW9523 not found at 0x58. Halting.");
    while (true) delay(1000);
  }

  for (uint8_t i = 0; i < NUM_LIGHTS; i++) {
    aw.pinMode(LIGHTS[i].pin, AW9523_LED_MODE);
    aw.analogWrite(LIGHTS[i].pin, 0);
  }

  // Quick fade up so the lights come on smoothly
  const uint8_t STEPS = 50;
  for (uint8_t s = 1; s <= STEPS; s++) {
    for (uint8_t i = 0; i < NUM_LIGHTS; i++) {
      aw.analogWrite(LIGHTS[i].pin, (uint16_t)LIGHTS[i].level * s / STEPS);
    }
    delay(FADE_IN_MS / STEPS);
  }

  Serial.println("All lights on.");
}

void loop() {
  // Nothing to do: the AW9523 holds every level on its own.
  delay(1000);
}
