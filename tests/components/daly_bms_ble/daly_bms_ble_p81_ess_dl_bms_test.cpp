#include <gtest/gtest.h>
#include "common.h"

namespace esphome::daly_bms_ble::testing {

// ── Cells frame (reg 0-63) ───────────────────────────────────────────────────

TEST(DalyBmsBleEssDlBmsCellsTest, NullSensorsDoNotCrash) {
  TestableDalyBmsBle bms;
  bms.decode_p81_cells_data_(P81_CELLS_FRAME);
}

TEST(DalyBmsBleEssDlBmsCellsTest, WrongFrameSizeIsRejected) {
  TestableDalyBmsBle bms;
  sensor::Sensor voltage;
  bms.set_total_voltage_sensor(&voltage);

  bms.decode_p81_cells_data_(P81_REGISTER_0X00CF_FRAME);

  EXPECT_FALSE(voltage.has_state());
}

TEST(DalyBmsBleEssDlBmsCellsTest, TotalVoltage) {
  TestableDalyBmsBle bms;
  sensor::Sensor voltage;
  bms.set_total_voltage_sensor(&voltage);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  EXPECT_NEAR(voltage.state, 53.0f, 0.01f);
}

TEST(DalyBmsBleEssDlBmsCellsTest, Current) {
  TestableDalyBmsBle bms;
  sensor::Sensor current;
  bms.set_current_sensor(&current);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  EXPECT_NEAR(current.state, -8.9f, 0.01f);
}

TEST(DalyBmsBleEssDlBmsCellsTest, StateOfCharge) {
  TestableDalyBmsBle bms;
  sensor::Sensor soc;
  bms.set_state_of_charge_sensor(&soc);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  EXPECT_NEAR(soc.state, 86.4f, 0.01f);
}

TEST(DalyBmsBleEssDlBmsCellsTest, CellCount) {
  TestableDalyBmsBle bms;
  sensor::Sensor cell_count;
  bms.set_cell_count_sensor(&cell_count);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  EXPECT_FLOAT_EQ(cell_count.state, 16.0f);
}

TEST(DalyBmsBleEssDlBmsCellsTest, TemperatureSensors) {
  TestableDalyBmsBle bms;
  sensor::Sensor temp_sensors;
  bms.set_temperature_sensors_sensor(&temp_sensors);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  EXPECT_FLOAT_EQ(temp_sensors.state, 4.0f);
}

TEST(DalyBmsBleEssDlBmsCellsTest, SixteenCellVoltages) {
  TestableDalyBmsBle bms;
  sensor::Sensor cells[16];
  for (int i = 0; i < 16; i++)
    bms.set_cell_voltage_sensor(i, &cells[i]);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  EXPECT_NEAR(cells[0].state, 3.316f, 0.001f);   // C1
  EXPECT_NEAR(cells[1].state, 3.312f, 0.001f);   // C2  min
  EXPECT_NEAR(cells[2].state, 3.315f, 0.001f);   // C3
  EXPECT_NEAR(cells[8].state, 3.312f, 0.001f);   // C9  also min
  EXPECT_NEAR(cells[15].state, 3.317f, 0.001f);  // C16 max
}

TEST(DalyBmsBleEssDlBmsCellsTest, MinMaxAvgDeltaCellVoltage) {
  TestableDalyBmsBle bms;
  sensor::Sensor min_v, max_v, avg_v, delta_v, min_cell, max_cell;
  bms.set_min_cell_voltage_sensor(&min_v);
  bms.set_max_cell_voltage_sensor(&max_v);
  bms.set_average_cell_voltage_sensor(&avg_v);
  bms.set_delta_cell_voltage_sensor(&delta_v);
  bms.set_min_voltage_cell_sensor(&min_cell);
  bms.set_max_voltage_cell_sensor(&max_cell);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  EXPECT_NEAR(min_v.state, 3.312f, 0.001f);
  EXPECT_NEAR(max_v.state, 3.317f, 0.001f);
  EXPECT_NEAR(avg_v.state, 3.3146875f, 0.0001f);
  EXPECT_NEAR(delta_v.state, 0.005f, 0.001f);
  EXPECT_FLOAT_EQ(min_cell.state, 2.0f);  // C2 is first minimum
  EXPECT_FLOAT_EQ(max_cell.state, 16.0f);
}

TEST(DalyBmsBleEssDlBmsCellsTest, CellStatisticsWithoutCellsAreNan) {
  TestableDalyBmsBle bms;
  sensor::Sensor min_v, max_v, delta, min_cell, max_cell, avg;
  bms.set_min_cell_voltage_sensor(&min_v);
  bms.set_max_cell_voltage_sensor(&max_v);
  bms.set_delta_cell_voltage_sensor(&delta);
  bms.set_min_voltage_cell_sensor(&min_cell);
  bms.set_max_voltage_cell_sensor(&max_cell);
  bms.set_average_cell_voltage_sensor(&avg);

  auto frame = P81_CELLS_FRAME;
  const size_t cell_count = 3 + 0x3C * 2;
  frame[cell_count] = 0x00;  // Cell count = 0
  frame[cell_count + 1] = 0x00;
  bms.decode_p81_cells_data_(frame);

  EXPECT_TRUE(std::isnan(min_v.state));
  EXPECT_TRUE(std::isnan(max_v.state));
  EXPECT_TRUE(std::isnan(delta.state));
  EXPECT_TRUE(std::isnan(min_cell.state));
  EXPECT_TRUE(std::isnan(max_cell.state));
  EXPECT_TRUE(std::isnan(avg.state));
}

TEST(DalyBmsBleEssDlBmsCellsTest, FourTemperaturesAt22Celsius) {
  TestableDalyBmsBle bms;
  sensor::Sensor t1, t2, t3, t4;
  bms.set_temperature_sensor(0, &t1);
  bms.set_temperature_sensor(1, &t2);
  bms.set_temperature_sensor(2, &t3);
  bms.set_temperature_sensor(3, &t4);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  EXPECT_NEAR(t1.state, 22.0f, 0.1f);
  EXPECT_NEAR(t2.state, 22.0f, 0.1f);
  EXPECT_NEAR(t3.state, 22.0f, 0.1f);
  EXPECT_NEAR(t4.state, 22.0f, 0.1f);
}

TEST(DalyBmsBleEssDlBmsCellsTest, TemperatureWithoutSensorIsNan) {
  TestableDalyBmsBle bms;
  sensor::Sensor t1, t2;
  bms.set_temperature_sensor(0, &t1);
  bms.set_temperature_sensor(1, &t2);

  auto frame = P81_CELLS_FRAME;
  const size_t t1_offset = 3 + 0x30 * 2;
  frame[t1_offset] = 0x00;  // Temperature 1 = 0x0000
  frame[t1_offset + 1] = 0x00;
  frame[t1_offset + 2] = 0x00;  // Temperature 2 = 0x00FF
  frame[t1_offset + 3] = 0xFF;
  bms.decode_p81_cells_data_(frame);

  EXPECT_TRUE(std::isnan(t1.state));
  EXPECT_TRUE(std::isnan(t2.state));
}

TEST(DalyBmsBleEssDlBmsCellsTest, PowerCalculation) {
  TestableDalyBmsBle bms;
  sensor::Sensor power, charging_power, discharging_power;
  bms.set_power_sensor(&power);
  bms.set_charging_power_sensor(&charging_power);
  bms.set_discharging_power_sensor(&discharging_power);

  bms.decode_p81_cells_data_(P81_CELLS_FRAME);

  // 53.0V * -8.9A = -471.7W
  EXPECT_NEAR(power.state, -471.7f, 1.0f);
  EXPECT_FLOAT_EQ(charging_power.state, 0.0f);
  EXPECT_NEAR(discharging_power.state, 471.7f, 1.0f);
}

TEST(DalyBmsBleEssDlBmsCellsTest, DispatchedViaOnData) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  sensor::Sensor voltage;
  bms.set_total_voltage_sensor(&voltage);

