import esphome.codegen as cg
from esphome.components import binary_sensor
import esphome.config_validation as cv
from esphome.const import DEVICE_CLASS_CONNECTIVITY, ENTITY_CATEGORY_DIAGNOSTIC

from . import (
    CONF_DALY_BMS_BLE_ID,
    DALY_BMS_BLE_COMPONENT_SCHEMA,
    PROTOCOL_VERSION_P81,
    validate_protocol_support,
)
from .const import (
    CONF_CHARGING,
    CONF_DISCHARGING,
    CONF_PRECHARGING,
    ICON_CHARGING,
    ICON_DISCHARGING,
    ICON_PRECHARGING,
)

DEPENDENCIES = ["daly_bms_ble"]

CODEOWNERS = ["@syssi"]

CONF_BALANCING = "balancing"
CONF_ONLINE_STATUS = "online_status"
CONF_HEATING = "heating"
CONF_FAN = "fan"
CONF_CHARGER_DETECTED = "charger_detected"
CONF_LOAD_DETECTED = "load_detected"

ICON_BALANCING = "mdi:battery-heart-variant"
ICON_HEATING = "mdi:radiator"
ICON_FAN = "mdi:fan"
ICON_CHARGER_DETECTED = "mdi:power-plug-battery"
ICON_LOAD_DETECTED = "mdi:power-plug"

# key: binary_sensor_schema kwargs
BINARY_SENSOR_DEFS = {
    CONF_ONLINE_STATUS: {
        "device_class": DEVICE_CLASS_CONNECTIVITY,
        "entity_category": ENTITY_CATEGORY_DIAGNOSTIC,
    },
    CONF_BALANCING: {
        "icon": ICON_BALANCING,
    },
    CONF_CHARGING: {
        "icon": ICON_CHARGING,
    },
    CONF_DISCHARGING: {
        "icon": ICON_DISCHARGING,
    },
    CONF_PRECHARGING: {
        "icon": ICON_PRECHARGING,
    },
    CONF_HEATING: {
        "icon": ICON_HEATING,
    },
    CONF_FAN: {
        "icon": ICON_FAN,
    },
    CONF_CHARGER_DETECTED: {
        "icon": ICON_CHARGER_DETECTED,
    },
    CONF_LOAD_DETECTED: {
        "icon": ICON_LOAD_DETECTED,
    },
}

CONFIG_SCHEMA = DALY_BMS_BLE_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(key): binary_sensor.binary_sensor_schema(**kwargs)
        for key, kwargs in BINARY_SENSOR_DEFS.items()
    }
)

# Binary sensors that only one protocol provides. All others are provided by both.
BINARY_SENSOR_PROTOCOLS = {
    CONF_PRECHARGING: (PROTOCOL_VERSION_P81,),
    CONF_HEATING: (PROTOCOL_VERSION_P81,),
    CONF_FAN: (PROTOCOL_VERSION_P81,),
    CONF_CHARGER_DETECTED: (PROTOCOL_VERSION_P81,),
    CONF_LOAD_DETECTED: (PROTOCOL_VERSION_P81,),
}

FINAL_VALIDATE_SCHEMA = validate_protocol_support(BINARY_SENSOR_PROTOCOLS)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_DALY_BMS_BLE_ID])
    for key in BINARY_SENSOR_DEFS:
        if key in config:
            conf = config[key]
            sens = await binary_sensor.new_binary_sensor(conf)
            cg.add(getattr(hub, f"set_{key}_binary_sensor")(sens))
