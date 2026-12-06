#include "daly_bms_ble.h"

#include <bit>
#include "esphome/core/log.h"
#include "esphome/core/helpers.h"

// Fallback for ESPHome < 2026.10.0
#ifndef ESPHOME_LOG_TAG
#define ESPHOME_LOG_TAG(name, tag) static const char *const name = tag
#endif

namespace esphome::daly_bms_ble {

ESPHOME_LOG_TAG(TAG, "daly_bms_ble");

static constexpr size_t MAX_HEX_DUMP_BYTES = 100;

static void log_hex_chunked(const char *tag, const uint8_t *data, size_t size) {
  char buf[format_hex_pretty_size(100)];
  for (size_t i = 0; i < size; i += 100) {
    size_t len = std::min<size_t>(100, size - i);
    ESP_LOGVV(tag, "  %s", format_hex_pretty_to(buf, sizeof(buf), data + i, len, '.'));
  }
}

static const uint8_t MAX_NO_RESPONSE_COUNT = 10;

static const uint16_t DALY_BMS_SERVICE_UUID = 0xFFF0;
static const uint16_t DALY_BMS_NOTIFY_CHARACTERISTIC_UUID = 0xFFF1;
static const uint16_t DALY_BMS_CONTROL_CHARACTERISTIC_UUID = 0xFFF2;

static const uint8_t DALY_FRAME_START = 0xD2;
static const uint8_t DALY_FRAME_START_P81_REQ = 0x81;
static const uint8_t DALY_FRAME_START_P81_RESP = 0x51;

static const uint8_t DALY_FRAME_START2 = 0x03;

static const uint8_t DALY_FUNCTION_READ = 0x03;
static const uint8_t DALY_FUNCTION_WRITE = 0x06;

static const uint16_t DALY_COMMAND_REQ_STATUS_START = 0x0000;
static const uint16_t DALY_COMMAND_REQ_SETTINGS_START = 0x0080;
static const uint16_t DALY_COMMAND_REQ_VERSION_START = 0x00A9;
static const uint16_t DALY_COMMAND_REQ_PASSWORD = 0x00C9;
static const uint16_t DALY_COMMAND_REQ_BALANCER_SWITCH = 0x00CF;

static const uint8_t DALY_FRAME_LEN_STATUS_80_REGISTERS = 80 * 2;
static const uint8_t DALY_FRAME_LEN_STATUS_62_REGISTERS = 62 * 2;
static const uint8_t DALY_FRAME_LEN_SETTINGS = 41 * 2;
static const uint8_t DALY_FRAME_LEN_VERSIONS = 32 * 2;
static const uint8_t DALY_FRAME_LEN_PASSWORD = 3 * 2;
static const uint8_t DALY_FRAME_LEN_BALANCER_SWITCH = 1 * 2;

// DL (0x81) protocol register addresses
static const uint16_t DALY_P81_REGISTER_BALANCER_SWITCH = 0x0119;
static const uint16_t DALY_P81_REGISTER_CHARGING_SWITCH = 0x0121;
static const uint16_t DALY_P81_REGISTER_DISCHARGING_SWITCH = 0x0122;

// DL (0x81) protocol command start addresses
static const uint16_t DALY_COMMAND_REQ_P81_CELLS_START = 0x0000;
static const uint16_t DALY_COMMAND_REQ_P81_STATUS_START = 0x0041;
static const uint16_t DALY_COMMAND_REQ_P81_ALARMS_START = 0x00A4;
static const uint16_t DALY_COMMAND_REQ_P81_VERSION_START = 0x0178;
static const uint16_t DALY_COMMAND_REQ_P81_SETTINGS1_START = 0x0100;
static const uint16_t DALY_COMMAND_REQ_P81_SETTINGS2_START = 0x0151;
static const uint16_t DALY_COMMAND_REQ_P81_SETTINGS3_START = 0x01C3;
static const uint16_t DALY_COMMAND_REQ_P81_SETTINGS4_START = 0x0220;
static const uint16_t DALY_COMMAND_REQ_P81_SETTINGS5_START = 0x024B;

// DL (0x81) protocol frame data lengths (frame[2] = register count * 2)
static const uint8_t DALY_FRAME_LEN_P81_CELLS = 64 * 2;
static const uint8_t DALY_FRAME_LEN_P81_STATUS = 62 * 2;
static const uint8_t DALY_FRAME_LEN_P81_ALARMS = 10 * 2;
static const uint8_t DALY_FRAME_LEN_P81_VERSION = 74 * 2;
static const uint8_t DALY_FRAME_LEN_P81_SETTINGS1 = 81 * 2;
static const uint8_t DALY_FRAME_LEN_P81_SETTINGS2 = 39 * 2;
static const uint8_t DALY_FRAME_LEN_P81_SETTINGS3 = 80 * 2;
static const uint8_t DALY_FRAME_LEN_P81_SETTINGS4 = 11 * 2;
static const uint8_t DALY_FRAME_LEN_P81_SETTINGS5 = 2 * 2;

// Start byte, function code, byte count and CRC
static const uint8_t MIN_RESPONSE_SIZE = 5;
// Start byte, function code, register address, register value and CRC
static const uint8_t WRITE_RESPONSE_SIZE = 8;
static const uint8_t MAX_RESPONSE_SIZE = 170;

static const uint8_t ERRORS_SIZE = 64;
static constexpr const char *const ERRORS[ERRORS_SIZE] = {
    // Register 0x3D, Byte 0
    // Reserved but unused
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",

    // Register 0x3D, Byte 1
    // Reserved but unused
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",

    // Register 0x3C, Byte 0
    "Charging MOS over-temperature warning",
    "Discharging MOS over-temperature warning",
    "Charging MOS temperature sensor failure",
    "Discharging MOS temperature sensor failure",
    "Charging MOS adhesion failure",
    "Discharging MOS adhesion failure",
    "Charging MOS circuit fault",
    "Discharging MOS circuit fault",

    // Register 0x3C, Byte 1
    "AFE acquisition chip failure",
    "Single unit collection is offline",
    "Single temperature sensor failure",
    "EEPROM storage failure",
    "RTC clock failure",
    "Precharge failed",
    "Vehicle communication failed",
    "Internal network communication module failure",

    // Register 0x3B, Byte 0
    "Warning: Charging current too high",
    "Critical: Charging current too high",
    "Warning: Discharging current too high",
    "Critical: Discharging current too high",
    "Warning: SOC too high",
    "Critical: SOC too high",
    "Warning: SOC too low",
    "Critical: SOC too low",

    // Register 0x3B, Byte 1
    "Warning: Voltage difference too high",
    "Critical: Voltage difference too high",
    "Warning: Temperature difference too high",
    "Critical: Temperature difference too high",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",

    // Register 0x3A, Byte 0
    "Warning: Cell voltage too high",
    "Critical: Cell voltage too high",
    "Warning: Cell voltage too low",
    "Critical: Cell voltage too low",
    "Warning: Total voltage too high",
    "Critical: Total voltage too high",
    "Warning: Total voltage too low",
    "Critical: Total voltage too low",

    // Register 0x3A, Byte 1
    "Warning: Charging temperature too high",
    "Critical: Charging temperature too high",
    "Warning: Charging temperature too low",
    "Critical: Charging temperature too low",
    "Warning: Discharging temperature too high",
    "Critical: Discharging temperature too high",
    "Warning: Discharging temperature too low",
    "Critical: Discharging temperature too low",
};

// Temperature registers hold the value + 40 °C. A raw value of 0 or 255 means the sensor
// isn't connected, which would otherwise be published as -40 °C or 215 °C.
static float daly_temperature(uint16_t raw) {
  if (raw == 0 || raw == 255)
    return NAN;
  return raw - 40.0f;
}

// Buffer size of an alarm bitmask formatted by format_bitmask_hex(): "0x", 16 digits and the terminator
static constexpr size_t BITMASK_HEX_SIZE = 2 + 16 + 1;

// Formats the 64-bit alarm bitmask as "0x" followed by 16 uppercase digits. Writes into the caller's
// buffer instead of allocating a string.
static const char *format_bitmask_hex(char (&buffer)[BITMASK_HEX_SIZE], uint64_t mask) {
  buffer[0] = '0';
  buffer[1] = 'x';
  for (size_t i = 0; i < 16; i++) {
    buffer[2 + i] = format_hex_pretty_char((mask >> (60 - i * 4)) & 0x0F);
  }
  buffer[BITMASK_HEX_SIZE - 1] = '\0';
  return buffer;
}

static void log_frame_hex(const char *tag, const char *label, const std::vector<uint8_t> &data) {
  constexpr size_t chunk = 96;
  ESP_LOGI(tag, "%s (%zu bytes):", label, data.size());
  for (size_t i = 0; i < data.size(); i += chunk) {
    char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
    ESP_LOGI(tag, "  +%03zu: %s", i,
             format_hex_pretty_to(hex_buf, data.data() + i, std::min(chunk, data.size() - i), '.'));
  }
}

std::array<uint8_t, 8> DalyBmsBle::build_frame_(uint8_t function, uint16_t address, uint16_t value) const {
  std::array<uint8_t, 8> frame;
  frame[0] = this->protocol_version_ == DALY_PROTOCOL_P81 ? DALY_FRAME_START_P81_REQ : DALY_FRAME_START;
  frame[1] = function;
  frame[2] = address >> 8;
  frame[3] = address >> 0;
  frame[4] = value >> 8;
  frame[5] = value >> 0;
  auto crc = crc16(frame.data(), 6);
  frame[6] = crc >> 0;
  frame[7] = crc >> 8;
  return frame;
}

void DalyBmsBle::queue_command_(uint8_t function, uint16_t address, uint16_t value) {
  if (!this->queue_.enqueue(function, address, value)) {
    ESP_LOGW(TAG, "Command queue full, dropping: func=0x%02X addr=0x%04X val=0x%04X", function, address, value);
  }
}

void DalyBmsBle::advance_command_queue_() {
  this->queue_.advance();
  this->send_next_command_();
}

void DalyBmsBle::send_command(uint8_t function, uint16_t address, uint16_t value) {
  this->queue_command_(function, address, value);
  this->send_next_command_();
}

#ifdef USE_ESP32
void DalyBmsBle::send_next_command_() {
  if (this->queue_.pending() || this->node_state != espbt::ClientState::ESTABLISHED || this->queue_.empty())
    return;
  auto &cmd = this->queue_.front();

  auto frame = this->build_frame_(cmd.function, cmd.address, cmd.value);
  char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
  ESP_LOGD(TAG, "Send command (handle 0x%02X): %s", this->char_command_handle_,
           format_hex_pretty_to(hex_buf, frame, '.'));

  auto status =
      esp_ble_gattc_write_char(this->parent_->get_gattc_if(), this->parent_->get_conn_id(), this->char_command_handle_,
                               frame.size(), frame.data(), ESP_GATT_WRITE_TYPE_NO_RSP, ESP_GATT_AUTH_REQ_NONE);

  if (status) {
    ESP_LOGW(TAG, "[%s] esp_ble_gattc_write_char failed, status=%d", this->parent_->address_str(), status);
    this->queue_.advance();
    return;
  }

  this->queue_.mark_pending(millis());
}
#else
void DalyBmsBle::send_next_command_() {}
#endif

#ifdef USE_ESP32
void DalyBmsBle::gattc_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if,
                                     esp_ble_gattc_cb_param_t *param) {
  switch (event) {
    case ESP_GATTC_OPEN_EVT: {
      break;
    }
    case ESP_GATTC_DISCONNECT_EVT: {
      this->node_state = espbt::ClientState::IDLE;

      this->queue_.reset();

      if (this->char_notify_handle_ != 0) {
        auto status = esp_ble_gattc_unregister_for_notify(this->parent()->get_gattc_if(),
                                                          this->parent()->get_remote_bda(), this->char_notify_handle_);
        if (status) {
          ESP_LOGW(TAG, "esp_ble_gattc_unregister_for_notify failed, status=%d", status);
        }
      }
      this->char_notify_handle_ = 0;
      this->char_command_handle_ = 0;

      break;
    }
    case ESP_GATTC_SEARCH_CMPL_EVT: {
      auto *char_notify = this->parent_->get_characteristic(DALY_BMS_SERVICE_UUID, DALY_BMS_NOTIFY_CHARACTERISTIC_UUID);
      if (char_notify == nullptr) {
        ESP_LOGE(TAG, "[%s] No notify service found at device, not an Daly BMS..?", this->parent_->address_str());
        break;
      }
      this->char_notify_handle_ = char_notify->handle;

      auto status = esp_ble_gattc_register_for_notify(this->parent()->get_gattc_if(), this->parent()->get_remote_bda(),
                                                      char_notify->handle);
      if (status) {
        ESP_LOGW(TAG, "esp_ble_gattc_register_for_notify failed, status=%d", status);
      }

      auto *char_command =
          this->parent_->get_characteristic(DALY_BMS_SERVICE_UUID, DALY_BMS_CONTROL_CHARACTERISTIC_UUID);
      if (char_command == nullptr) {
        ESP_LOGE(TAG, "[%s] No control service found at device, not an Daly BMS..?", this->parent_->address_str());
        break;
      }
      this->char_command_handle_ = char_command->handle;
      break;
    }
    case ESP_GATTC_REG_FOR_NOTIFY_EVT: {
      this->node_state = espbt::ClientState::ESTABLISHED;
      this->update();
      break;
    }
    case ESP_GATTC_NOTIFY_EVT: {
      char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
      ESP_LOGV(TAG, "Notification received (handle 0x%02X): %s", param->notify.handle,
               format_hex_pretty_to(hex_buf, param->notify.value, param->notify.value_len, '.'));

      std::vector<uint8_t> data(param->notify.value, param->notify.value + param->notify.value_len);

      this->on_daly_bms_ble_data(data);
      break;
    }
    default:
      break;
  }
}
#endif  // USE_ESP32

