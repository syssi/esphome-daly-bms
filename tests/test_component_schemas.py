"""Schema structure tests for daly_bms_ble ESPHome component modules."""

import logging
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).parent.parent))

import components.daly_bms_ble as hub  # noqa: E402
from components.daly_bms_ble import (  # noqa: E402
    binary_sensor,
    button,
    number,
    sensor,
    switch,
    text_sensor,
)


class TestHubConstants:
    def test_conf_ids_defined(self):
        assert hub.CONF_DALY_BMS_BLE_ID == "daly_bms_ble_id"
        assert hub.CONF_STATUS_REGISTERS == "status_registers"


class TestSensorLists:
    def test_cells_count(self):
        assert len(sensor.CELLS) == 48

    def test_cells_naming(self):
        assert sensor.CELLS[0] == "cell_voltage_1"
        assert sensor.CELLS[47] == "cell_voltage_48"
        for i, key in enumerate(sensor.CELLS, 1):
            assert key == f"cell_voltage_{i}"

    def test_temperatures_count(self):
        assert len(sensor.TEMPERATURES) == 8

    def test_temperatures_naming(self):
        assert sensor.TEMPERATURES[0] == "temperature_1"
        assert sensor.TEMPERATURES[7] == "temperature_8"
        for i, key in enumerate(sensor.TEMPERATURES, 1):
            assert key == f"temperature_{i}"

    def test_sensors_list_completeness(self):
        assert "total_voltage" in sensor.SENSOR_DEFS
        assert "state_of_charge" in sensor.SENSOR_DEFS
        assert "error_bitmask" in sensor.SENSOR_DEFS
        for key in (
            "remaining_range",
            "temperature_difference",
            "rsoc",
            "wakeup_source",
        ):
            assert key in sensor.SENSOR_DEFS
        assert len(sensor.SENSOR_DEFS) == 29

    def test_no_cell_keys_in_sensors_list(self):
        for key in sensor.SENSOR_DEFS:
            assert key not in sensor.CELLS
            assert key not in sensor.TEMPERATURES


class TestBinarySensorConstants:
    def test_binary_sensor_defs_dict(self):
        assert binary_sensor.CONF_ONLINE_STATUS in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_BALANCING in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_CHARGING in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_DISCHARGING in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_PRECHARGING in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_HEATING in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_FAN in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_CHARGER_DETECTED in binary_sensor.BINARY_SENSOR_DEFS
        assert binary_sensor.CONF_LOAD_DETECTED in binary_sensor.BINARY_SENSOR_DEFS
        assert len(binary_sensor.BINARY_SENSOR_DEFS) == 9


class TestSwitchConstants:
    def test_switch_registers(self):
        assert switch.SWITCHES[switch.CONF_BALANCER] == (0x00CF, 0x0119)
        assert switch.SWITCHES[switch.CONF_CHARGING] == (0x00A5, 0x0121)
        assert switch.SWITCHES[switch.CONF_DISCHARGING] == (0x00A6, 0x0122)

    def test_switches_dict(self):
        assert switch.CONF_CHARGING in switch.SWITCHES
        assert switch.CONF_DISCHARGING in switch.SWITCHES
        assert switch.CONF_BALANCER in switch.SWITCHES
        assert len(switch.SWITCHES) == 3


class TestButtonConstants:
    def test_buttons_dict_has_all_entries(self):
        from esphome.const import CONF_FACTORY_RESET, CONF_RESTART

        assert button.CONF_RETRIEVE_SETTINGS in button.BUTTONS
        assert button.CONF_RETRIEVE_VERSION in button.BUTTONS
        assert CONF_RESTART in button.BUTTONS
        assert button.CONF_SHUTDOWN in button.BUTTONS
        assert button.CONF_RESET_CURRENT in button.BUTTONS
        assert CONF_FACTORY_RESET in button.BUTTONS

    def test_button_first_addresses_are_unique_per_protocol(self):
        for index in (1, 2):
            addresses = [
                entry[index][0][0]
                for entry in button.BUTTONS.values()
                if entry[index] is not None
            ]
            assert len(addresses) == len(set(addresses))

    def test_factory_reset_is_d2_only(self):
        from esphome.const import CONF_FACTORY_RESET

        _, d2_commands, p81_commands = button.BUTTONS[CONF_FACTORY_RESET]
        assert d2_commands == ((0x00F3, 0x0001),)
        assert p81_commands is None

    def test_reset_current_calibrates_zero_on_p81(self):
        _, d2_commands, p81_commands = button.BUTTONS[button.CONF_RESET_CURRENT]
        assert d2_commands == ((0x00F2, 0x0001),)
        assert p81_commands == ((0x00F2, 0x0001), (0x00F3, 30000))