  bms.queue_command_(0x03, 0x0000, 64);  // reg 0-63
  bms.on_daly_bms_ble_data(P81_CELLS_FRAME);

  EXPECT_NEAR(voltage.state, 53.0f, 0.01f);
}

// ── Status frame (reg 65-126) ────────────────────────────────────────────────

TEST(DalyBmsBleEssDlBmsStatusTest, NullSensorsDoNotCrash) {
  TestableDalyBmsBle bms;
  bms.decode_p81_status_data_(P81_STATUS_FRAME);
}

TEST(DalyBmsBleEssDlBmsStatusTest, WrongFrameSizeIsRejected) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor status;
  bms.set_battery_status_text_sensor(&status);

  bms.decode_p81_status_data_(P81_REGISTER_0X00CF_FRAME);

  EXPECT_EQ(status.state, "");
}

TEST(DalyBmsBleEssDlBmsStatusTest, BatteryStatusDischarging) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor status;
  bms.set_battery_status_text_sensor(&status);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_EQ(status.state, "Discharging");
}

TEST(DalyBmsBleEssDlBmsStatusTest, BatteryStatusOfEveryValue) {
  const std::vector<std::pair<uint8_t, std::string>> cases = {
      {0, "Idle"}, {1, "Charging"}, {2, "Discharging"}, {3, "Unknown"}, {0xFF, "Unknown"}};
  for (const auto &[value, expected] : cases) {
    TestableDalyBmsBle bms;
    text_sensor::TextSensor status;
    bms.set_battery_status_text_sensor(&status);

    auto frame = P81_STATUS_FRAME;
    frame[3 + (0x48 - 0x41) * 2 + 1] = value;  // Charge/discharge status (reg 0x48), low byte
    bms.decode_p81_status_data_(frame);

    EXPECT_EQ(status.state, expected) << "status " << int(value);
  }
}

