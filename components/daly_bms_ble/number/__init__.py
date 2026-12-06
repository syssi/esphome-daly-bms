import esphome.codegen as cg
from esphome.components import number
import esphome.config_validation as cv
from esphome.const import (
    ENTITY_CATEGORY_CONFIG,
    UNIT_AMPERE,
    UNIT_CELSIUS,
    UNIT_EMPTY,
    UNIT_PERCENT,
    UNIT_SECOND,
    UNIT_VOLT,
)

from .. import (
    CONF_DALY_BMS_BLE_ID,
    DALY_BMS_BLE_COMPONENT_SCHEMA,
    daly_bms_ble_ns,
    get_hub_protocol_version,
    protocols_with_register,
    select_for_protocol,
    select_register,
    validate_protocol_support,
)

DEPENDENCIES = ["daly_bms_ble"]

CODEOWNERS = ["@syssi"]

CONF_ACQUISITION_BOARD_COUNT = "acquisition_board_count"
CONF_BALANCING_ACTIVATION_VOLTAGE = "balancing_activation_voltage"
CONF_BALANCING_ACTIVATION_VOLTAGE_DIFFERENCE = "balancing_activation_voltage_difference"
CONF_BATTERY_TYPE = "battery_type"
CONF_BOARD_1_CELL_COUNT = "board_1_cell_count"
CONF_BOARD_1_TEMPERATURE_SENSOR_COUNT = "board_1_temperature_sensor_count"
CONF_BOARD_2_CELL_COUNT = "board_2_cell_count"
CONF_BOARD_2_TEMPERATURE_SENSOR_COUNT = "board_2_temperature_sensor_count"
CONF_BOARD_3_CELL_COUNT = "board_3_cell_count"
CONF_BOARD_3_TEMPERATURE_SENSOR_COUNT = "board_3_temperature_sensor_count"
CONF_CELL_OVERVOLTAGE_ALARM = "cell_overvoltage_alarm"
CONF_CELL_OVERVOLTAGE_WARNING = "cell_overvoltage_warning"
CONF_CELL_UNDERVOLTAGE_ALARM = "cell_undervoltage_alarm"
CONF_CELL_UNDERVOLTAGE_WARNING = "cell_undervoltage_warning"
CONF_CELL_VOLTAGE_DIFFERENCE_ALARM = "cell_voltage_difference_alarm"
CONF_CELL_VOLTAGE_DIFFERENCE_WARNING = "cell_voltage_difference_warning"
CONF_CELL_VOLTAGE_REFERENCE = "cell_voltage_reference"
CONF_CHARGING_OVERCURRENT_ALARM = "charging_overcurrent_alarm"
CONF_CHARGING_OVERCURRENT_WARNING = "charging_overcurrent_warning"
CONF_CHARGING_OVERTEMPERATURE_ALARM = "charging_overtemperature_alarm"
CONF_CHARGING_OVERTEMPERATURE_WARNING = "charging_overtemperature_warning"
CONF_CHARGING_UNDERTEMPERATURE_ALARM = "charging_undertemperature_alarm"
CONF_CHARGING_UNDERTEMPERATURE_WARNING = "charging_undertemperature_warning"
CONF_DISCHARGING_OVERCURRENT_ALARM = "discharging_overcurrent_alarm"
CONF_DISCHARGING_OVERCURRENT_WARNING = "discharging_overcurrent_warning"
CONF_DISCHARGING_OVERTEMPERATURE_ALARM = "discharging_overtemperature_alarm"
CONF_DISCHARGING_OVERTEMPERATURE_WARNING = "discharging_overtemperature_warning"
CONF_DISCHARGING_UNDERTEMPERATURE_ALARM = "discharging_undertemperature_alarm"
CONF_DISCHARGING_UNDERTEMPERATURE_WARNING = "discharging_undertemperature_warning"
CONF_MOSFET_OVERTEMPERATURE_ALARM = "mosfet_overtemperature_alarm"
CONF_RATED_CAPACITY = "rated_capacity"
CONF_SLEEP_WAIT_TIME = "sleep_wait_time"
CONF_STATE_OF_CHARGE_SETTING = "state_of_charge_setting"
CONF_TEMPERATURE_DIFFERENCE_ALARM = "temperature_difference_alarm"
CONF_TEMPERATURE_DIFFERENCE_WARNING = "temperature_difference_warning"
CONF_TOTAL_OVERVOLTAGE_ALARM = "total_overvoltage_alarm"
CONF_TOTAL_OVERVOLTAGE_WARNING = "total_overvoltage_warning"
CONF_TOTAL_UNDERVOLTAGE_ALARM = "total_undervoltage_alarm"
CONF_TOTAL_UNDERVOLTAGE_WARNING = "total_undervoltage_warning"