class TestNumberConstants:
    def test_numbers_count(self):
        assert len(number.NUMBERS) == 39

    def test_number_addresses_are_unique_per_protocol(self):
        for index in (0, 1):
            addresses = [
                entry[index]
                for entry in number.NUMBERS.values()
                if entry[index] is not None
            ]
            assert len(addresses) == len(set(addresses))

    def test_number_tuple_structure(self):
        for (
            d2_address,
            p81_address,
            factor,
            _offset,
            min_val,
            max_val,
            step,
        ) in number.NUMBERS.values():
            assert isinstance(d2_address, int)
            # p81 settings frames: 0x0100-0x0150 and 0x0151-0x0177
            assert p81_address is None or 0x0100 <= p81_address <= 0x0177
            assert factor > 0
            for max_of_protocol in (
                max_val if isinstance(max_val, tuple) else (max_val,)
            ):
                assert min_val < max_of_protocol
            assert step > 0

    def test_battery_type_allows_sodium_ion_on_p81_only(self):
        max_val = number.NUMBERS[number.CONF_BATTERY_TYPE][5]
        assert hub.select_for_protocol(hub.PROTOCOL_VERSION_D2, max_val) == 2
        assert hub.select_for_protocol(hub.PROTOCOL_VERSION_P81, max_val) == 3

    def test_p81_alarm_threshold_addresses(self):
        assert number.NUMBERS[number.CONF_CELL_OVERVOLTAGE_WARNING][:2] == (
            0x008B,
            0x0130,
        )
        assert number.NUMBERS[number.CONF_TEMPERATURE_DIFFERENCE_ALARM][:2] == (
            0x00A2,
            0x015F,
        )
        assert number.NUMBERS[number.CONF_SLEEP_WAIT_TIME][:2] == (0x008A, 0x0115)

    def test_rated_capacity_address(self):
        assert number.NUMBERS[number.CONF_RATED_CAPACITY][:2] == (0x0080, None)

    def test_mosfet_overtemperature_alarm_address(self):
        assert number.NUMBERS[number.CONF_MOSFET_OVERTEMPERATURE_ALARM][0] == 0x00A8

    def test_state_of_charge_setting_address(self):
        assert number.NUMBERS[number.CONF_STATE_OF_CHARGE_SETTING][:2] == (
            0x00A7,
            0x0116,
        )

    def test_all_number_keys_present(self):
        expected = {
            number.CONF_RATED_CAPACITY,
            number.CONF_CELL_VOLTAGE_REFERENCE,
            number.CONF_ACQUISITION_BOARD_COUNT,
            number.CONF_BOARD_1_CELL_COUNT,
            number.CONF_BOARD_2_CELL_COUNT,
            number.CONF_BOARD_3_CELL_COUNT,
            number.CONF_BOARD_1_TEMPERATURE_SENSOR_COUNT,
            number.CONF_BOARD_2_TEMPERATURE_SENSOR_COUNT,
            number.CONF_BOARD_3_TEMPERATURE_SENSOR_COUNT,
            number.CONF_BATTERY_TYPE,
            number.CONF_SLEEP_WAIT_TIME,
            number.CONF_CELL_OVERVOLTAGE_WARNING,
            number.CONF_CELL_OVERVOLTAGE_ALARM,
            number.CONF_CELL_UNDERVOLTAGE_WARNING,
            number.CONF_CELL_UNDERVOLTAGE_ALARM,
            number.CONF_TOTAL_OVERVOLTAGE_WARNING,
            number.CONF_TOTAL_OVERVOLTAGE_ALARM,
            number.CONF_TOTAL_UNDERVOLTAGE_WARNING,
            number.CONF_TOTAL_UNDERVOLTAGE_ALARM,
            number.CONF_CHARGING_OVERCURRENT_WARNING,
            number.CONF_CHARGING_OVERCURRENT_ALARM,
            number.CONF_DISCHARGING_OVERCURRENT_WARNING,
            number.CONF_DISCHARGING_OVERCURRENT_ALARM,
            number.CONF_CHARGING_OVERTEMPERATURE_WARNING,
            number.CONF_CHARGING_OVERTEMPERATURE_ALARM,
            number.CONF_CHARGING_UNDERTEMPERATURE_WARNING,
            number.CONF_CHARGING_UNDERTEMPERATURE_ALARM,
            number.CONF_DISCHARGING_OVERTEMPERATURE_WARNING,
            number.CONF_DISCHARGING_OVERTEMPERATURE_ALARM,
            number.CONF_DISCHARGING_UNDERTEMPERATURE_WARNING,
            number.CONF_DISCHARGING_UNDERTEMPERATURE_ALARM,
            number.CONF_CELL_VOLTAGE_DIFFERENCE_WARNING,
            number.CONF_CELL_VOLTAGE_DIFFERENCE_ALARM,
            number.CONF_TEMPERATURE_DIFFERENCE_WARNING,
            number.CONF_TEMPERATURE_DIFFERENCE_ALARM,
            number.CONF_BALANCING_ACTIVATION_VOLTAGE,
            number.CONF_BALANCING_ACTIVATION_VOLTAGE_DIFFERENCE,
            number.CONF_STATE_OF_CHARGE_SETTING,
            number.CONF_MOSFET_OVERTEMPERATURE_ALARM,
        }
        assert set(number.NUMBERS.keys()) == expected


