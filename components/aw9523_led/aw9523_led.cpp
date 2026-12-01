#include "aw9523_led.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

#include <cmath>

namespace esphome {
namespace aw9523_led {

static const char *const TAG = "aw9523_led";

static const uint8_t REG_CONFIG_P0 = 0x04;   // direction, 0 = output
static const uint8_t REG_CONFIG_P1 = 0x05;
static const uint8_t REG_ID = 0x10;          // reads 0x23
static const uint8_t REG_GCR = 0x11;         // bit4 P0 push-pull, bits1:0 current limit
static const uint8_t REG_LEDMODE_P0 = 0x12;  // 0 = LED mode, 1 = GPIO
static const uint8_t REG_LEDMODE_P1 = 0x13;
static const uint8_t REG_SOFT_RESET = 0x7F;
static const uint8_t CHIP_ID = 0x23;

// Dimming registers are not in pin order:
//   P0_0..P0_7 -> 0x24..0x2B, P1_0..P1_3 -> 0x20..0x23, P1_4..P1_7 -> 0x2C..0x2F
static uint8_t dim_register(uint8_t pin) {
  if (pin <= 7)
    return 0x24 + pin;
  if (pin <= 11)
    return 0x20 + (pin - 8);
  return 0x2C + (pin - 12);
}

void AW9523LedComponent::setup() {
  uint8_t id = 0;
  if (!this->read_byte(REG_ID, &id) || id != CHIP_ID) {
    ESP_LOGE(TAG, "AW9523 not found (ID read 0x%02X)", id);
    this->mark_failed();
    return;
  }

  this->write_byte(REG_SOFT_RESET, 0x00);
  delay(2);

  this->write_byte(REG_GCR, 0x10 | this->isel_);

  const uint8_t p0 = this->led_mask_ & 0xFF;
  const uint8_t p1 = (this->led_mask_ >> 8) & 0xFF;

  // LED pins as outputs, everything else left as input
  this->write_byte(REG_CONFIG_P0, (uint8_t) ~p0);
  this->write_byte(REG_CONFIG_P1, (uint8_t) ~p1);
  // LED pins into constant-current LED mode
  this->write_byte(REG_LEDMODE_P0, (uint8_t) ~p0);
  this->write_byte(REG_LEDMODE_P1, (uint8_t) ~p1);

  for (uint8_t pin = 0; pin < 16; pin++) {
    if (this->led_mask_ & (1u << pin))
      this->write_byte(dim_register(pin), 0);
  }

  this->ready_ = true;
}

bool AW9523LedComponent::set_dim(uint8_t pin, uint8_t value) {
  if (!this->ready_ || pin > 15)
    return false;
  if (!this->write_byte(dim_register(pin), value)) {
    ESP_LOGW(TAG, "Failed to write pin %u", pin);
    return false;
  }
  return true;
}

void AW9523LedComponent::dump_config() {
  static const uint8_t PCT[] = {100, 75, 50, 25};
  ESP_LOGCONFIG(TAG, "AW9523 LED driver:");
  LOG_I2C_DEVICE(this);
  ESP_LOGCONFIG(TAG, "  Current limit: %u%%", PCT[this->isel_]);
  ESP_LOGCONFIG(TAG, "  LED pin mask: 0x%04X", this->led_mask_);
  if (this->is_failed())
    ESP_LOGE(TAG, "  Communication with AW9523 failed!");
}

void AW9523LedOutput::write_state(float state) {
  if (this->parent_ == nullptr)
    return;
  int value = (int) lroundf(state * 255.0f);
  if (value < 0)
    value = 0;
  if (value > 255)
    value = 255;
  if (value == this->last_)
    return;  // skip redundant I2C writes
  if (this->parent_->set_dim(this->pin_, (uint8_t) value))
    this->last_ = value;
}

}  // namespace aw9523_led
}  // namespace esphome
