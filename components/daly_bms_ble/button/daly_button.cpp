#include "daly_button.h"
#include "esphome/core/log.h"

// Fallback for ESPHome < 2026.10.0
#ifndef ESPHOME_LOG_TAG
#define ESPHOME_LOG_TAG(name, tag) static const char *const name = tag
#endif

namespace esphome::daly_bms_ble {

ESPHOME_LOG_TAG(TAG, "daly_bms_ble.button");

void DalyButton::press_action() {
  if (this->commands_.empty()) {
    ESP_LOGW(TAG, "Command rejected: not supported with protocol 0x%02X", this->parent_->get_protocol_version());
    return;
  }
  for (const auto &command : this->commands_) {
    this->parent_->send_command(this->function_, command.holding_register, command.value);
  }
}

}  // namespace esphome::daly_bms_ble
