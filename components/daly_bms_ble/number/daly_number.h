#pragma once

#include <algorithm>
#include <cmath>
#include "../daly_bms_ble.h"
#include "esphome/core/component.h"
#include "esphome/components/number/number.h"

namespace esphome::daly_bms_ble {

// Converts a number value to its raw register value. Rounds instead of
// truncating: a value like 2.2 can be stored as 2.1999998, which would
// otherwise become 21 instead of 22 with factor 10.
inline uint16_t number_to_register_value(float value, float factor, float offset) {
  float raw = std::round(value * factor + offset);
  return static_cast<uint16_t>(std::clamp(raw, 0.0f, 65535.0f));
}

class DalyBmsBle;
class DalyNumber : public number::Number, public Component {
 public:
  void set_parent(DalyBmsBle *parent) { this->parent_ = parent; };
  // Register of the configured protocol, DALY_REGISTER_UNSUPPORTED if it doesn't provide one
  void set_holding_register(uint16_t holding_register) { this->holding_register_ = holding_register; };
  void set_factor(float factor) { this->factor_ = factor; };
  void set_offset(float offset) { this->offset_ = offset; };
  void dump_config() override;

 protected:
  void control(float value) override;
  DalyBmsBle *parent_;
  uint16_t holding_register_{DALY_REGISTER_UNSUPPORTED};
  float factor_{1.0f};
  float offset_{0.0f};
};

}  // namespace esphome::daly_bms_ble