TEST(DalyBmsBleEssDlBmsStatusTest, CapacityRemaining) {
  TestableDalyBmsBle bms;
  sensor::Sensor capacity;
  bms.set_capacity_remaining_sensor(&capacity);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_NEAR(capacity.state, 271.2f, 0.01f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, ChargingCycles) {
  TestableDalyBmsBle bms;
  sensor::Sensor cycles;
  bms.set_charging_cycles_sensor(&cycles);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_FLOAT_EQ(cycles.state, 7.0f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, BalancingActive) {
  TestableDalyBmsBle bms;
  binary_sensor::BinarySensor balancing;
  bms.set_balancing_binary_sensor(&balancing);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_TRUE(balancing.state);  // reg 0x4D = 7 (non-zero)
}

TEST(DalyBmsBleEssDlBmsStatusTest, ChargingAndDischargingMosfetOn) {
  TestableDalyBmsBle bms;
  binary_sensor::BinarySensor charging, discharging;
  bms.set_charging_binary_sensor(&charging);
  bms.set_discharging_binary_sensor(&discharging);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_TRUE(charging.state);
  EXPECT_TRUE(discharging.state);
}

TEST(DalyBmsBleEssDlBmsStatusTest, MosfetTemperature) {
  TestableDalyBmsBle bms;
  sensor::Sensor mosfet_temp;
  bms.set_mosfet_temperature_sensor(&mosfet_temp);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_NEAR(mosfet_temp.state, 24.0f, 0.1f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, BoardTemperature) {
  TestableDalyBmsBle bms;
  sensor::Sensor board_temp;
  bms.set_board_temperature_sensor(&board_temp);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_NEAR(board_temp.state, 30.0f, 0.1f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, TemperaturesWithoutSensorAreNan) {
  TestableDalyBmsBle bms;
  sensor::Sensor mosfet_temp, board_temp;
  bms.set_mosfet_temperature_sensor(&mosfet_temp);
  bms.set_board_temperature_sensor(&board_temp);

  auto frame = P81_STATUS_FRAME;
  const size_t mosfet_offset = 3 + (0x5A - 0x41) * 2;
  frame[mosfet_offset] = 0x00;  // MOSFET temperature = 0x0000
  frame[mosfet_offset + 1] = 0x00;
  frame[mosfet_offset + 2] = 0x00;  // Board temperature = 0x00FF
  frame[mosfet_offset + 3] = 0xFF;
  bms.decode_p81_status_data_(frame);

  EXPECT_TRUE(std::isnan(mosfet_temp.state));
  EXPECT_TRUE(std::isnan(board_temp.state));
}

TEST(DalyBmsBleEssDlBmsStatusTest, FaultStatusOfCapture) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor errors;
  bms.set_errors_text_sensor(&errors);

  // Fault status 3 (reg 0x68) = 0x0080
  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_EQ(errors.state, "Internal network communication module failure");
}

TEST(DalyBmsBleEssDlBmsStatusTest, ErrorsBitmaskHexOfCapture) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor errors_bitmask_hex;
  bms.set_errors_bitmask_hex_text_sensor(&errors_bitmask_hex);

  // Fault status 3 (reg 0x68) = 0x0080, published in the D2 layout of register 0x3C (bytes swapped)
  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_EQ(errors_bitmask_hex.state, "0x0000000080000000");
}

TEST(DalyBmsBleEssDlBmsStatusTest, ErrorBitmaskIsNotPublished) {
  TestableDalyBmsBle bms;
  sensor::Sensor error_bitmask;
  bms.set_error_bitmask_sensor(&error_bitmask);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_FALSE(error_bitmask.has_state());
}

TEST(DalyBmsBleEssDlBmsStatusTest, FaultStatusUsesSwappedBytes) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor errors;
  bms.set_errors_text_sensor(&errors);

  auto frame = P81_STATUS_FRAME;
  const size_t fault_1 = 3 + (0x66 - 0x41) * 2;
  const size_t fault_3 = 3 + (0x68 - 0x41) * 2;
  frame[fault_1] = 0x01;  // Fault status 1 = 0x0101
  frame[fault_1 + 1] = 0x01;
  frame[fault_3] = 0x01;  // Fault status 3 = 0x0100
  frame[fault_3 + 1] = 0x00;
  bms.decode_p81_status_data_(frame);

  EXPECT_EQ(errors.state, "Charging MOS over-temperature warning;Warning: Cell voltage too high;"
                          "Warning: Charging temperature too high");
}

TEST(DalyBmsBleEssDlBmsStatusTest, MaxBatteryTemperature) {
  TestableDalyBmsBle bms;
  sensor::Sensor max_temp;
  bms.set_max_battery_temperature_sensor(&max_temp);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_NEAR(max_temp.state, 22.0f, 0.1f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, MaxBatteryTemperatureProbe) {
  TestableDalyBmsBle bms;
  sensor::Sensor max_temp_probe;
  bms.set_max_battery_temperature_probe_sensor(&max_temp_probe);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_FLOAT_EQ(max_temp_probe.state, 4.0f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, MinBatteryTemperature) {
  TestableDalyBmsBle bms;
  sensor::Sensor min_temp;
  bms.set_min_battery_temperature_sensor(&min_temp);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_NEAR(min_temp.state, 22.0f, 0.1f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, MinBatteryTemperatureProbe) {
  TestableDalyBmsBle bms;
  sensor::Sensor min_temp_probe;
  bms.set_min_battery_temperature_probe_sensor(&min_temp_probe);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_FLOAT_EQ(min_temp_probe.state, 1.0f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, PrechargingMosfetOff) {
  TestableDalyBmsBle bms;
  binary_sensor::BinarySensor precharging;
  bms.set_precharging_binary_sensor(&precharging);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_FALSE(precharging.state);
}

TEST(DalyBmsBleEssDlBmsStatusTest, Energy) {
  TestableDalyBmsBle bms;
  sensor::Sensor energy;
  bms.set_energy_sensor(&energy);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_FLOAT_EQ(energy.state, 0.0f);
}

TEST(DalyBmsBleEssDlBmsStatusTest, AdditionalValuesOfCapture) {
  TestableDalyBmsBle bms;
  sensor::Sensor remaining_range, temperature_difference, rsoc, wakeup_source;
  binary_sensor::BinarySensor heating, fan, charger_detected, load_detected;
  bms.set_remaining_range_sensor(&remaining_range);
  bms.set_temperature_difference_sensor(&temperature_difference);
  bms.set_rsoc_sensor(&rsoc);
  bms.set_wakeup_source_sensor(&wakeup_source);
  bms.set_heating_binary_sensor(&heating);
  bms.set_fan_binary_sensor(&fan);
  bms.set_charger_detected_binary_sensor(&charger_detected);
  bms.set_load_detected_binary_sensor(&load_detected);

  bms.decode_p81_status_data_(P81_STATUS_FRAME);

  EXPECT_TRUE(std::isnan(remaining_range.state));  // 0xFFFF: not available
  EXPECT_FLOAT_EQ(temperature_difference.state, 0.0f);
  EXPECT_NEAR(rsoc.state, 86.3f, 0.01f);
  EXPECT_FLOAT_EQ(wakeup_source.state, 17.0f);
  EXPECT_FALSE(heating.state);
  EXPECT_FALSE(fan.state);
  EXPECT_FALSE(charger_detected.state);
  EXPECT_FALSE(load_detected.state);
}

TEST(DalyBmsBleEssDlBmsStatusTest, AdditionalValuesSet) {
  TestableDalyBmsBle bms;
  sensor::Sensor remaining_range, temperature_difference;
  binary_sensor::BinarySensor heating, fan, charger_detected, load_detected;
  bms.set_remaining_range_sensor(&remaining_range);
  bms.set_temperature_difference_sensor(&temperature_difference);
  bms.set_heating_binary_sensor(&heating);
  bms.set_fan_binary_sensor(&fan);
  bms.set_charger_detected_binary_sensor(&charger_detected);
  bms.set_load_detected_binary_sensor(&load_detected);

  auto frame = P81_STATUS_FRAME;
  auto set_register = [&frame](uint8_t reg, uint16_t value) {
    frame[3 + (reg - 0x41) * 2] = value >> 8;
    frame[4 + (reg - 0x41) * 2] = value & 0xFF;
  };
  set_register(0x47, 3);     // Temperature difference = 3 °C
  set_register(0x49, 1);     // Charger detected
  set_register(0x4A, 1);     // Load detected
  set_register(0x55, 1);     // Heating MOSFET on
  set_register(0x56, 1);     // Fan MOSFET on
  set_register(0x5E, 1234);  // Remaining range = 123.4 km
  bms.decode_p81_status_data_(frame);

  EXPECT_FLOAT_EQ(temperature_difference.state, 3.0f);
  EXPECT_NEAR(remaining_range.state, 123.4f, 0.01f);
  EXPECT_TRUE(heating.state);
  EXPECT_TRUE(fan.state);
  EXPECT_TRUE(charger_detected.state);
  EXPECT_TRUE(load_detected.state);
}

TEST(DalyBmsBleEssDlBmsStatusTest, DispatchedViaOnData) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  sensor::Sensor capacity;
  bms.set_capacity_remaining_sensor(&capacity);

  bms.queue_command_(0x03, 0x0041, 62);  // reg 65-126
  bms.on_daly_bms_ble_data(P81_STATUS_FRAME);

  EXPECT_NEAR(capacity.state, 271.2f, 0.01f);
}

// ── Settings frame (reg 0x0100-0x0150) ───────────────────────────────────────

TEST(DalyBmsBleEssDlBmsSettingsTest, NullEntitiesDoNotCrash) {
  TestableDalyBmsBle bms;
  bms.decode_p81_settings_data_(P81_SETTINGS_FRAME);
}

TEST(DalyBmsBleEssDlBmsSettingsTest, WrongFrameSizeIsRejected) {
  TestableDalyBmsBle bms;
  TestSwitch balancer;
  bms.set_balancer_switch(&balancer);

  bms.decode_p81_settings_data_(P81_REGISTER_0X00CF_FRAME);

  EXPECT_FALSE(balancer.state);
}

TEST(DalyBmsBleEssDlBmsSettingsTest, Switches) {
  TestableDalyBmsBle bms;
  TestSwitch balancer, charging, discharging;
  bms.set_balancer_switch(&balancer);
  bms.set_charging_switch(&charging);
  bms.set_discharging_switch(&discharging);

  bms.decode_p81_settings_data_(P81_SETTINGS_FRAME);

  EXPECT_TRUE(balancer.state);
  EXPECT_TRUE(charging.state);
  EXPECT_TRUE(discharging.state);
}

TEST(DalyBmsBleEssDlBmsSettingsTest, NumbersUseP81Registers) {
  TestableDalyBmsBle bms;
  TestNumber boards, cells, temps, battery_type, reference, soc, balancing_voltage, balancing_difference;
  bms.register_settings_number(0x0102, &boards, 1.0f, 0.0f);
  bms.register_settings_number(0x0103, &cells, 1.0f, 0.0f);
  bms.register_settings_number(0x0106, &temps, 1.0f, 0.0f);
  bms.register_settings_number(0x0113, &battery_type, 1.0f, 0.0f);
  bms.register_settings_number(0x0114, &reference, 1.0f, 0.0f);
  bms.register_settings_number(0x0116, &soc, 10.0f, 0.0f);
  bms.register_settings_number(0x011A, &balancing_voltage, 1.0f, 0.0f);
  bms.register_settings_number(0x011B, &balancing_difference, 1.0f, 0.0f);

  bms.decode_p81_settings_data_(P81_SETTINGS_FRAME);

  EXPECT_FLOAT_EQ(boards.state, 1.0f);
  EXPECT_FLOAT_EQ(cells.state, 16.0f);
  EXPECT_FLOAT_EQ(temps.state, 4.0f);
  EXPECT_FLOAT_EQ(battery_type.state, 0.0f);
  EXPECT_FLOAT_EQ(reference.state, 3200.0f);
  EXPECT_NEAR(soc.state, 83.4f, 0.01f);
  EXPECT_FLOAT_EQ(balancing_voltage.state, 3400.0f);
  EXPECT_FLOAT_EQ(balancing_difference.state, 20.0f);
}

TEST(DalyBmsBleEssDlBmsSettingsTest, AlarmThresholdsAndSleepTimeOfFrame1) {
  TestableDalyBmsBle bms;
  TestNumber sleep, cell_ov_warning, cell_ov_alarm, total_uv_warning, charging_oc_warning, charging_ot_warning;
  bms.register_settings_number(0x0115, &sleep, 1.0f, 0.0f);
  bms.register_settings_number(0x0130, &cell_ov_warning, 1.0f, 0.0f);
  bms.register_settings_number(0x0131, &cell_ov_alarm, 1.0f, 0.0f);
  bms.register_settings_number(0x013C, &total_uv_warning, 10.0f, 0.0f);
  bms.register_settings_number(0x0140, &charging_oc_warning, 10.0f, 30000.0f);
  bms.register_settings_number(0x014A, &charging_ot_warning, 1.0f, 40.0f);

  bms.decode_p81_settings_data_(P81_SETTINGS_FRAME);

  EXPECT_FLOAT_EQ(sleep.state, 65535.0f);
  EXPECT_FLOAT_EQ(cell_ov_warning.state, 3450.0f);
  EXPECT_FLOAT_EQ(cell_ov_alarm.state, 3550.0f);
  EXPECT_NEAR(total_uv_warning.state, 45.6f, 0.01f);
  EXPECT_NEAR(charging_oc_warning.state, -160.0f, 0.01f);
  EXPECT_FLOAT_EQ(charging_ot_warning.state, 50.0f);
}

TEST(DalyBmsBleEssDlBmsSettingsTest, AlarmThresholdsOfFrame2) {
  TestableDalyBmsBle bms;
  TestNumber discharging_ot_warning, discharging_ut_warning, cell_diff_alarm, temp_diff_warning, frame1_number;
  bms.register_settings_number(0x0152, &discharging_ot_warning, 1.0f, 40.0f);
  bms.register_settings_number(0x0156, &discharging_ut_warning, 1.0f, 40.0f);
  bms.register_settings_number(0x015B, &cell_diff_alarm, 1.0f, 0.0f);
  bms.register_settings_number(0x015E, &temp_diff_warning, 1.0f, 0.0f);
  bms.register_settings_number(0x0130, &frame1_number, 1.0f, 0.0f);

  bms.decode_p81_settings2_data_(P81_SETTINGS2_FRAME);

  EXPECT_FLOAT_EQ(discharging_ot_warning.state, 50.0f);
  EXPECT_FLOAT_EQ(discharging_ut_warning.state, -15.0f);
  EXPECT_FLOAT_EQ(cell_diff_alarm.state, 500.0f);
  EXPECT_FLOAT_EQ(temp_diff_warning.state, 10.0f);
  EXPECT_FALSE(frame1_number.has_state());
}

TEST(DalyBmsBleEssDlBmsSettingsTest, WrongFrame2SizeIsRejected) {
  TestableDalyBmsBle bms;
  TestNumber cell_diff_alarm;
  bms.register_settings_number(0x015B, &cell_diff_alarm, 1.0f, 0.0f);

  bms.decode_p81_settings2_data_(P81_SETTINGS_FRAME);

  EXPECT_FALSE(cell_diff_alarm.has_state());
}

TEST(DalyBmsBleEssDlBmsSettingsTest, Frame2DispatchedViaOnData) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  TestNumber cell_diff_alarm;
  bms.register_settings_number(0x015B, &cell_diff_alarm, 1.0f, 0.0f);

  bms.queue_command_(0x03, 0x0151, 0x27);
  bms.on_daly_bms_ble_data(P81_SETTINGS2_FRAME);

  EXPECT_FLOAT_EQ(cell_diff_alarm.state, 500.0f);
}

TEST(DalyBmsBleEssDlBmsSettingsTest, UnsupportedNumberIsNotPublished) {
  TestableDalyBmsBle bms;
  TestNumber rated_capacity;
  bms.register_settings_number(DALY_REGISTER_UNSUPPORTED, &rated_capacity, 10.0f, 0.0f);

  bms.decode_p81_settings_data_(P81_SETTINGS_FRAME);

  EXPECT_FALSE(rated_capacity.has_state());
}

TEST(DalyBmsBleEssDlBmsSettingsTest, DispatchedViaOnData) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  TestSwitch charging;
  bms.set_charging_switch(&charging);

  bms.queue_command_(0x03, 0x0100, 0x51);
  bms.on_daly_bms_ble_data(P81_SETTINGS_FRAME);

  EXPECT_TRUE(charging.state);
}

TEST(DalyBmsBleEssDlBmsSettingsTest, Register0x00CFDoesNotPublishBalancer) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  TestSwitch balancer;
  bms.set_balancer_switch(&balancer);

  bms.queue_command_(0x03, 0x00CF, 1);
  bms.on_daly_bms_ble_data(P81_REGISTER_0X00CF_FRAME);

  EXPECT_FALSE(balancer.state);
}

// ── Version frame (reg 0x0178-0x01C1) ────────────────────────────────────────

TEST(DalyBmsBleEssDlBmsVersionTest, NullSensorsDoNotCrash) {
  TestableDalyBmsBle bms;
  bms.decode_p81_version_data_(P81_VERSION_FRAME);
}

TEST(DalyBmsBleEssDlBmsVersionTest, WrongFrameSizeIsRejected) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor sw_version;
  bms.set_software_version_text_sensor(&sw_version);

  bms.decode_p81_version_data_(P81_REGISTER_0X00CF_FRAME);

  EXPECT_EQ(sw_version.state, "");
}