void DalyBmsBle::loop() {
  if (this->queue_.timed_out(millis())) {
    ESP_LOGW(TAG, "Command timeout, advancing queue");
    this->advance_command_queue_();
  }
}

void DalyBmsBle::update() {
  this->track_online_status_();
#ifdef USE_ESP32
  if (this->node_state != espbt::ClientState::ESTABLISHED) {
    ESP_LOGW(TAG, "[%s] Not connected", this->parent_->address_str());
    return;
  }

  if (this->protocol_version_ == DALY_PROTOCOL_P81) {
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_CELLS_START, DALY_FRAME_LEN_P81_CELLS / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_STATUS_START, DALY_FRAME_LEN_P81_STATUS / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_ALARMS_START, DALY_FRAME_LEN_P81_ALARMS / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_VERSION_START, DALY_FRAME_LEN_P81_VERSION / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_SETTINGS1_START, DALY_FRAME_LEN_P81_SETTINGS1 / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_SETTINGS2_START, DALY_FRAME_LEN_P81_SETTINGS2 / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_SETTINGS3_START, DALY_FRAME_LEN_P81_SETTINGS3 / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_SETTINGS4_START, DALY_FRAME_LEN_P81_SETTINGS4 / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_P81_SETTINGS5_START, DALY_FRAME_LEN_P81_SETTINGS5 / 2);
  } else {
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_STATUS_START, this->status_registers_);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_SETTINGS_START, DALY_FRAME_LEN_SETTINGS / 2);
    this->queue_command_(DALY_FUNCTION_READ, DALY_COMMAND_REQ_BALANCER_SWITCH, DALY_FRAME_LEN_BALANCER_SWITCH / 2);
  }
  this->send_next_command_();
#endif
}

