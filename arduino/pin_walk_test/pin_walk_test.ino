// pin_walk_test: lights every AW9523 pin in turn and prints which one is on.
// Use it to check wiring and LED polarity before flashing ESPHome.
//
// Board:   ESP32-C3 Zero (any ESP32 works; change SDA_PIN / SCL_PIN)
// Library: "Adafruit AW9523" (Arduino Library Manager)
// IDE:     Board "ESP32C3 Dev Module", Tools > USB CDC On Boot: Enabled
// Serial:  115200 baud
//
// A pin that prints but stays dark almost always means that LED is
// reversed (anode and cathode swapped). Nothing is damaged when that happens.

#include <Wire.h>
#include <Adafruit_AW9523.h>

const uint8_t SDA_PIN = 5;
const uint8_t SCL_PIN = 6;

// 0-255, where 255 is roughly 37 mA. 100 (~15 mA) is safe for typical
// pre-wired 0805/0603 LEDs. Keep it low for tiny LEDs.
const uint8_t TEST_LEVEL = 100;

const uint16_t ON_MS  = 1200;
const uint16_t OFF_MS = 250;

Adafruit_AW9523 aw;

void scanI2C() {
  Serial.println("Scanning I2C bus...");
  uint8_t found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  Found device at 0x%02X\n", addr);
      found++;
    }
  }
  if (!found) Serial.println("  Nothing found: check power, GND, and SDA/SCL (try swapping them)");
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // let USB serial connect
  Serial.println("\nAW9523 pin walk test");

  Wire.begin(SDA_PIN, SCL_PIN);
  scanI2C();

  if (!aw.begin(0x58, &Wire)) {
    Serial.println("AW9523 not found at 0x58. Halting.");
    while (true) delay(1000);
  }

  for (uint8_t pin = 0; pin < 16; pin++) {
    aw.pinMode(pin, AW9523_LED_MODE);
    aw.analogWrite(pin, 0);
  }
}

void loop() {
  for (uint8_t pin = 0; pin < 16; pin++) {
    Serial.printf("Pin %u on\n", pin);
    aw.analogWrite(pin, TEST_LEVEL);
    delay(ON_MS);
    aw.analogWrite(pin, 0);
    delay(OFF_MS);
  }
  Serial.println("--- all pins done, repeating ---\n");
  delay(1000);
}