TEST(DalyBmsBleEssDlBmsVersionTest, SoftwareVersion) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor sw_version;
  bms.set_software_version_text_sensor(&sw_version);

  bms.decode_p81_version_data_(P81_VERSION_FRAME);

  EXPECT_EQ(sw_version.state, "41_260321_0323");
}

TEST(DalyBmsBleEssDlBmsVersionTest, HardwareVersion) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor hw_version;
  bms.set_hardware_version_text_sensor(&hw_version);

  bms.decode_p81_version_data_(P81_VERSION_FRAME);

  EXPECT_EQ(hw_version.state, "ESS-DL-BMS");
}

TEST(DalyBmsBleEssDlBmsVersionTest, PlatformVersion) {
  TestableDalyBmsBle bms;
  text_sensor::TextSensor platform_version;
  bms.set_platform_version_text_sensor(&platform_version);

  bms.decode_p81_version_data_(P81_VERSION_FRAME);

  EXPECT_EQ(platform_version.state, "ESS41_0323");
}

TEST(DalyBmsBleEssDlBmsVersionTest, DispatchedViaOnData) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  text_sensor::TextSensor sw_version;
  bms.set_software_version_text_sensor(&sw_version);

  bms.queue_command_(0x03, 0x0178, 74);  // reg 0x0178-0x01C1
  bms.on_daly_bms_ble_data(P81_VERSION_FRAME);

  EXPECT_EQ(sw_version.state, "41_260321_0323");
}