void DalyBmsBle::on_daly_bms_ble_data(const std::vector<uint8_t> &data) {
  if (data.size() < MIN_RESPONSE_SIZE) {
    char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
    ESP_LOGW(TAG, "Response too short (%zu bytes): %s", data.size(), format_hex_pretty_to(hex_buf, data, '.'));
    return;
  }

  const uint8_t expected_start =
      this->protocol_version_ == DALY_PROTOCOL_P81 ? DALY_FRAME_START_P81_RESP : DALY_FRAME_START;
  if (data[0] != expected_start || data.size() > MAX_RESPONSE_SIZE) {
    constexpr size_t chunk = 96;
    ESP_LOGW(TAG, "Invalid response received (%zu bytes):", data.size());
    for (size_t i = 0; i < data.size(); i += chunk) {
      char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
      ESP_LOGW(TAG, "  +%03zu: %s", i,
               format_hex_pretty_to(hex_buf, data.data() + i, std::min(chunk, data.size() - i), '.'));
    }
    return;
  }

  uint8_t frame_len = data.size();
  uint16_t computed_crc = crc16(data.data(), frame_len - 2);
  uint16_t remote_crc = uint16_t(data[frame_len - 2]) | (uint16_t(data[frame_len - 1]) << 8);
  if (computed_crc != remote_crc) {
    ESP_LOGW(TAG, "CRC check failed! 0x%04X != 0x%04X", computed_crc, remote_crc);
    return;
  }

  uint16_t cmd_address = this->queue_.empty() ? 0xFFFF : this->queue_.front().address;
  this->advance_command_queue_();
  this->reset_online_status_tracker_();

  if (data[1] == DALY_FUNCTION_WRITE) {
    if (data.size() != WRITE_RESPONSE_SIZE) {
      ESP_LOGW(TAG, "Write acknowledgement has unexpected size %zu", data.size());
      return;
    }
    ESP_LOGD(TAG, "Write register acknowledged (reg=0x%02X%02X, value=0x%02X%02X)", data[2], data[3], data[4], data[5]);
    return;
  }

  if (data[1] != DALY_FRAME_START2) {
    char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
    ESP_LOGW(TAG, "Unknown function code 0x%02X: %s", data[1], format_hex_pretty_to(hex_buf, data, '.'));
    return;
  }

  if (this->protocol_version_ == DALY_PROTOCOL_P81) {
    switch (cmd_address) {
      case DALY_COMMAND_REQ_P81_CELLS_START:
        this->decode_p81_cells_data_(data);
        break;
      case DALY_COMMAND_REQ_P81_STATUS_START:
        this->decode_p81_status_data_(data);
        break;
      case DALY_COMMAND_REQ_P81_ALARMS_START:
        log_frame_hex(TAG, "[P81] Alarm registers 0x00A4-0x00AD", data);
        break;
      case DALY_COMMAND_REQ_P81_VERSION_START:
        this->decode_p81_version_data_(data);
        break;
      case DALY_COMMAND_REQ_P81_SETTINGS1_START:
        this->decode_p81_settings_data_(data);
        break;
      case DALY_COMMAND_REQ_P81_SETTINGS2_START:
        this->decode_p81_settings2_data_(data);
        break;
      case DALY_COMMAND_REQ_P81_SETTINGS3_START:
        log_frame_hex(TAG, "[P81] Settings registers 0x01C3-0x0212", data);
        break;
      case DALY_COMMAND_REQ_P81_SETTINGS4_START:
        log_frame_hex(TAG, "[P81] Settings registers 0x0220-0x022A", data);
        break;
      case DALY_COMMAND_REQ_P81_SETTINGS5_START:
        log_frame_hex(TAG, "[P81] Settings registers 0x024B-0x024C", data);
        break;
      default:
        char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
        ESP_LOGW(TAG, "[P81] Unhandled response (addr=0x%04X, len=%zu): %s", cmd_address, data.size(),
                 format_hex_pretty_to(hex_buf, data, '.'));
    }
    return;
  }

  switch (cmd_address) {
    case DALY_COMMAND_REQ_STATUS_START:
      this->decode_status_data_(data);
      break;
    case DALY_COMMAND_REQ_SETTINGS_START:
      this->decode_settings_data_(data);
      break;
    case DALY_COMMAND_REQ_VERSION_START:
      this->decode_version_data_(data);
      break;
    case DALY_COMMAND_REQ_PASSWORD:
      this->decode_password_data_(data);
      break;
    case DALY_COMMAND_REQ_BALANCER_SWITCH:
      this->decode_balancer_switch_data_(data);
      break;
    default:
      char hex_buf[format_hex_pretty_size(MAX_HEX_DUMP_BYTES)];
      ESP_LOGW(TAG, "Unhandled response received (addr=0x%04X, len=%zu): %s", cmd_address, data.size(),
               format_hex_pretty_to(hex_buf, data, '.'));
  }
}

void DalyBmsBle::decode_status_data_(const std::vector<uint8_t> &data) {
  auto daly_get_16bit = [&](size_t i) -> uint16_t {
    return (uint16_t(data[i + 0]) << 8) | (uint16_t(data[i + 1]) << 0);
  };
  auto daly_get_32bit = [&](size_t i) -> uint32_t {
    return (uint32_t(daly_get_16bit(i + 0)) << 16) | (uint32_t(daly_get_16bit(i + 2)) << 0);
  };
  auto daly_get_64bit = [&](size_t i) -> uint64_t {
    return (uint64_t(daly_get_32bit(i + 0)) << 32) | (uint64_t(daly_get_32bit(i + 4)) << 0);
  };

  if (data.size() != DALY_FRAME_LEN_STATUS_62_REGISTERS + 5 && data.size() != DALY_FRAME_LEN_STATUS_80_REGISTERS + 5) {
    ESP_LOGW(TAG, "decode_status_data_: unexpected frame size %zu", data.size());
    return;
  }
  ESP_LOGI(TAG, "Status frame received (%zu bytes)", data.size());
  log_hex_chunked(TAG, data.data(), data.size());

  // See docs/dalyModbusProtocol.xlsx
  //
  // Byte Len Payload              Description                      Unit  Precision
  //   0   1  0xD2                 Start of frame
  //   1   1  0x03                 Start of frame
  //   2   1  0x7C                 Data length
  //   3   2  0x10 0x1F            Cell voltage 1
  //   5   2  0x10 0x29            Cell voltage 2
  //   7   2  0x10 0x33            Cell voltage 3
  //   9   2  0x10 0x3D            Cell voltage 4
  //  11   2  0x00 0x00            Cell voltage 5
  //  13   2  0x00 0x00            Cell voltage 6
  //  15   2  0x00 0x00            Cell voltage 7
  //  17   2  0x00 0x00            Cell voltage 8
  //  19   2  0x00 0x00            Cell voltage 9
  //  21   2  0x00 0x00            Cell voltage 10
  //  23   2  0x00 0x00            Cell voltage 11
  //  25   2  0x00 0x00            Cell voltage 12
  //  27   2  0x00 0x00            Cell voltage 13
  //  29   2  0x00 0x00            Cell voltage 14
  //  31   2  0x00 0x00            Cell voltage 15
  //  33   2  0x00 0x00            Cell voltage 16
  //  35   2  0x00 0x00            Cell voltage 17
  //  37   2  0x00 0x00            Cell voltage 18
  //  39   2  0x00 0x00            Cell voltage 19
  //  41   2  0x00 0x00            Cell voltage 20
  //  43   2  0x00 0x00            Cell voltage 21
  //  45   2  0x00 0x00            Cell voltage 22
  //  47   2  0x00 0x00            Cell voltage 23
  //  49   2  0x00 0x00            Cell voltage 24
  //  51   2  0x00 0x00            Cell voltage 25
  //  53   2  0x00 0x00            Cell voltage 26
  //  55   2  0x00 0x00            Cell voltage 27
  //  57   2  0x00 0x00            Cell voltage 28
  //  59   2  0x00 0x00            Cell voltage 29
  //  61   2  0x00 0x00            Cell voltage 30
  //  63   2  0x00 0x00            Cell voltage 31
  //  65   2  0x00 0x00            Cell voltage 32
  float min_cell_voltage = 100.0f;
  float max_cell_voltage = -100.0f;
  float average_cell_voltage = 0.0f;
  uint8_t min_voltage_cell = 0;
  uint8_t max_voltage_cell = 0;
  uint8_t cells = std::min(data[102], (uint8_t) 32);
  for (uint8_t i = 0; i < cells; i++) {
    float cell_voltage = daly_get_16bit(3 + (i * 2)) * 0.001f;
    average_cell_voltage = average_cell_voltage + cell_voltage;
    if (cell_voltage > 0 && cell_voltage < min_cell_voltage) {
      min_cell_voltage = cell_voltage;
      min_voltage_cell = i + 1;
    }
    if (cell_voltage > max_cell_voltage) {
      max_cell_voltage = cell_voltage;
      max_voltage_cell = i + 1;
    }
    this->publish_state_(this->cells_[i].cell_voltage_sensor_, cell_voltage);
  }
  // Without cells there is no average and no max. Without a cell above 0 V there is no min.
  average_cell_voltage = cells > 0 ? average_cell_voltage / cells : NAN;
  if (max_voltage_cell == 0)
    max_cell_voltage = NAN;
  if (min_voltage_cell == 0)
    min_cell_voltage = NAN;

  this->publish_state_(this->min_cell_voltage_sensor_, min_cell_voltage);
  this->publish_state_(this->max_cell_voltage_sensor_, max_cell_voltage);
  this->publish_state_(this->max_voltage_cell_sensor_, max_voltage_cell > 0 ? (float) max_voltage_cell : NAN);
  this->publish_state_(this->min_voltage_cell_sensor_, min_voltage_cell > 0 ? (float) min_voltage_cell : NAN);
  // this->publish_state_(this->delta_cell_voltage_sensor_, max_cell_voltage - min_cell_voltage);
  this->publish_state_(this->average_cell_voltage_sensor_, average_cell_voltage);

  //  67   2  0x00 0x3C            Temperature 1    [-40,100] °C
  //  69   2  0x00 0x3D            Temperature 2
  //  71   2  0x00 0x3E            Temperature 3
  //  73   2  0x00 0x3F            Temperature 4
  //  75   2  0x00 0x00            Temperature 5
  //  77   2  0x00 0x00            Temperature 6
  //  79   2  0x00 0x00            Temperature 7
  //  81   2  0x00 0x00            Temperature 8
  uint8_t temperature_sensors = std::min(data[104], (uint8_t) 8);
  for (uint8_t i = 0; i < temperature_sensors; i++) {
    this->publish_state_(this->temperatures_[i].temperature_sensor_, daly_temperature(daly_get_16bit(67 + (i * 2))));
  }

  //  83   2  0x00 0x8C            Total voltage
  float total_voltage = daly_get_16bit(83) * 0.1f;
  this->publish_state_(this->total_voltage_sensor_, total_voltage);

  //  85   2  0x75 0x4E            Current
  float current = (daly_get_16bit(85) - 30000) * 0.1f;
  this->publish_state_(this->current_sensor_, current);

  //  87   2  0x03 0x84            State of charge
  this->publish_state_(this->state_of_charge_sensor_, daly_get_16bit(87) * 0.1f);

  //  89   2  0x10 0x3D            Max cell voltage
  ESP_LOGV(TAG, "Max cell voltage: %.3f V", daly_get_16bit(89) * 0.001f);

  //  91   2  0x10 0x1F            Min cell voltage
  ESP_LOGV(TAG, "Min cell voltage: %.3f V", daly_get_16bit(91) * 0.001f);

  //  93   2  0x00 0x00            Max cell temperature (offset -40)
  this->publish_state_(this->max_battery_temperature_sensor_, daly_temperature(daly_get_16bit(93)));

  //  95   2  0x00 0x00            Min cell temperature (offset -40)
  this->publish_state_(this->min_battery_temperature_sensor_, daly_temperature(daly_get_16bit(95)));

  //  97   2  0x00 0x00            Charge/discharge status (0=idle, 1=charging, 2=discharging)
  this->publish_state_(this->battery_status_text_sensor_, data[98] == 0   ? "Idle"
                                                          : data[98] == 1 ? "Charging"
                                                          : data[98] == 2 ? "Discharging"
                                                                          : "Unknown");

  //  99   2  0x0D 0x80            Capacity remaining
  this->publish_state_(this->capacity_remaining_sensor_, daly_get_16bit(99) * 0.1f);

  // 101   2  0x00 0x04            Cell count
  this->publish_state_(this->cell_count_sensor_, daly_get_16bit(101) * 1.0f);

  // 103   2  0x00 0x04            Number of temperature sensors
  this->publish_state_(this->temperature_sensors_sensor_, daly_get_16bit(103) * 1.0f);

  // 105   2  0x00 0x39            Charging cycles
  this->publish_state_(this->charging_cycles_sensor_, daly_get_16bit(105) * 1.0f);

  // 107   2  0x00 0x01            Balancer status (0: off, 1: on)
  this->publish_state_(this->balancing_binary_sensor_, daly_get_16bit(107) == 0x01);

  // 109   2  0x00 0x00            Charging mosfet status (0: off, 1: on)
  this->publish_state_(this->charging_binary_sensor_, daly_get_16bit(109) == 0x01);

  // 111   2  0x00 0x01            Discharging mosfet status (0: off, 1: on)
  this->publish_state_(this->discharging_binary_sensor_, daly_get_16bit(111) == 0x01);

  // 113   2  0x10 0x2E            Average cell voltage
  ESP_LOGV(TAG, "Average cell voltage: %.3f V", daly_get_16bit(113) * 0.001f);

  // 115   2  0x01 0x41            Delta cell voltage
  this->publish_state_(this->delta_cell_voltage_sensor_, daly_get_16bit(115) * 0.001f);

  // 117   2  0x00 0x2A            Power
  // Calculate the measurement because the value of the power register is unsigned
  // float power = daly_get_16bit(117) * 1.0f;
  float power = total_voltage * current;
  this->publish_state_(this->power_sensor_, power);
  this->publish_state_(this->charging_power_sensor_, std::max(0.0f, power));               // 500W vs 0W -> 500W
  this->publish_state_(this->discharging_power_sensor_, std::abs(std::min(0.0f, power)));  // -500W vs 0W -> 500W

  // 119   2  0x00 0x00            Alarm1
  // 121   2  0x00 0x00            Alarm2
  // 123   2  0x00 0x00            Alarm3
  // 125   2  0x00 0x00            Alarm4
  ESP_LOGVV(TAG, "Alarm bitmask: %llu", daly_get_64bit(119));
  this->publish_state_(this->error_bitmask_sensor_, daly_get_64bit(119) * 1.0f);
  this->publish_state_(this->errors_text_sensor_, bitmask_to_string_(ERRORS, ERRORS_SIZE, daly_get_64bit(119)));
  char errors_hex[BITMASK_HEX_SIZE];
  this->publish_state_(this->errors_bitmask_hex_text_sensor_, format_bitmask_hex(errors_hex, daly_get_64bit(119)));

  if (data.size() == 3 + DALY_FRAME_LEN_STATUS_80_REGISTERS + 2) {
    // 127   2  0x00 0x00            Cell balance bitmask 1-16
    // 129   2  0x00 0x00            Cell balance bitmask 17-32
    ESP_LOGD(TAG, "Cell balance bitmask 1-16:  0x%04X", daly_get_16bit(127));
    ESP_LOGD(TAG, "Cell balance bitmask 17-32: 0x%04X", daly_get_16bit(129));

    // 131   2  0x75 0x30            Balance current (offset -30000, ×0.001)
    this->publish_state_(this->balance_current_sensor_, (daly_get_16bit(131) - 30000) * 0.001f);

    // 133   2  0x00 0x00            Unknown

    // 135   2  0x00 0x37            Mosfet temperature (offset -40)
    this->publish_state_(this->mosfet_temperature_sensor_, daly_temperature(daly_get_16bit(135)));

    // 137   2  0x00 0x00            Board temperature (offset -40)
    this->publish_state_(this->board_temperature_sensor_, daly_temperature(daly_get_16bit(137)));

    // 163   2  CRC
  }
}

