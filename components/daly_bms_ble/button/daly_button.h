#pragma once

#include <vector>
#include "../daly_bms_ble.h"
#include "esphome/components/button/button.h"

namespace esphome::daly_bms_ble {

class DalyBmsBle;
class DalyButton : public button::Button {
 public:
  void set_parent(DalyBmsBle *parent) { this->parent_ = parent; };
  void set_function(uint8_t function) { this->function_ = function; };
  // Commands of the configured protocol, sent in the order they are added. Without commands the
  // protocol doesn't support the button.
  void add_command(uint16_t holding_register, uint16_t value) { this->commands_.push_back({holding_register, value}); };

 protected:
  struct Command {
    uint16_t holding_register;
    uint16_t value;
  };

  void press_action() override;
  DalyBmsBle *parent_;
  uint8_t function_{0};
  std::vector<Command> commands_;
};

}  // namespace esphome::daly_bms_ble
