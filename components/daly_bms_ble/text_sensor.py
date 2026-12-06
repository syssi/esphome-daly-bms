import esphome.codegen as cg
from esphome.components import text_sensor
import esphome.config_validation as cv
from esphome.const import CONF_PLATFORM_VERSION, ENTITY_CATEGORY_DIAGNOSTIC

from . import (
    CONF_DALY_BMS_BLE_ID,
    DALY_BMS_BLE_COMPONENT_SCHEMA,
    PROTOCOL_VERSION_P81,
    validate_protocol_support,
)

try:
    from esphome.components.const import CONF_HARDWARE_VERSION
except ImportError:  # ESPHome < 2026.12.0
    CONF_HARDWARE_VERSION = "hardware_version"

DEPENDENCIES = ["daly_bms_ble"]

CODEOWNERS = ["@syssi"]

CONF_BATTERY_STATUS = "battery_status"
CONF_ERRORS = "errors"
CONF_ERRORS_BITMASK_HEX = "errors_bitmask_hex"
CONF_SOFTWARE_VERSION = "software_version"

ICON_BATTERY_STATUS = "mdi:battery-charging"
ICON_ERRORS = "mdi:alert-circle-outline"
ICON_SOFTWARE_VERSION = "mdi:tag"
ICON_HARDWARE_VERSION = "mdi:tag"
ICON_PLATFORM_VERSION = "mdi:tag"

TEXT_SENSORS = [
    CONF_BATTERY_STATUS,
    CONF_ERRORS,
    CONF_ERRORS_BITMASK_HEX,
    CONF_SOFTWARE_VERSION,
    CONF_HARDWARE_VERSION,
    CONF_PLATFORM_VERSION,
]

CONFIG_SCHEMA = DALY_BMS_BLE_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(CONF_BATTERY_STATUS): text_sensor.text_sensor_schema(
            icon=ICON_BATTERY_STATUS,
        ),
        cv.Optional(CONF_ERRORS): text_sensor.text_sensor_schema(
            icon=ICON_ERRORS,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        cv.Optional(CONF_ERRORS_BITMASK_HEX): text_sensor.text_sensor_schema(
            icon=ICON_ERRORS,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        cv.Optional(CONF_SOFTWARE_VERSION): text_sensor.text_sensor_schema(
            icon=ICON_SOFTWARE_VERSION,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        cv.Optional(CONF_HARDWARE_VERSION): text_sensor.text_sensor_schema(
            icon=ICON_HARDWARE_VERSION,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        cv.Optional(CONF_PLATFORM_VERSION): text_sensor.text_sensor_schema(
            icon=ICON_PLATFORM_VERSION,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    }
)

# Text sensors that only one protocol provides. All others are provided by both.
TEXT_SENSOR_PROTOCOLS = {
    CONF_PLATFORM_VERSION: (PROTOCOL_VERSION_P81,),
}

FINAL_VALIDATE_SCHEMA = validate_protocol_support(TEXT_SENSOR_PROTOCOLS)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_DALY_BMS_BLE_ID])
    for key in TEXT_SENSORS:
        if key in config:
            conf = config[key]
            sens = await text_sensor.new_text_sensor(conf)
            cg.add(getattr(hub, f"set_{key}_text_sensor")(sens))