void DalyBmsBle::decode_settings_data_(const std::vector<uint8_t> &data) {
  auto daly_get_16bit = [&](size_t i) -> uint16_t {
    return (uint16_t(data[i + 0]) << 8) | (uint16_t(data[i + 1]) << 0);
  };

  if (data.size() != DALY_FRAME_LEN_SETTINGS + 5) {
    ESP_LOGW(TAG, "decode_settings_data_: unexpected frame size %zu", data.size());
    return;
  }
  ESP_LOGI(TAG, "Settings frame received");
  log_hex_chunked(TAG, data.data(), data.size());

  // See docs/dalyModbusProtocol.xlsx
  //
  // Byte Len Payload    Register Description                                      Unit  Precision
  //   0   1  0xD2                Start of frame
  //   1   1  0x03                Start of frame
  //   2   1  0x52                Data length

  //   3   2  0x04 0x1A   0x80    Rated capacity (105.0)                                  Ah         0.1
  ESP_LOGI(TAG, "Rated capacity: %.1f Ah", daly_get_16bit(3) * 0.1f);

  //   5   2  0x0C 0x80   0x81    Cell reference voltage (3200)                           mV         1
  ESP_LOGI(TAG, "Cell reference voltage: %d mV", daly_get_16bit(5));

  //   7   2  0x00 0x01   0x82    Number of acquisition boards (1)                        -          1
  ESP_LOGI(TAG, "Number of acquisition boards: %d", daly_get_16bit(7));

  //   9   2  0x00 0x04   0x83    Number of units in collection board 1 (4)               -          1
  ESP_LOGI(TAG, "Number of cells at board 1: %d", daly_get_16bit(9));

  //  11   2  0x00 0x00   0x84    Number of units in collection board 2 (0)               -          1
  ESP_LOGI(TAG, "Number of cells at board 2: %d", daly_get_16bit(11));

  //  13   2  0x00 0x00   0x85    Number of units in collection board 3 (0)               -          1
  ESP_LOGI(TAG, "Number of cells at board 3: %d", daly_get_16bit(13));

  //  15   2  0x01 0x00   0x86    Temperature for board 1 (256)                           -          1
  ESP_LOGI(TAG, "Number of temperature sensors at board 1: %d", daly_get_16bit(15));

  //  17   2  0x00 0x00   0x87    Temperature for board 2 (0)                             -          1
  ESP_LOGI(TAG, "Number of temperature sensors at board 2: %d", daly_get_16bit(17));

  //  19   2  0x00 0x00   0x88    Temperature for board 3 (0)                             -          1
  ESP_LOGI(TAG, "Number of temperature sensors at board 3: %d", daly_get_16bit(19));

  //  21   2  0x00 0x00   0x89    Battery type (0: LiFePO4, 1: Li-ion, 2: LTO)            -          1
  ESP_LOGI(TAG, "Battery type: %d", daly_get_16bit(21));

  //  23   2  0x1C 0x20   0x8A    Sleep wait time (7200)                                  S          1
  ESP_LOGI(TAG, "Sleep wait time: %d S", daly_get_16bit(23));

  //  25   2  0x0D 0xAC   0x8B    Warning: cell voltage too high (3500)            mV         1
  ESP_LOGI(TAG, "Warning: Cell voltage too high:  %d mV", daly_get_16bit(25));

  //  27   2  0x0D 0xAC   0x8C    Critical: cell voltage too high (3500)            mV         1
  ESP_LOGI(TAG, "Critical: Cell voltage too high:  %d mV", daly_get_16bit(27));

  //  29   2  0x0A 0x28   0x8D    Warning: cell voltage too low (2600)             mV         1
  ESP_LOGI(TAG, "Warning: Cell voltage too low:   %d mV", daly_get_16bit(29));

  //  31   2  0x0A 0x28   0x8E    Critical: cell voltage too low (2600)             mV         1
  ESP_LOGI(TAG, "Critical: Cell voltage too low:   %d mV", daly_get_16bit(31));

  //  33   2  0x00 0x8C   0x8F    Warning: total voltage too high (14.0)           V          0.1
  ESP_LOGI(TAG, "Warning: Total voltage too high: %.1f V", daly_get_16bit(33) * 0.1f);

  //  35   2  0x00 0x8C   0x90    Critical: total voltage too high (14.0)           V          0.1
  ESP_LOGI(TAG, "Critical: Total voltage too high: %.1f V", daly_get_16bit(35) * 0.1f);

  //  37   2  0x00 0x68   0x91    Warning: total voltage too low (10.4)            V          0.1
  ESP_LOGI(TAG, "Warning: Total voltage too low:  %.1f V", daly_get_16bit(37) * 0.1f);

  //  39   2  0x00 0x68   0x92    Critical: total voltage too low (10.4)            V          0.1
  ESP_LOGI(TAG, "Critical: Total voltage too low:  %.1f V", daly_get_16bit(39) * 0.1f);

  //  41   2  0x74 0xCC   0x93    Warning: charging current too high (-10.0)       A          0.1
  ESP_LOGI(TAG, "Warning: Charging current too high:  %.1f A", (daly_get_16bit(41) - 30000) * 0.1f);

  //  43   2  0x74 0xCC   0x94    Critical: charging current too high (-10.0)       A          0.1
  ESP_LOGI(TAG, "Critical: Charging current too high:  %.1f A", (daly_get_16bit(43) - 30000) * 0.1f);

  //  45   2  0x74 0x90   0x95    Warning: discharge current too high (-16.0)      A          0.1
  ESP_LOGI(TAG, "Warning: Discharge current too high: %.1f A", (daly_get_16bit(45) - 30000) * 0.1f);

  //  47   2  0x75 0xD0   0x96    Critical: discharge current too high (16.0)       A          0.1
  ESP_LOGI(TAG, "Critical: Discharge current too high: %.1f A", (daly_get_16bit(47) - 30000) * 0.1f);

  //  49   2  0x00 0x55   0x97    Warning: charging temperature too high (45)      °C         1
  ESP_LOGI(TAG, "Warning: Charging temperature too high: %d °C", daly_get_16bit(49) - 40);

  //  51   2  0x00 0x55   0x98    Critical: charging temperature too high (45)      °C         1
  ESP_LOGI(TAG, "Critical: Charging temperature too high: %d °C", daly_get_16bit(51) - 40);

  //  53   2  0x00 0x28   0x99    Warning: charging temperature too low (0)        °C         1
  ESP_LOGI(TAG, "Warning: Charging temperature too low: %d °C", daly_get_16bit(53) - 40);

  //  55   2  0x00 0x28   0x9A    Critical: charging temperature too low (0)        °C         1
  ESP_LOGI(TAG, "Critical: Charging temperature too low: %d °C", daly_get_16bit(55) - 40);

  //  57   2  0x00 0x6E   0x9B    Warning: discharge temperature too high (70)     °C         1
  ESP_LOGI(TAG, "Warning: Discharge temperature too high: %d °C", daly_get_16bit(57) - 40);

  //  59   2  0x00 0x6E   0x9C    Critical: discharge temperature too high (70)     °C         1
  ESP_LOGI(TAG, "Critical: Discharge temperature too high: %d °C", daly_get_16bit(59) - 40);

  //  61   2  0x00 0x27   0x9D    Warning: discharge temperature too low (-1)      °C         1
  ESP_LOGI(TAG, "Warning: Discharge temperature too low: %d °C", daly_get_16bit(61) - 40);

  //  63   2  0x00 0x27   0x9E    Critical: discharge temperature too low (-1)      °C         1
  ESP_LOGI(TAG, "Critical: Discharge temperature too low: %d °C", daly_get_16bit(63) - 40);

  //  65   2  0x00 0xFF   0x9F    Warning: excessive voltage difference (255)      mV         1
  ESP_LOGI(TAG, "Warning: Excessive voltage difference: %d mV", daly_get_16bit(65));

  //  67   2  0x00 0xFF   0xA0    Critical: excessive voltage difference (255)      mV         1
  ESP_LOGI(TAG, "Critical: Excessive voltage difference: %d mV", daly_get_16bit(67));

  //  69   2  0x00 0xFF   0xA1    Warning: excessive temperature difference (255)  °C         1
  ESP_LOGI(TAG, "Warning: Excessive temperature difference: %d °C", daly_get_16bit(69));

  //  71   2  0x00 0xFF   0xA2    Critical: excessive temperature difference (255)  °C         1
  ESP_LOGI(TAG, "Critical: Excessive temperature difference: %d °C", daly_get_16bit(71));

  //  73   2  0x0C 0x80   0xA3    Balancing turn on voltage (3200)                        mV         1
  ESP_LOGI(TAG, "Balancing turn on voltage: %d mV", daly_get_16bit(73));

  //  75   2  0x00 0x14   0xA4    Equilibrium opening voltage difference (20)             mV         1
  ESP_LOGI(TAG, "Equilibrium opening voltage difference: %d mV", daly_get_16bit(75));

  //  77   2  0x00 0x01   0xA5    Charging MOS switch (0: off, 1: on)                     -          1
  ESP_LOGI(TAG, "Charging MOS switch: %s", ONOFF((bool) daly_get_16bit(77)));
  this->publish_state_(this->charging_switch_, (bool) daly_get_16bit(77));

  //  79   2  0x00 0x01   0xA6    Discharge MOS switch (0: off, 1: on)                    -          1
  ESP_LOGI(TAG, "Discharge MOS switch: %s", ONOFF((bool) daly_get_16bit(79)));
  this->publish_state_(this->discharging_switch_, (bool) daly_get_16bit(79));

  //  81   2  0x02 0xA8   0xA7    SOC settings (68.0)                                     %          0.1
  ESP_LOGI(TAG, "SOC settings: %.1f %%", daly_get_16bit(81) * 0.1f);

  //  83   2  0x00 0x57   0xA8    MOS temperature protection alarm (7)                    °C         1
  ESP_LOGI(TAG, "MOS temperature protection alarm: %d °C", daly_get_16bit(83) - 40);

  //  85   2  0x7F 0x8B   CRC

  this->publish_settings_numbers_(data, DALY_COMMAND_REQ_SETTINGS_START);
}

