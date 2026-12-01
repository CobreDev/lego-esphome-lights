#pragma once

#include "esphome/core/component.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/components/output/float_output.h"

namespace esphome {
namespace aw9523_led {

// AW9523 in constant-current LED mode. Each registered pin is put into
// LED mode and dimmed with the chip's 256-step current DAC (no PWM).
class AW9523LedComponent : public Component, public i2c::I2CDevice {
 public:
  void setup() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::IO; }

  void set_current_limit(uint8_t isel) { this->isel_ = isel & 0x03; }
  void register_pin(uint8_t pin) { this->led_mask_ |= (uint16_t) (1u << pin); }
  bool set_dim(uint8_t pin, uint8_t value);

 protected:
  uint8_t isel_{0};
  uint16_t led_mask_{0};
  bool ready_{false};
};

class AW9523LedOutput : public output::FloatOutput {
 public:
  void set_parent(AW9523LedComponent *parent) { this->parent_ = parent; }
  void set_pin(uint8_t pin) { this->pin_ = pin; }

 protected:
  void write_state(float state) override;

  AW9523LedComponent *parent_{nullptr};
  uint8_t pin_{0};
  int last_{-1};
};

}  // namespace aw9523_led
}  // namespace esphome
