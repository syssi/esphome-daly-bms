import logging

import esphome.codegen as cg
from esphome.components import sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_CURRENT,
    CONF_ENERGY,
    CONF_POWER,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_CURRENT,
    DEVICE_CLASS_DISTANCE,
    DEVICE_CLASS_EMPTY,
    DEVICE_CLASS_ENERGY,
    DEVICE_CLASS_POWER,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_VOLTAGE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    ICON_EMPTY,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_AMPERE,
    UNIT_CELSIUS,
    UNIT_EMPTY,
    UNIT_KILOMETER,
    UNIT_PERCENT,
    UNIT_VOLT,
    UNIT_WATT,
    UNIT_WATT_HOURS,
)

from . import (
    CONF_DALY_BMS_BLE_ID,
    DALY_BMS_BLE_COMPONENT_SCHEMA,
    PROTOCOL_VERSION_D2,
    PROTOCOL_VERSION_P81,
    validate_protocol_support,
)
from .text_sensor import CONF_ERRORS_BITMASK_HEX

DEPENDENCIES = ["daly_bms_ble"]

CODEOWNERS = ["@syssi"]

CONF_TOTAL_VOLTAGE = "total_voltage"
CONF_CHARGING_POWER = "charging_power"
CONF_DISCHARGING_POWER = "discharging_power"

CONF_ERROR_BITMASK = "error_bitmask"
CONF_STATE_OF_CHARGE = "state_of_charge"
CONF_CHARGING_CYCLES = "charging_cycles"
CONF_MIN_CELL_VOLTAGE = "min_cell_voltage"
CONF_MAX_CELL_VOLTAGE = "max_cell_voltage"
CONF_MIN_VOLTAGE_CELL = "min_voltage_cell"
CONF_MAX_VOLTAGE_CELL = "max_voltage_cell"
CONF_DELTA_CELL_VOLTAGE = "delta_cell_voltage"
CONF_AVERAGE_CELL_VOLTAGE = "average_cell_voltage"
CONF_CELL_COUNT = "cell_count"
CONF_TEMPERATURE_SENSORS = "temperature_sensors"
CONF_CAPACITY_REMAINING = "capacity_remaining"
CONF_BALANCE_CURRENT = "balance_current"
CONF_MOSFET_TEMPERATURE = "mosfet_temperature"
CONF_BOARD_TEMPERATURE = "board_temperature"
CONF_MAX_BATTERY_TEMPERATURE = "max_battery_temperature"
CONF_REMAINING_RANGE = "remaining_range"
CONF_TEMPERATURE_DIFFERENCE = "temperature_difference"
CONF_RSOC = "rsoc"
CONF_WAKEUP_SOURCE = "wakeup_source"
CONF_MAX_BATTERY_TEMPERATURE_PROBE = "max_battery_temperature_probe"
CONF_MIN_BATTERY_TEMPERATURE = "min_battery_temperature"
CONF_MIN_BATTERY_TEMPERATURE_PROBE = "min_battery_temperature_probe"

ICON_CURRENT_DC = "mdi:current-dc"
ICON_CHARGING_CYCLES = "mdi:battery-sync"
ICON_MIN_CELL_VOLTAGE = "mdi:battery-minus-outline"
ICON_MAX_CELL_VOLTAGE = "mdi:battery-plus-outline"
ICON_MIN_VOLTAGE_CELL = "mdi:battery-minus-outline"
ICON_MAX_VOLTAGE_CELL = "mdi:battery-plus-outline"
ICON_ERROR_BITMASK = "mdi:alert-circle-outline"
ICON_CELL_COUNT = "mdi:car-battery"
ICON_CAPACITY_REMAINING = "mdi:battery-50"

UNIT_AMPERE_HOURS = "Ah"

CELLS = [f"cell_voltage_{i}" for i in range(1, 49)]
TEMPERATURES = [f"temperature_{i}" for i in range(1, 9)]