class TestTextSensorConstants:
    def test_text_sensors_list(self):
        assert text_sensor.CONF_BATTERY_STATUS in text_sensor.TEXT_SENSORS
        assert text_sensor.CONF_ERRORS in text_sensor.TEXT_SENSORS
        assert text_sensor.CONF_ERRORS_BITMASK_HEX in text_sensor.TEXT_SENSORS
        assert text_sensor.CONF_SOFTWARE_VERSION in text_sensor.TEXT_SENSORS
        assert text_sensor.CONF_HARDWARE_VERSION in text_sensor.TEXT_SENSORS
        assert text_sensor.CONF_PLATFORM_VERSION in text_sensor.TEXT_SENSORS


def _final_validate(validator, protocol_version, entity_config):
    """Run a FINAL_VALIDATE_SCHEMA against a hub with the given protocol_version."""
    from esphome.config import Config
    from esphome.core import ID
    import esphome.final_validate as fv

    full_config = Config()
    full_config[hub.DOMAIN] = [
        {"id": ID("bms0"), hub.CONF_PROTOCOL_VERSION: protocol_version}
    ]
    full_config.declare_ids.append(
        (ID("bms0", is_declaration=True), [hub.DOMAIN, 0, "id"])
    )
    token = fv.full_config.set(full_config)
    try:
        return validator({hub.CONF_DALY_BMS_BLE_ID: ID("bms0"), **entity_config})
    finally:
        fv.full_config.reset(token)


