#include "daly_number.h"
#include "esphome/core/log.h"

// Fallback for ESPHome < 2026.10.0
#ifndef ESPHOME_LOG_TAG
#define ESPHOME_LOG_TAG(name, tag) static const char *const name = tag
#endif

namespace esphome::daly_bms_ble {

ESPHOME_LOG_TAG(TAG, "daly_bms_ble.number");

void DalyNumber::dump_config() { LOG_NUMBER("", "DalyBmsBle Number", this); }
void DalyNumber::control(float value) {
  if (this->holding_register_ == DALY_REGISTER_UNSUPPORTED) {
    ESP_LOGW(TAG, "Command rejected: not supported with protocol 0x%02X", this->parent_->get_protocol_version());
    return;
  }
  this->parent_->write_register(this->holding_register_, number_to_register_value(value, this->factor_, this->offset_));
  this->publish_state(value);
}

}  // namespace esphome::daly_bms_ble