# key: sensor_schema kwargs
SENSOR_DEFS = {
    CONF_TOTAL_VOLTAGE: {
        "unit_of_measurement": UNIT_VOLT,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 2,
        "device_class": DEVICE_CLASS_VOLTAGE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_CURRENT: {
        "unit_of_measurement": UNIT_AMPERE,
        "icon": ICON_CURRENT_DC,
        "accuracy_decimals": 2,
        "device_class": DEVICE_CLASS_CURRENT,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_POWER: {
        "unit_of_measurement": UNIT_WATT,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_POWER,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_CHARGING_POWER: {
        "unit_of_measurement": UNIT_WATT,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_POWER,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_DISCHARGING_POWER: {
        "unit_of_measurement": UNIT_WATT,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_POWER,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_ERROR_BITMASK: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": ICON_ERROR_BITMASK,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "entity_category": ENTITY_CATEGORY_DIAGNOSTIC,
    },
    CONF_STATE_OF_CHARGE: {
        "unit_of_measurement": UNIT_PERCENT,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_BATTERY,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_CHARGING_CYCLES: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": ICON_CHARGING_CYCLES,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "state_class": STATE_CLASS_TOTAL_INCREASING,
    },
    CONF_MIN_CELL_VOLTAGE: {
        "unit_of_measurement": UNIT_VOLT,
        "icon": ICON_MIN_CELL_VOLTAGE,
        "accuracy_decimals": 3,
        "device_class": DEVICE_CLASS_VOLTAGE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_MAX_CELL_VOLTAGE: {
        "unit_of_measurement": UNIT_VOLT,
        "icon": ICON_MAX_CELL_VOLTAGE,
        "accuracy_decimals": 3,
        "device_class": DEVICE_CLASS_VOLTAGE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_MIN_VOLTAGE_CELL: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": ICON_MIN_VOLTAGE_CELL,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_MAX_VOLTAGE_CELL: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": ICON_MAX_VOLTAGE_CELL,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_DELTA_CELL_VOLTAGE: {
        "unit_of_measurement": UNIT_VOLT,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 3,
        "device_class": DEVICE_CLASS_VOLTAGE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_AVERAGE_CELL_VOLTAGE: {
        "unit_of_measurement": UNIT_VOLT,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 4,
        "device_class": DEVICE_CLASS_VOLTAGE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_CELL_COUNT: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": ICON_CELL_COUNT,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_TEMPERATURE_SENSORS: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_CAPACITY_REMAINING: {
        "unit_of_measurement": UNIT_AMPERE_HOURS,
        "icon": ICON_CAPACITY_REMAINING,
        "accuracy_decimals": 1,
        "device_class": DEVICE_CLASS_EMPTY,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_BALANCE_CURRENT: {
        "unit_of_measurement": UNIT_AMPERE,
        "icon": ICON_CURRENT_DC,
        "accuracy_decimals": 3,
        "device_class": DEVICE_CLASS_CURRENT,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_MOSFET_TEMPERATURE: {
        "unit_of_measurement": UNIT_CELSIUS,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_TEMPERATURE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_BOARD_TEMPERATURE: {
        "unit_of_measurement": UNIT_CELSIUS,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_TEMPERATURE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_MAX_BATTERY_TEMPERATURE: {
        "unit_of_measurement": UNIT_CELSIUS,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_TEMPERATURE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_MAX_BATTERY_TEMPERATURE_PROBE: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "entity_category": ENTITY_CATEGORY_DIAGNOSTIC,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_MIN_BATTERY_TEMPERATURE: {
        "unit_of_measurement": UNIT_CELSIUS,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_TEMPERATURE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_MIN_BATTERY_TEMPERATURE_PROBE: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "entity_category": ENTITY_CATEGORY_DIAGNOSTIC,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_ENERGY: {
        "unit_of_measurement": UNIT_WATT_HOURS,
        "icon": ICON_EMPTY,
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_ENERGY,
        "state_class": STATE_CLASS_TOTAL_INCREASING,
    },
    CONF_REMAINING_RANGE: {
        "unit_of_measurement": UNIT_KILOMETER,
        "icon": "mdi:map-marker-distance",
        "accuracy_decimals": 1,
        "device_class": DEVICE_CLASS_DISTANCE,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_TEMPERATURE_DIFFERENCE: {
        "unit_of_measurement": UNIT_CELSIUS,
        "icon": "mdi:thermometer-lines",
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    CONF_RSOC: {
        "unit_of_measurement": UNIT_PERCENT,
        "icon": "mdi:battery-50",
        "accuracy_decimals": 1,
        "device_class": DEVICE_CLASS_EMPTY,
        "state_class": STATE_CLASS_MEASUREMENT,
    },
    # Raw value: its encoding isn't confirmed (an ESS-DL-BMS reports 17)
    CONF_WAKEUP_SOURCE: {
        "unit_of_measurement": UNIT_EMPTY,
        "icon": "mdi:alarm",
        "accuracy_decimals": 0,
        "device_class": DEVICE_CLASS_EMPTY,
        "entity_category": ENTITY_CATEGORY_DIAGNOSTIC,
    },
}

_CELL_VOLTAGE_SCHEMA = sensor.sensor_schema(
    unit_of_measurement=UNIT_VOLT,
    icon=ICON_EMPTY,
    accuracy_decimals=3,
    device_class=DEVICE_CLASS_VOLTAGE,
    state_class=STATE_CLASS_MEASUREMENT,
)

_TEMPERATURE_SCHEMA = sensor.sensor_schema(
    unit_of_measurement=UNIT_CELSIUS,
    icon=ICON_EMPTY,
    accuracy_decimals=1,
    device_class=DEVICE_CLASS_TEMPERATURE,
    state_class=STATE_CLASS_MEASUREMENT,
)

_LOGGER = logging.getLogger(__name__)


def _warn_deprecated_error_bitmask(config):
    # The float of the sensor holds only 24 bits exactly, so the 64-bit bitmask loses bits.
    # Remove before 2027.6.0
    if CONF_ERROR_BITMASK in config:
        _LOGGER.warning(
            "[daly_bms_ble] '%s' is deprecated, use the '%s' text sensor. "
            "Will be removed in 2027.6.0",
            CONF_ERROR_BITMASK,
            CONF_ERRORS_BITMASK_HEX,
        )
    return config


CONFIG_SCHEMA = cv.All(
    DALY_BMS_BLE_COMPONENT_SCHEMA.extend(
        {
            **{
                cv.Optional(key): sensor.sensor_schema(**kwargs)
                for key, kwargs in SENSOR_DEFS.items()
            },
            **{cv.Optional(key): _TEMPERATURE_SCHEMA for key in TEMPERATURES},
            **{cv.Optional(key): _CELL_VOLTAGE_SCHEMA for key in CELLS},
        }
    ),
    _warn_deprecated_error_bitmask,
)

# Sensors that only one protocol provides. All others are provided by both.
# D2 status frames hold 32 cell voltages, p81 frames 48.
# The p81 alarm registers (0x00A4-0x00AD) aren't decoded yet.
SENSOR_PROTOCOLS = {
    CONF_ERROR_BITMASK: (PROTOCOL_VERSION_D2,),
    CONF_ENERGY: (PROTOCOL_VERSION_P81,),
    CONF_REMAINING_RANGE: (PROTOCOL_VERSION_P81,),
    CONF_TEMPERATURE_DIFFERENCE: (PROTOCOL_VERSION_P81,),
    CONF_RSOC: (PROTOCOL_VERSION_P81,),
    CONF_WAKEUP_SOURCE: (PROTOCOL_VERSION_P81,),
    CONF_MAX_BATTERY_TEMPERATURE_PROBE: (PROTOCOL_VERSION_P81,),
    CONF_MIN_BATTERY_TEMPERATURE_PROBE: (PROTOCOL_VERSION_P81,),
    **dict.fromkeys(CELLS[32:], (PROTOCOL_VERSION_P81,)),
}

FINAL_VALIDATE_SCHEMA = validate_protocol_support(SENSOR_PROTOCOLS)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_DALY_BMS_BLE_ID])
    for i, key in enumerate(TEMPERATURES):
        if key in config:
            conf = config[key]
            sens = await sensor.new_sensor(conf)
            cg.add(hub.set_temperature_sensor(i, sens))
    for i, key in enumerate(CELLS):
        if key in config:
            conf = config[key]
            sens = await sensor.new_sensor(conf)
            cg.add(hub.set_cell_voltage_sensor(i, sens))
    for key in SENSOR_DEFS:
        if key in config:
            conf = config[key]
            sens = await sensor.new_sensor(conf)
            cg.add(getattr(hub, f"set_{key}_sensor")(sens))