// ── Request frames (TX) ──────────────────────────────────────────────────────
// CRCs verified against docs/pdus/ess-dl-bms-41_260321_0323.txt

TEST(DalyBmsBleEssDlBmsRequestFrameTest, DlCells) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  // 81 03 00 00 00 40 5B FA
  EXPECT_EQ(bms.build_frame_(0x03, 0x0000, 0x0040),
            (std::array<uint8_t, 8>{0x81, 0x03, 0x00, 0x00, 0x00, 0x40, 0x5B, 0xFA}));
}

TEST(DalyBmsBleEssDlBmsRequestFrameTest, DlStatus) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  // 81 03 00 41 00 3E 8B CE
  EXPECT_EQ(bms.build_frame_(0x03, 0x0041, 0x003E),
            (std::array<uint8_t, 8>{0x81, 0x03, 0x00, 0x41, 0x00, 0x3E, 0x8B, 0xCE}));
}

TEST(DalyBmsBleEssDlBmsRequestFrameTest, DlVersion) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  // 81 03 01 78 00 4A 5A 18
  EXPECT_EQ(bms.build_frame_(0x03, 0x0178, 0x004A),
            (std::array<uint8_t, 8>{0x81, 0x03, 0x01, 0x78, 0x00, 0x4A, 0x5A, 0x18}));
}

TEST(DalyBmsBleEssDlBmsRequestFrameTest, DlSettings1) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  // 81 03 01 00 00 51 9A 0A
  EXPECT_EQ(bms.build_frame_(0x03, 0x0100, 0x0051),
            (std::array<uint8_t, 8>{0x81, 0x03, 0x01, 0x00, 0x00, 0x51, 0x9A, 0x0A}));
}

TEST(DalyBmsBleEssDlBmsRequestFrameTest, DlBalancerSwitch) {
  TestableDalyBmsBle bms;
  bms.set_protocol_version(0x81);
  // 81 03 00 CF 00 01 AB F5
  EXPECT_EQ(bms.build_frame_(0x03, 0x00CF, 0x0001),
            (std::array<uint8_t, 8>{0x81, 0x03, 0x00, 0xCF, 0x00, 0x01, 0xAB, 0xF5}));
}

}  // namespace esphome::daly_bms_ble::testing
