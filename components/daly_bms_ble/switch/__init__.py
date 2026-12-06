import esphome.codegen as cg
from esphome.components import switch
import esphome.config_validation as cv

from .. import (
    CONF_DALY_BMS_BLE_ID,
    DALY_BMS_BLE_COMPONENT_SCHEMA,
    daly_bms_ble_ns,
    get_hub_protocol_version,
    protocols_with_register,
    select_register,
    validate_protocol_support,
)
from ..const import CONF_CHARGING, CONF_DISCHARGING, ICON_CHARGING, ICON_DISCHARGING

DEPENDENCIES = ["daly_bms_ble"]

CODEOWNERS = ["@syssi"]

CONF_BALANCER = "balancer"

ICON_BALANCER = "mdi:seesaw"

# key: (D2 register, p81 register); None if the protocol doesn't provide it
SWITCHES = {
    CONF_BALANCER: (0x00CF, 0x0119),
    CONF_CHARGING: (0x00A5, 0x0121),
    CONF_DISCHARGING: (0x00A6, 0x0122),
}

DalySwitch = daly_bms_ble_ns.class_("DalySwitch", switch.Switch)

CONFIG_SCHEMA = DALY_BMS_BLE_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(CONF_BALANCER): switch.switch_schema(
            DalySwitch, icon=ICON_BALANCER
        ),
        cv.Optional(CONF_CHARGING): switch.switch_schema(
            DalySwitch, icon=ICON_CHARGING
        ),
        cv.Optional(CONF_DISCHARGING): switch.switch_schema(
            DalySwitch, icon=ICON_DISCHARGING
        ),
    }
)

FINAL_VALIDATE_SCHEMA = validate_protocol_support(
    {key: protocols_with_register(registers) for key, registers in SWITCHES.items()}
)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_DALY_BMS_BLE_ID])
    protocol_version = get_hub_protocol_version(config[CONF_DALY_BMS_BLE_ID])
    for key, registers in SWITCHES.items():
        if key in config:
            conf = config[key]
            var = await switch.new_switch(conf)
            cg.add(getattr(hub, f"set_{key}_switch")(var))
            cg.add(var.set_parent(hub))
            cg.add(
                var.set_holding_register(select_register(protocol_version, registers))
            )