void DalyBmsBle::publish_settings_numbers_(const std::vector<uint8_t> &data, uint16_t start_address) {
  // data: [start] [function] [data_len] [registers...] [crc_lo] [crc_hi]
  const size_t register_count = data[2] / 2;
  for (auto &sn : this->settings_numbers_) {
    if (sn.address == DALY_REGISTER_UNSUPPORTED || sn.address < start_address ||
        sn.address >= start_address + register_count)
      continue;
    size_t i = 3 + (sn.address - start_address) * 2;
    uint16_t raw = (uint16_t(data[i]) << 8) | uint16_t(data[i + 1]);
    this->publish_state_(sn.number, (raw - sn.offset) / sn.factor);
  }
}

void DalyBmsBle::decode_p81_settings_data_(const std::vector<uint8_t> &data) {
  if (data.size() != DALY_FRAME_LEN_P81_SETTINGS1 + 5 || data[2] != DALY_FRAME_LEN_P81_SETTINGS1) {
    ESP_LOGW(TAG, "decode_p81_settings_data_: unexpected frame size %zu", data.size());
    return;
  }
  log_frame_hex(TAG, "[P81] Settings registers 0x0100-0x0150", data);

  auto daly_register = [&](uint16_t address) -> uint16_t {
    size_t i = 3 + (address - DALY_COMMAND_REQ_P81_SETTINGS1_START) * 2;
    return (uint16_t(data[i]) << 8) | uint16_t(data[i + 1]);
  };

  // 0x0119  Balance switch (0: off, 1: on)
  this->publish_state_(this->balancer_switch_, daly_register(DALY_P81_REGISTER_BALANCER_SWITCH) == 1);

  // 0x0121  Charging MOS switch control (0: off, 1: on)
  this->publish_state_(this->charging_switch_, daly_register(DALY_P81_REGISTER_CHARGING_SWITCH) == 1);

  // 0x0122  Discharging MOS switch control (0: off, 1: on)
  this->publish_state_(this->discharging_switch_, daly_register(DALY_P81_REGISTER_DISCHARGING_SWITCH) == 1);

  this->publish_settings_numbers_(data, DALY_COMMAND_REQ_P81_SETTINGS1_START);
}

void DalyBmsBle::decode_p81_settings2_data_(const std::vector<uint8_t> &data) {
  if (data.size() != DALY_FRAME_LEN_P81_SETTINGS2 + 5 || data[2] != DALY_FRAME_LEN_P81_SETTINGS2) {
    ESP_LOGW(TAG, "decode_p81_settings2_data_: unexpected frame size %zu", data.size());
    return;
  }
  log_frame_hex(TAG, "[P81] Settings registers 0x0151-0x0177", data);

  this->publish_settings_numbers_(data, DALY_COMMAND_REQ_P81_SETTINGS2_START);
}