class TestProtocolValidation:
    D2 = hub.PROTOCOL_VERSION_D2
    P81 = hub.PROTOCOL_VERSION_P81

    def _assert_rejected(self, validator, protocol_version, key):
        import esphome.config_validation as cv
        import pytest

        with pytest.raises(cv.Invalid, match=f"'{key}' is not supported"):
            _final_validate(validator, protocol_version, {key: {}})

    def _assert_accepted(self, validator, protocol_version, key):
        _final_validate(validator, protocol_version, {key: {}})

    def test_error_bitmask_is_deprecated(self, caplog):
        with caplog.at_level(logging.WARNING):
            sensor._warn_deprecated_error_bitmask({"error_bitmask": {}})
        assert caplog.text.count("[daly_bms_ble] 'error_bitmask' is deprecated") == 1
        assert "'errors_bitmask_hex' text sensor" in caplog.text
        assert "Will be removed in 2027.6.0" in caplog.text

    def test_other_sensors_are_not_deprecated(self, caplog):
        with caplog.at_level(logging.WARNING):
            sensor._warn_deprecated_error_bitmask({"total_voltage": {}})
        assert caplog.text == ""

    def test_p81_rejects_d2_only_entities(self):
        from esphome.const import CONF_FACTORY_RESET

        self._assert_rejected(
            button.FINAL_VALIDATE_SCHEMA, self.P81, CONF_FACTORY_RESET
        )
        self._assert_rejected(
            number.FINAL_VALIDATE_SCHEMA, self.P81, number.CONF_RATED_CAPACITY
        )
        self._assert_rejected(sensor.FINAL_VALIDATE_SCHEMA, self.P81, "error_bitmask")

    def test_d2_rejects_p81_only_entities(self):
        self._assert_rejected(sensor.FINAL_VALIDATE_SCHEMA, self.D2, "energy")
        self._assert_rejected(sensor.FINAL_VALIDATE_SCHEMA, self.D2, "cell_voltage_33")
        self._assert_rejected(
            sensor.FINAL_VALIDATE_SCHEMA, self.D2, "max_battery_temperature_probe"
        )
        self._assert_rejected(
            sensor.FINAL_VALIDATE_SCHEMA, self.D2, "min_battery_temperature_probe"
        )
        self._assert_rejected(
            binary_sensor.FINAL_VALIDATE_SCHEMA,
            self.D2,
            binary_sensor.CONF_PRECHARGING,
        )
        for key in (
            "remaining_range",
            "temperature_difference",
            "rsoc",
            "wakeup_source",
        ):
            self._assert_rejected(sensor.FINAL_VALIDATE_SCHEMA, self.D2, key)
            self._assert_accepted(sensor.FINAL_VALIDATE_SCHEMA, self.P81, key)
        for key in (
            binary_sensor.CONF_HEATING,
            binary_sensor.CONF_FAN,
            binary_sensor.CONF_CHARGER_DETECTED,
            binary_sensor.CONF_LOAD_DETECTED,
        ):
            self._assert_rejected(binary_sensor.FINAL_VALIDATE_SCHEMA, self.D2, key)
            self._assert_accepted(binary_sensor.FINAL_VALIDATE_SCHEMA, self.P81, key)
        self._assert_rejected(
            text_sensor.FINAL_VALIDATE_SCHEMA,
            self.D2,
            text_sensor.CONF_PLATFORM_VERSION,
        )

    def test_entities_of_both_protocols_are_accepted(self):
        from esphome.const import CONF_RESTART

        for protocol_version in (self.D2, self.P81):
            for key in ("max_battery_temperature", "min_battery_temperature"):
                self._assert_accepted(
                    sensor.FINAL_VALIDATE_SCHEMA, protocol_version, key
                )
            for key in switch.SWITCHES:
                self._assert_accepted(
                    switch.FINAL_VALIDATE_SCHEMA, protocol_version, key
                )
            self._assert_accepted(
                button.FINAL_VALIDATE_SCHEMA, protocol_version, CONF_RESTART
            )
            self._assert_accepted(
                number.FINAL_VALIDATE_SCHEMA,
                protocol_version,
                number.CONF_STATE_OF_CHARGE_SETTING,
            )
            self._assert_accepted(
                sensor.FINAL_VALIDATE_SCHEMA, protocol_version, "cell_voltage_32"
            )
            self._assert_accepted(
                text_sensor.FINAL_VALIDATE_SCHEMA,
                protocol_version,
                text_sensor.CONF_ERRORS,
            )
            self._assert_accepted(
                text_sensor.FINAL_VALIDATE_SCHEMA,
                protocol_version,
                text_sensor.CONF_ERRORS_BITMASK_HEX,
            )

    def test_every_number_without_p81_register_is_rejected_on_p81(self):
        for key, (_, p81_register, *_) in number.NUMBERS.items():
            if p81_register is None:
                self._assert_rejected(number.FINAL_VALIDATE_SCHEMA, self.P81, key)
            else:
                self._assert_accepted(number.FINAL_VALIDATE_SCHEMA, self.P81, key)


class TestRegisterSelection:
    def test_select_register(self):
        registers = switch.SWITCHES[switch.CONF_CHARGING]
        assert hub.select_register(hub.PROTOCOL_VERSION_D2, registers) == 0x00A5
        assert hub.select_register(hub.PROTOCOL_VERSION_P81, registers) == 0x0121

    def test_select_register_unsupported(self):
        registers = number.NUMBERS[number.CONF_RATED_CAPACITY][:2]
        assert hub.select_register(hub.PROTOCOL_VERSION_D2, registers) == 0x0080
        assert (
            hub.select_register(hub.PROTOCOL_VERSION_P81, registers)
            == hub.REGISTER_UNSUPPORTED
        )

    def test_select_button_commands(self):
        _, d2_commands, p81_commands = button.BUTTONS[button.CONF_RESET_CURRENT]
        commands = (d2_commands, p81_commands)
        assert hub.select_for_protocol(hub.PROTOCOL_VERSION_D2, commands) == (
            (0x00F2, 0x0001),
        )
        assert hub.select_for_protocol(hub.PROTOCOL_VERSION_P81, commands) == (
            (0x00F2, 0x0001),
            (0x00F3, 30000),
        )

    def test_get_hub_protocol_version(self, monkeypatch):
        from esphome.core import CORE, ID

        monkeypatch.setattr(
            CORE,
            "config",
            {
                hub.DOMAIN: [
                    {"id": ID("bms0"), hub.CONF_PROTOCOL_VERSION: 0xD2},
                    {"id": ID("bms1"), hub.CONF_PROTOCOL_VERSION: 0x81},
                ]
            },
        )
        assert hub.get_hub_protocol_version(ID("bms0")) == hub.PROTOCOL_VERSION_D2
        assert hub.get_hub_protocol_version(ID("bms1")) == hub.PROTOCOL_VERSION_P81