DalyNumber = daly_bms_ble_ns.class_("DalyNumber", number.Number, cg.Component)

# key: (address, factor, offset, min_value, max_value, step)
# key: (D2 register, p81 register, factor, offset, min, max, step)
#
# max is either one value for both protocols or a (D2, p81) pair.
#
# The p81 register is None if p81 devices have no register with the same encoding:
# rated capacity is a 32 bit value in 0.001 Ah at 0x0109-0x010A, and p81 has three
# MOS over-temperature levels (0x0166-, 0x01E4-) instead of the single D2 register.
# The p81 alarm thresholds are the level 1 (warning) and level 2 (alarm) values;
# the recovery values, delays and level 3 (0x01C3-) have no D2 counterpart.
NUMBERS = {
    CONF_RATED_CAPACITY: (0x0080, None, 10.0, 0, 0.0, 6553.5, 0.1),
    CONF_CELL_VOLTAGE_REFERENCE: (0x0081, 0x0114, 1.0, 0, 0, 65535, 1),
    CONF_ACQUISITION_BOARD_COUNT: (0x0082, 0x0102, 1.0, 0, 0, 65535, 1),
    CONF_BOARD_1_CELL_COUNT: (0x0083, 0x0103, 1.0, 0, 0, 65535, 1),
    CONF_BOARD_2_CELL_COUNT: (0x0084, 0x0104, 1.0, 0, 0, 65535, 1),
    CONF_BOARD_3_CELL_COUNT: (0x0085, 0x0105, 1.0, 0, 0, 65535, 1),
    CONF_BOARD_1_TEMPERATURE_SENSOR_COUNT: (0x0086, 0x0106, 1.0, 0, 0, 65535, 1),
    CONF_BOARD_2_TEMPERATURE_SENSOR_COUNT: (0x0087, 0x0107, 1.0, 0, 0, 65535, 1),
    CONF_BOARD_3_TEMPERATURE_SENSOR_COUNT: (0x0088, 0x0108, 1.0, 0, 0, 65535, 1),
    # 0: LiFePO4, 1: NMC, 2: LTO; p81 adds 3: sodium-ion
    CONF_BATTERY_TYPE: (0x0089, 0x0113, 1.0, 0, 0, (2, 3), 1),
    CONF_SLEEP_WAIT_TIME: (0x008A, 0x0115, 1.0, 0, 0, 65535, 1),
    CONF_CELL_OVERVOLTAGE_WARNING: (0x008B, 0x0130, 1.0, 0, 0, 65535, 1),
    CONF_CELL_OVERVOLTAGE_ALARM: (0x008C, 0x0131, 1.0, 0, 0, 65535, 1),
    CONF_CELL_UNDERVOLTAGE_WARNING: (0x008D, 0x0134, 1.0, 0, 0, 65535, 1),
    CONF_CELL_UNDERVOLTAGE_ALARM: (0x008E, 0x0135, 1.0, 0, 0, 65535, 1),
    CONF_TOTAL_OVERVOLTAGE_WARNING: (0x008F, 0x0138, 10.0, 0, 0, 6553.5, 0.1),
    CONF_TOTAL_OVERVOLTAGE_ALARM: (0x0090, 0x0139, 10.0, 0, 0, 6553.5, 0.1),
    CONF_TOTAL_UNDERVOLTAGE_WARNING: (0x0091, 0x013C, 10.0, 0, 0, 6553.5, 0.1),
    CONF_TOTAL_UNDERVOLTAGE_ALARM: (0x0092, 0x013D, 10.0, 0, 0, 6553.5, 0.1),
    CONF_CHARGING_OVERCURRENT_WARNING: (
        0x0093,
        0x0140,
        10.0,
        30000,
        -3000,
        3553.5,
        0.1,
    ),
    CONF_CHARGING_OVERCURRENT_ALARM: (0x0094, 0x0141, 10.0, 30000, -3000, 3553.5, 0.1),
    CONF_DISCHARGING_OVERCURRENT_WARNING: (
        0x0095,
        0x0145,
        10.0,
        30000,
        -3000,
        3553.5,
        0.1,
    ),
    CONF_DISCHARGING_OVERCURRENT_ALARM: (
        0x0096,
        0x0146,
        10.0,
        30000,
        -3000,
        3553.5,
        0.1,
    ),
    CONF_CHARGING_OVERTEMPERATURE_WARNING: (0x0097, 0x014A, 1.0, 40, -40, 100, 1),
    CONF_CHARGING_OVERTEMPERATURE_ALARM: (0x0098, 0x014B, 1.0, 40, -40, 100, 1),
    CONF_CHARGING_UNDERTEMPERATURE_WARNING: (0x0099, 0x014E, 1.0, 40, -40, 100, 1),
    CONF_CHARGING_UNDERTEMPERATURE_ALARM: (0x009A, 0x014F, 1.0, 40, -40, 100, 1),
    CONF_DISCHARGING_OVERTEMPERATURE_WARNING: (0x009B, 0x0152, 1.0, 40, -40, 100, 1),
    CONF_DISCHARGING_OVERTEMPERATURE_ALARM: (0x009C, 0x0153, 1.0, 40, -40, 100, 1),
    CONF_DISCHARGING_UNDERTEMPERATURE_WARNING: (0x009D, 0x0156, 1.0, 40, -40, 100, 1),
    CONF_DISCHARGING_UNDERTEMPERATURE_ALARM: (0x009E, 0x0157, 1.0, 40, -40, 100, 1),
    CONF_CELL_VOLTAGE_DIFFERENCE_WARNING: (0x009F, 0x015A, 1.0, 0, 0, 65535, 1),
    CONF_CELL_VOLTAGE_DIFFERENCE_ALARM: (0x00A0, 0x015B, 1.0, 0, 0, 65535, 1),
    CONF_TEMPERATURE_DIFFERENCE_WARNING: (0x00A1, 0x015E, 1.0, 0, 0, 65535, 1),
    CONF_TEMPERATURE_DIFFERENCE_ALARM: (0x00A2, 0x015F, 1.0, 0, 0, 65535, 1),
    CONF_BALANCING_ACTIVATION_VOLTAGE: (0x00A3, 0x011A, 1.0, 0, 0, 65535, 1),
    CONF_BALANCING_ACTIVATION_VOLTAGE_DIFFERENCE: (0x00A4, 0x011B, 1.0, 0, 0, 65535, 1),
    CONF_STATE_OF_CHARGE_SETTING: (0x00A7, 0x0116, 10.0, 0, 0.0, 100.0, 0.1),
    CONF_MOSFET_OVERTEMPERATURE_ALARM: (0x00A8, None, 1.0, 40, -40, 100, 1),
}