void DalyBmsBle::decode_balancer_switch_data_(const std::vector<uint8_t> &data) {
  if (data.size() != DALY_FRAME_LEN_BALANCER_SWITCH + 5) {
    ESP_LOGW(TAG, "decode_balancer_switch_data_: unexpected frame size %zu", data.size());
    return;
  }
  // Frame layout: D2 03 02 [val_hi] [val_lo] [crc_lo] [crc_hi]
  // Byte 3–4: register 0x00CF  (0: off, 1: on)
  bool state = (data[3] << 8 | data[4]) != 0;
  ESP_LOGI(TAG, "Balancer switch: %s", ONOFF(state));
  this->publish_state_(this->balancer_switch_, state);
}

void DalyBmsBle::decode_version_data_(const std::vector<uint8_t> &data) {
  if (data.size() != DALY_FRAME_LEN_VERSIONS + 5) {
    ESP_LOGW(TAG, "decode_version_data_: unexpected frame size %zu", data.size());
    return;
  }
  ESP_LOGI(TAG, "Software/hardware version frame received");
  log_hex_chunked(TAG, data.data(), data.size());

  // See docs/dalyModbusProtocol.xlsx
  //
  // Byte Len Payload              Description                      Unit  Precision
  //   0   1  0xD2                 Start of frame
  //   1   1  0x03                 Start of frame
  //   2   1  0x40                 Data length
  //   3  32  0x34 0x30 0x31 0x30 0x31 0x32 0x00 0x00 0x00 0x00
  //          0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00
  //          0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00
  //          0x00 0x00            Software version
  auto sw_begin = data.begin() + 3;
  auto software_version = std::string(sw_begin, std::find(sw_begin, sw_begin + 32, '\0'));
  ESP_LOGI(TAG, "Software version: %s", software_version.c_str());
  this->publish_state_(this->software_version_text_sensor_, software_version);

  //  35  32  0x42 0x4D 0x53 0x00 0x00 0x00 0x00 0x00 0x00 0x00
  //          0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00
  //          0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00
  //          0x00 0x00            Hardware version
  auto hw_begin = data.begin() + 35;
  auto hardware_version = std::string(hw_begin, std::find(hw_begin, hw_begin + 32, '\0'));
  ESP_LOGI(TAG, "Hardware version: %s", hardware_version.c_str());
  this->publish_state_(this->hardware_version_text_sensor_, hardware_version);

  //  67   2  0x65 0x13            CRC
}

void DalyBmsBle::decode_password_data_(const std::vector<uint8_t> &data) {
  if (data.size() != DALY_FRAME_LEN_PASSWORD + 5) {
    ESP_LOGW(TAG, "decode_password_data_: unexpected frame size %zu", data.size());
    return;
  }
  ESP_LOGI(TAG, "Password frame received");
  log_hex_chunked(TAG, data.data(), data.size());

  // See docs/dalyModbusProtocol.xlsx
  //
  // Byte Len Payload              Description                      Unit  Precision
  //   0   1  0xD2                 Start of frame
  //   1   1  0x03                 Start of frame
  //   2   1  0x06                 Data length
  //   3   6  0x31 0x32 0x33 0x34 0x35 0x36   Password
  ESP_LOGI(TAG, "Password: %s", std::string(data.begin() + 3, data.begin() + 3 + 6).c_str());

  //   9   2  0x4C 0x69            CRC
}