CONFIG_SCHEMA = DALY_BMS_BLE_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(CONF_RATED_CAPACITY): number.number_schema(
            DalyNumber,
            unit_of_measurement="Ah",
            icon="mdi:battery",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CELL_VOLTAGE_REFERENCE): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:flash",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_ACQUISITION_BOARD_COUNT): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_EMPTY,
            icon="mdi:circuit-board",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BOARD_1_CELL_COUNT): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_EMPTY,
            icon="mdi:battery-outline",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BOARD_2_CELL_COUNT): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_EMPTY,
            icon="mdi:battery-outline",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BOARD_3_CELL_COUNT): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_EMPTY,
            icon="mdi:battery-outline",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BOARD_1_TEMPERATURE_SENSOR_COUNT): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_EMPTY,
            icon="mdi:thermometer",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BOARD_2_TEMPERATURE_SENSOR_COUNT): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_EMPTY,
            icon="mdi:thermometer",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BOARD_3_TEMPERATURE_SENSOR_COUNT): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_EMPTY,
            icon="mdi:thermometer",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BATTERY_TYPE): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_EMPTY,
            icon="mdi:battery",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_SLEEP_WAIT_TIME): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_SECOND,
            icon="mdi:sleep",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CELL_OVERVOLTAGE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CELL_OVERVOLTAGE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:alert-circle",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CELL_UNDERVOLTAGE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CELL_UNDERVOLTAGE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:alert-circle",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_TOTAL_OVERVOLTAGE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_VOLT,
            icon="mdi:alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_TOTAL_OVERVOLTAGE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_VOLT,
            icon="mdi:alert-circle",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_TOTAL_UNDERVOLTAGE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_VOLT,
            icon="mdi:alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_TOTAL_UNDERVOLTAGE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_VOLT,
            icon="mdi:alert-circle",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CHARGING_OVERCURRENT_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_AMPERE,
            icon="mdi:alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CHARGING_OVERCURRENT_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_AMPERE,
            icon="mdi:alert-circle",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_DISCHARGING_OVERCURRENT_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_AMPERE,
            icon="mdi:alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_DISCHARGING_OVERCURRENT_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_AMPERE,
            icon="mdi:alert-circle",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CHARGING_OVERTEMPERATURE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CHARGING_OVERTEMPERATURE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CHARGING_UNDERTEMPERATURE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CHARGING_UNDERTEMPERATURE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_DISCHARGING_OVERTEMPERATURE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_DISCHARGING_OVERTEMPERATURE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_DISCHARGING_UNDERTEMPERATURE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_DISCHARGING_UNDERTEMPERATURE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CELL_VOLTAGE_DIFFERENCE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:delta",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_CELL_VOLTAGE_DIFFERENCE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:delta",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_TEMPERATURE_DIFFERENCE_WARNING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_TEMPERATURE_DIFFERENCE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BALANCING_ACTIVATION_VOLTAGE): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:scale-balance",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_BALANCING_ACTIVATION_VOLTAGE_DIFFERENCE): number.number_schema(
            DalyNumber,
            unit_of_measurement="mV",
            icon="mdi:scale-balance",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_STATE_OF_CHARGE_SETTING): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_PERCENT,
            icon="mdi:battery-sync",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_MOSFET_OVERTEMPERATURE_ALARM): number.number_schema(
            DalyNumber,
            unit_of_measurement=UNIT_CELSIUS,
            icon="mdi:thermometer-alert",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
    }
)

FINAL_VALIDATE_SCHEMA = validate_protocol_support(
    {
        key: protocols_with_register((d2_register, p81_register))
        for key, (d2_register, p81_register, *_) in NUMBERS.items()
    }
)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_DALY_BMS_BLE_ID])
    protocol_version = get_hub_protocol_version(config[CONF_DALY_BMS_BLE_ID])
    for key, (
        d2_register,
        p81_register,
        factor,
        offset,
        min_val,
        max_val,
        step,
    ) in NUMBERS.items():
        if key in config:
            conf = config[key]
            if isinstance(max_val, tuple):
                max_val = select_for_protocol(protocol_version, max_val)
            var = await number.new_number(
                conf, min_value=min_val, max_value=max_val, step=step
            )
            await cg.register_component(var, conf)
            address = select_register(protocol_version, (d2_register, p81_register))
            cg.add(hub.register_settings_number(address, var, factor, offset))
            cg.add(var.set_parent(hub))
            cg.add(var.set_holding_register(address))
            cg.add(var.set_factor(factor))
            cg.add(var.set_offset(offset))