void DalyBmsBle::dump_config() {  // NOLINT(google-readability-function-size,readability-function-size)
  ESP_LOGCONFIG(TAG, "DalyBmsBle:");

  LOG_BINARY_SENSOR("", "Online Status", this->online_status_binary_sensor_);
  LOG_BINARY_SENSOR("", "Charging", this->charging_binary_sensor_);
  LOG_BINARY_SENSOR("", "Discharging", this->discharging_binary_sensor_);

  LOG_SENSOR("", "Total voltage", this->total_voltage_sensor_);
  LOG_SENSOR("", "Current", this->current_sensor_);
  LOG_SENSOR("", "Power", this->power_sensor_);
  LOG_SENSOR("", "Charging power", this->charging_power_sensor_);
  LOG_SENSOR("", "Discharging power", this->discharging_power_sensor_);
  LOG_SENSOR("", "Error bitmask", this->error_bitmask_sensor_);
  LOG_SENSOR("", "State of charge", this->state_of_charge_sensor_);
  LOG_SENSOR("", "Charging cycles", this->charging_cycles_sensor_);
  LOG_SENSOR("", "Min cell voltage", this->min_cell_voltage_sensor_);
  LOG_SENSOR("", "Max cell voltage", this->max_cell_voltage_sensor_);
  LOG_SENSOR("", "Min voltage cell", this->min_voltage_cell_sensor_);
  LOG_SENSOR("", "Max voltage cell", this->max_voltage_cell_sensor_);
  LOG_SENSOR("", "Delta cell voltage", this->delta_cell_voltage_sensor_);
  LOG_SENSOR("", "Average cell voltage", this->average_cell_voltage_sensor_);
  LOG_BINARY_SENSOR("", "Balancing", this->balancing_binary_sensor_);
  LOG_SENSOR("", "Temperature 1", this->temperatures_[0].temperature_sensor_);
  LOG_SENSOR("", "Temperature 2", this->temperatures_[1].temperature_sensor_);
  LOG_SENSOR("", "Temperature 3", this->temperatures_[2].temperature_sensor_);
  LOG_SENSOR("", "Temperature 4", this->temperatures_[3].temperature_sensor_);
  LOG_SENSOR("", "Temperature 5", this->temperatures_[4].temperature_sensor_);
  LOG_SENSOR("", "Temperature 6", this->temperatures_[5].temperature_sensor_);
  LOG_SENSOR("", "Temperature 7", this->temperatures_[6].temperature_sensor_);
  LOG_SENSOR("", "Temperature 8", this->temperatures_[7].temperature_sensor_);
  LOG_SENSOR("", "Cell Voltage 1", this->cells_[0].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 2", this->cells_[1].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 3", this->cells_[2].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 4", this->cells_[3].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 5", this->cells_[4].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 6", this->cells_[5].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 7", this->cells_[6].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 8", this->cells_[7].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 9", this->cells_[8].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 10", this->cells_[9].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 11", this->cells_[10].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 12", this->cells_[11].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 13", this->cells_[12].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 14", this->cells_[13].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 15", this->cells_[14].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 16", this->cells_[15].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 17", this->cells_[16].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 18", this->cells_[17].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 19", this->cells_[18].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 20", this->cells_[19].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 21", this->cells_[20].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 22", this->cells_[21].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 23", this->cells_[22].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 24", this->cells_[23].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 25", this->cells_[24].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 26", this->cells_[25].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 27", this->cells_[26].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 28", this->cells_[27].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 29", this->cells_[28].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 30", this->cells_[29].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 31", this->cells_[30].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 32", this->cells_[31].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 33", this->cells_[32].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 34", this->cells_[33].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 35", this->cells_[34].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 36", this->cells_[35].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 37", this->cells_[36].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 38", this->cells_[37].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 39", this->cells_[38].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 40", this->cells_[39].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 41", this->cells_[40].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 42", this->cells_[41].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 43", this->cells_[42].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 44", this->cells_[43].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 45", this->cells_[44].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 46", this->cells_[45].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 47", this->cells_[46].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell Voltage 48", this->cells_[47].cell_voltage_sensor_);
  LOG_SENSOR("", "Cell count", this->cell_count_sensor_);
  LOG_SENSOR("", "Temperature sensors", this->temperature_sensors_sensor_);
  LOG_SENSOR("", "Capacity remaining", this->capacity_remaining_sensor_);
  LOG_SENSOR("", "Balance current", this->balance_current_sensor_);
  LOG_SENSOR("", "Mosfet temperature", this->mosfet_temperature_sensor_);
  LOG_SENSOR("", "Board temperature", this->board_temperature_sensor_);
  LOG_SENSOR("", "Max battery temperature", this->max_battery_temperature_sensor_);
  LOG_SENSOR("", "Max battery temperature probe", this->max_battery_temperature_probe_sensor_);
  LOG_SENSOR("", "Min battery temperature", this->min_battery_temperature_sensor_);
  LOG_SENSOR("", "Min battery temperature probe", this->min_battery_temperature_probe_sensor_);
  LOG_SENSOR("", "Energy", this->energy_sensor_);
  LOG_BINARY_SENSOR("", "Precharging", this->precharging_binary_sensor_);
  LOG_SENSOR("", "Remaining range", this->remaining_range_sensor_);
  LOG_SENSOR("", "Temperature difference", this->temperature_difference_sensor_);
  LOG_SENSOR("", "RSOC", this->rsoc_sensor_);
  LOG_BINARY_SENSOR("", "Heating", this->heating_binary_sensor_);
  LOG_BINARY_SENSOR("", "Fan", this->fan_binary_sensor_);
  LOG_BINARY_SENSOR("", "Charger detected", this->charger_detected_binary_sensor_);
  LOG_BINARY_SENSOR("", "Load detected", this->load_detected_binary_sensor_);
  LOG_SENSOR("", "Wakeup source", this->wakeup_source_sensor_);

  LOG_TEXT_SENSOR("", "Errors", this->errors_text_sensor_);
  LOG_TEXT_SENSOR("", "Errors Bitmask Hex", this->errors_bitmask_hex_text_sensor_);
  LOG_TEXT_SENSOR("", "Battery Status", this->battery_status_text_sensor_);
  LOG_TEXT_SENSOR("", "Software Version", this->software_version_text_sensor_);
  LOG_TEXT_SENSOR("", "Hardware Version", this->hardware_version_text_sensor_);
  LOG_TEXT_SENSOR("", "Platform Version", this->platform_version_text_sensor_);

  LOG_SWITCH("", "Balancer", this->balancer_switch_);
  LOG_SWITCH("", "Charging", this->charging_switch_);
  LOG_SWITCH("", "Discharging", this->discharging_switch_);
}

void DalyBmsBle::track_online_status_() {
  if (this->no_response_count_ < MAX_NO_RESPONSE_COUNT)
    this->no_response_count_++;
  if (this->no_response_count_ == MAX_NO_RESPONSE_COUNT) {
    this->publish_device_unavailable_();
    this->no_response_count_++;
  }
}

void DalyBmsBle::reset_online_status_tracker_() {
  this->no_response_count_ = 0;
  this->publish_state_(this->online_status_binary_sensor_, true);
}

void DalyBmsBle::publish_device_unavailable_() {
  this->publish_state_(this->online_status_binary_sensor_, false);

  this->invalidate_binary_sensor_(this->balancing_binary_sensor_);
  this->invalidate_binary_sensor_(this->charging_binary_sensor_);
  this->invalidate_binary_sensor_(this->discharging_binary_sensor_);
  this->invalidate_binary_sensor_(this->precharging_binary_sensor_);
  this->invalidate_binary_sensor_(this->heating_binary_sensor_);
  this->invalidate_binary_sensor_(this->fan_binary_sensor_);
  this->invalidate_binary_sensor_(this->charger_detected_binary_sensor_);
  this->invalidate_binary_sensor_(this->load_detected_binary_sensor_);

  this->publish_state_(this->total_voltage_sensor_, NAN);
  this->publish_state_(this->current_sensor_, NAN);
  this->publish_state_(this->power_sensor_, NAN);
  this->publish_state_(this->charging_power_sensor_, NAN);
  this->publish_state_(this->discharging_power_sensor_, NAN);
  this->publish_state_(this->error_bitmask_sensor_, NAN);
  this->publish_state_(this->state_of_charge_sensor_, NAN);
  this->publish_state_(this->charging_cycles_sensor_, NAN);
  this->publish_state_(this->min_cell_voltage_sensor_, NAN);
  this->publish_state_(this->max_cell_voltage_sensor_, NAN);
  this->publish_state_(this->min_voltage_cell_sensor_, NAN);
  this->publish_state_(this->max_voltage_cell_sensor_, NAN);
  this->publish_state_(this->delta_cell_voltage_sensor_, NAN);
  this->publish_state_(this->average_cell_voltage_sensor_, NAN);
  this->publish_state_(this->cell_count_sensor_, NAN);
  this->publish_state_(this->temperature_sensors_sensor_, NAN);
  this->publish_state_(this->capacity_remaining_sensor_, NAN);
  this->publish_state_(this->balance_current_sensor_, NAN);
  this->publish_state_(this->mosfet_temperature_sensor_, NAN);
  this->publish_state_(this->board_temperature_sensor_, NAN);
  this->publish_state_(this->max_battery_temperature_sensor_, NAN);
  this->publish_state_(this->max_battery_temperature_probe_sensor_, NAN);
  this->publish_state_(this->min_battery_temperature_sensor_, NAN);
  this->publish_state_(this->min_battery_temperature_probe_sensor_, NAN);
  this->publish_state_(this->energy_sensor_, NAN);
  this->publish_state_(this->remaining_range_sensor_, NAN);
  this->publish_state_(this->temperature_difference_sensor_, NAN);
  this->publish_state_(this->rsoc_sensor_, NAN);
  this->publish_state_(this->wakeup_source_sensor_, NAN);
  for (auto &cell : this->cells_)
    this->publish_state_(cell.cell_voltage_sensor_, NAN);
  for (auto &temp : this->temperatures_)
    this->publish_state_(temp.temperature_sensor_, NAN);
  this->publish_state_(this->battery_status_text_sensor_, "Offline");
  this->publish_state_(this->errors_text_sensor_, "Offline");
  this->publish_state_(this->errors_bitmask_hex_text_sensor_, "Offline");
}

void DalyBmsBle::publish_state_(binary_sensor::BinarySensor *binary_sensor, const bool &state) {
  if (binary_sensor == nullptr)
    return;

  binary_sensor->publish_state(state);
}

void DalyBmsBle::invalidate_binary_sensor_(binary_sensor::BinarySensor *binary_sensor) {
  if (binary_sensor == nullptr)
    return;

  binary_sensor->invalidate_state();
}

void DalyBmsBle::publish_state_(sensor::Sensor *sensor, float value) {
  if (sensor == nullptr)
    return;

  sensor->publish_state(value);
}

void DalyBmsBle::publish_state_(number::Number *obj, float value) {
  if (obj == nullptr)
    return;

  obj->publish_state(value);
}

void DalyBmsBle::publish_state_(switch_::Switch *obj, const bool &state) {
  if (obj == nullptr)
    return;

  obj->publish_state(state);
}

void DalyBmsBle::publish_state_(text_sensor::TextSensor *text_sensor, const std::string &state) {
  if (text_sensor == nullptr)
    return;

  text_sensor->publish_state(state);
}

std::string DalyBmsBle::bitmask_to_string_(const char *const messages[], const uint8_t &messages_size,
                                           const uint64_t &mask) {
  std::string values;
  if (mask) {
    for (uint8_t i = 0; i < messages_size; i++) {
      if (mask & (1ULL << i)) {
        values.append(messages[i]);
        values.append(";");
      }
    }
    if (!values.empty()) {
      values.pop_back();
    }
  }
  return values;
}

void DalyBmsBle::decode_p81_cells_data_(const std::vector<uint8_t> &data) {
  if (data.size() != DALY_FRAME_LEN_P81_CELLS + 5) {
    ESP_LOGW(TAG, "decode_p81_cells_data_: unexpected frame size %zu", data.size());
    return;
  }
  // Response to realDataCmd00_40: registers 0-63
  // frame: [0x81, 0x03, 0x80, reg0_hi, reg0_lo, reg1_hi, reg1_lo, ..., crc_lo, crc_hi]
  auto daly_offset_get_16bit = [&](uint8_t reg) -> uint16_t {
    size_t i = 3 + reg * 2;
    return (uint16_t(data[i]) << 8) | data[i + 1];
  };

  uint8_t cells = std::min((uint8_t) daly_offset_get_16bit(0x3C), (uint8_t) 48);        // reg 60 = cell count
  uint8_t temp_sensors = std::min((uint8_t) daly_offset_get_16bit(0x3D), (uint8_t) 8);  // reg 61 = temp sensor count

  ESP_LOGI(TAG, "[P81] RT1: cells=%u temp_sensors=%u", cells, temp_sensors);

  float min_cell_voltage = 100.0f, max_cell_voltage = -100.0f, avg_cell_voltage = 0.0f;
  uint8_t min_voltage_cell = 0, max_voltage_cell = 0;
  for (uint8_t i = 0; i < cells; i++) {
    float cell_voltage = daly_offset_get_16bit(i) * 0.001f;
    avg_cell_voltage += cell_voltage;
    if (cell_voltage > 0.0f && cell_voltage < min_cell_voltage) {
      min_cell_voltage = cell_voltage;
      min_voltage_cell = i + 1;
    }
    if (cell_voltage > max_cell_voltage) {
      max_cell_voltage = cell_voltage;
      max_voltage_cell = i + 1;
    }
    this->publish_state_(this->cells_[i].cell_voltage_sensor_, cell_voltage);
  }
  // Without cells there is no average and no max. Without a cell above 0 V there is no min.
  avg_cell_voltage = cells > 0 ? avg_cell_voltage / cells : NAN;
  if (max_voltage_cell == 0)
    max_cell_voltage = NAN;
  if (min_voltage_cell == 0)
    min_cell_voltage = NAN;

  this->publish_state_(this->min_cell_voltage_sensor_, min_cell_voltage);
  this->publish_state_(this->max_cell_voltage_sensor_, max_cell_voltage);
  this->publish_state_(this->average_cell_voltage_sensor_, avg_cell_voltage);
  this->publish_state_(this->delta_cell_voltage_sensor_, max_cell_voltage - min_cell_voltage);
  this->publish_state_(this->min_voltage_cell_sensor_, min_voltage_cell > 0 ? (float) min_voltage_cell : NAN);
  this->publish_state_(this->max_voltage_cell_sensor_, max_voltage_cell > 0 ? (float) max_voltage_cell : NAN);
  this->publish_state_(this->cell_count_sensor_, (float) cells);

  // Temperatures: registers 48-55 (offset -40)
  this->publish_state_(this->temperature_sensors_sensor_, (float) temp_sensors);
  for (uint8_t i = 0; i < temp_sensors; i++) {
    this->publish_state_(this->temperatures_[i].temperature_sensor_, daly_temperature(daly_offset_get_16bit(0x30 + i)));
  }

  float total_voltage = daly_offset_get_16bit(0x38) * 0.1f;      // reg 56
  float current = (daly_offset_get_16bit(0x39) - 30000) * 0.1f;  // reg 57, offset -30000

  this->publish_state_(this->total_voltage_sensor_, total_voltage);
  this->publish_state_(this->current_sensor_, current);
  this->publish_state_(this->state_of_charge_sensor_, daly_offset_get_16bit(0x3A) * 0.1f);  // reg 58

  float power = total_voltage * current;
  this->publish_state_(this->power_sensor_, power);
  this->publish_state_(this->charging_power_sensor_, std::max(0.0f, power));
  this->publish_state_(this->discharging_power_sensor_, std::abs(std::min(0.0f, power)));

  ESP_LOGI(TAG, "[P81] RT1: %.1fV  %.1fA  SOC=%.1f%%  cells=%u  temps=%u  max_cell=%.3fV  min_cell=%.3fV",
           total_voltage, current, daly_offset_get_16bit(0x3A) * 0.1f, cells, temp_sensors, max_cell_voltage,
           min_cell_voltage);
}

void DalyBmsBle::decode_p81_status_data_(const std::vector<uint8_t> &data) {
  if (data.size() != DALY_FRAME_LEN_P81_STATUS + 5) {
    ESP_LOGW(TAG, "decode_p81_status_data_: unexpected frame size %zu", data.size());
    return;
  }
  // Response to realDataCmd41_7E: registers 65-126
  auto daly_offset_get_16bit = [&](uint8_t reg) -> uint16_t {
    size_t i = 3 + (reg - 0x41) * 2;
    return (uint16_t(data[i]) << 8) | data[i + 1];
  };

  // reg 72: charge/discharge status (0=idle, 1=charging, 2=discharging)
  uint16_t status = daly_offset_get_16bit(0x48);
  const char *status_name = status == 0 ? "Idle" : status == 1 ? "Charging" : status == 2 ? "Discharging" : "Unknown";
  this->publish_state_(this->battery_status_text_sensor_, status_name);

  // reg 75: remaining capacity (0.1 Ah)
  this->publish_state_(this->capacity_remaining_sensor_, daly_offset_get_16bit(0x4B) * 0.1f);

  // reg 76: charging cycles
  this->publish_state_(this->charging_cycles_sensor_, (float) daly_offset_get_16bit(0x4C));

  // reg 77: balancing state (0=off, 1=passive, 2=active)
  this->publish_state_(this->balancing_binary_sensor_, daly_offset_get_16bit(0x4D) != 0);

  // reg 78: balance current (offset -30000, factor 0.001 A)
  this->publish_state_(this->balance_current_sensor_, (daly_offset_get_16bit(0x4E) - 30000) * 0.001f);

  // reg 67: max battery temperature (offset -40)
  this->publish_state_(this->max_battery_temperature_sensor_, daly_temperature(daly_offset_get_16bit(0x43)));

  // reg 68: max battery temperature probe index
  this->publish_state_(this->max_battery_temperature_probe_sensor_, (float) daly_offset_get_16bit(0x44));

  // reg 69: min battery temperature (offset -40)
  this->publish_state_(this->min_battery_temperature_sensor_, daly_temperature(daly_offset_get_16bit(0x45)));

  // reg 70: min battery temperature probe index
  this->publish_state_(this->min_battery_temperature_probe_sensor_, (float) daly_offset_get_16bit(0x46));

  // reg 82: charging MOSFET (0=off, 1=on)
  this->publish_state_(this->charging_binary_sensor_, daly_offset_get_16bit(0x52) == 1);

  // reg 83: discharging MOSFET (0=off, 1=on)
  this->publish_state_(this->discharging_binary_sensor_, daly_offset_get_16bit(0x53) == 1);

  // reg 84: pre-charge MOSFET (0=off, 1=on)
  this->publish_state_(this->precharging_binary_sensor_, daly_offset_get_16bit(0x54) == 1);

  // reg 71: temperature difference (no offset)
  this->publish_state_(this->temperature_difference_sensor_, (float) daly_offset_get_16bit(0x47));

  // reg 73: charger detected (0=no, 1=yes)
  this->publish_state_(this->charger_detected_binary_sensor_, daly_offset_get_16bit(0x49) == 1);

  // reg 74: load detected (0=no, 1=yes)
  this->publish_state_(this->load_detected_binary_sensor_, daly_offset_get_16bit(0x4A) == 1);

  // reg 85: heating MOSFET (0=off, 1=on)
  this->publish_state_(this->heating_binary_sensor_, daly_offset_get_16bit(0x55) == 1);

  // reg 86: fan MOSFET (0=off, 1=on)
  this->publish_state_(this->fan_binary_sensor_, daly_offset_get_16bit(0x56) == 1);

  // reg 89: energy counter (Wh)
  this->publish_state_(this->energy_sensor_, (float) daly_offset_get_16bit(0x59));

  // reg 94: remaining range (0.1 km, 0xFFFF: not available)
  uint16_t remaining_range = daly_offset_get_16bit(0x5E);
  this->publish_state_(this->remaining_range_sensor_, remaining_range == 0xFFFF ? NAN : remaining_range * 0.1f);

  // reg 107: wake-up source (raw, encoding not confirmed)
  this->publish_state_(this->wakeup_source_sensor_, (float) daly_offset_get_16bit(0x6B));

  // reg 108: RSOC (0.1 %)
  this->publish_state_(this->rsoc_sensor_, daly_offset_get_16bit(0x6C) * 0.1f);

  // reg 90: MOSFET temperature (offset -40)
  this->publish_state_(this->mosfet_temperature_sensor_, daly_temperature(daly_offset_get_16bit(0x5A)));

  // reg 91: board/ambient temperature (offset -40)
  this->publish_state_(this->board_temperature_sensor_, daly_temperature(daly_offset_get_16bit(0x5B)));

  // reg 102-105: fault status 1-4. Same alarm bits as the D2 registers 0x3A-0x3D, but in the
  // opposite byte: swap each register to reuse the D2 bit layout of the ERRORS table.
  uint64_t alarms = 0;
  for (uint8_t reg = 0x66; reg <= 0x69; reg++) {
    uint16_t value = daly_offset_get_16bit(reg);
    alarms = (alarms << 16) | uint16_t(std::rotl(value, 8));
  }
  this->publish_state_(this->errors_text_sensor_, bitmask_to_string_(ERRORS, ERRORS_SIZE, alarms));
  char errors_hex[BITMASK_HEX_SIZE];
  this->publish_state_(this->errors_bitmask_hex_text_sensor_, format_bitmask_hex(errors_hex, alarms));

  ESP_LOGI(TAG, "[P81] RT2: status=%s  capacity=%.1fAh  cycles=%u  bal=%u  chg_mos=%u  dis_mos=%u  mosfet_temp=%.0f°C",
           status_name, daly_offset_get_16bit(0x4B) * 0.1f, daly_offset_get_16bit(0x4C), daly_offset_get_16bit(0x4D),
           daly_offset_get_16bit(0x52), daly_offset_get_16bit(0x53), daly_temperature(daly_offset_get_16bit(0x5A)));
}

void DalyBmsBle::decode_p81_version_data_(const std::vector<uint8_t> &data) {
  if (data.size() != DALY_FRAME_LEN_P81_VERSION + 5) {
    ESP_LOGW(TAG, "decode_p81_version_data_: unexpected frame size %zu", data.size());
    return;
  }
  // Byte Len Register        Description
  //   3  14  0x0178-0x017E   Software version (ASCII, null-padded)
  //  17  14  0x017F-0x0185   Hardware version (ASCII, null-padded)
  //  31  14  0x0186-0x018C   Platform version (ASCII, null-padded)
  //
  // The fields aren't necessarily null-terminated: a 14-character software version
  // fills its field completely and is directly followed by the hardware version.
  auto sw_begin = data.begin() + 3;
  auto software_version = std::string(sw_begin, std::find(sw_begin, sw_begin + 14, '\0'));
  ESP_LOGI(TAG, "[P81] Software version: %s", software_version.c_str());
  this->publish_state_(this->software_version_text_sensor_, software_version);

  auto hw_begin = data.begin() + 17;
  auto hardware_version = std::string(hw_begin, std::find(hw_begin, hw_begin + 14, '\0'));
  ESP_LOGI(TAG, "[P81] Hardware version: %s", hardware_version.c_str());
  this->publish_state_(this->hardware_version_text_sensor_, hardware_version);

  auto platform_begin = data.begin() + 31;
  auto platform_version = std::string(platform_begin, std::find(platform_begin, platform_begin + 14, '\0'));
  ESP_LOGI(TAG, "[P81] Platform version: %s", platform_version.c_str());
  this->publish_state_(this->platform_version_text_sensor_, platform_version);
}

}  // namespace esphome::daly_bms_ble
