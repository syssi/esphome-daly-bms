import esphome.codegen as cg
from esphome.components import button
import esphome.config_validation as cv
from esphome.const import (
    CONF_FACTORY_RESET,
    CONF_RESTART,
    DEVICE_CLASS_RESTART,
    ICON_RESTART,
)

from .. import (
    CONF_DALY_BMS_BLE_ID,
    DALY_BMS_BLE_COMPONENT_SCHEMA,
    daly_bms_ble_ns,
    get_hub_protocol_version,
    protocols_with_register,
    select_for_protocol,
    validate_protocol_support,
)

DEPENDENCIES = ["daly_bms_ble"]

CODEOWNERS = ["@syssi"]

CONF_RETRIEVE_SETTINGS = "retrieve_settings"
CONF_RETRIEVE_VERSION = "retrieve_version"
CONF_SHUTDOWN = "shutdown"
CONF_RESET_CURRENT = "reset_current"

ICON_RETRIEVE_SETTINGS = "mdi:cog"
ICON_RETRIEVE_VERSION = "mdi:information"
ICON_SHUTDOWN = "mdi:power"
ICON_RESET_CURRENT = "mdi:counter"
ICON_FACTORY_RESET = "mdi:factory"

DALY_FUNCTION_READ = 0x03
DALY_FUNCTION_WRITE = 0x06

# key: (function, D2 commands, p81 commands); each command is (address, value)
# and the commands are sent in order. None if the protocol doesn't provide the
# button.
#
# p81: 0x00F0 and 0x00F1 are the same commands as on D2. Resetting the current
# writes 0x00F2 and then the current calibration value 0x00F3: 30000 is 0 A
# (offset 30000). 0x00F3 alone is not a reset on p81 devices, so factory_reset
# is D2 only.
BUTTONS = {
    CONF_RETRIEVE_SETTINGS: (
        DALY_FUNCTION_READ,
        ((0x0080, 0x0029),),
        ((0x0100, 0x0051),),
    ),
    CONF_RETRIEVE_VERSION: (
        DALY_FUNCTION_READ,
        ((0x00A9, 0x0020),),
        ((0x0178, 0x004A),),
    ),
    CONF_RESTART: (DALY_FUNCTION_WRITE, ((0x00F0, 0x0001),), ((0x00F0, 0x0001),)),
    CONF_SHUTDOWN: (DALY_FUNCTION_WRITE, ((0x00F1, 0x0001),), ((0x00F1, 0x0001),)),
    CONF_RESET_CURRENT: (
        DALY_FUNCTION_WRITE,
        ((0x00F2, 0x0001),),
        ((0x00F2, 0x0001), (0x00F3, 30000)),
    ),
    CONF_FACTORY_RESET: (DALY_FUNCTION_WRITE, ((0x00F3, 0x0001),), None),
}

DalyButton = daly_bms_ble_ns.class_("DalyButton", button.Button)

CONFIG_SCHEMA = DALY_BMS_BLE_COMPONENT_SCHEMA.extend(
    {
        cv.Optional(CONF_RETRIEVE_SETTINGS): button.button_schema(
            DalyButton, icon=ICON_RETRIEVE_SETTINGS
        ),
        cv.Optional(CONF_RETRIEVE_VERSION): button.button_schema(
            DalyButton, icon=ICON_RETRIEVE_VERSION
        ),
        cv.Optional(CONF_RESTART): button.button_schema(
            DalyButton, icon=ICON_RESTART, device_class=DEVICE_CLASS_RESTART
        ),
        cv.Optional(CONF_SHUTDOWN): button.button_schema(
            DalyButton, icon=ICON_SHUTDOWN
        ),
        cv.Optional(CONF_RESET_CURRENT): button.button_schema(
            DalyButton, icon=ICON_RESET_CURRENT
        ),
        cv.Optional(CONF_FACTORY_RESET): button.button_schema(
            DalyButton, icon=ICON_FACTORY_RESET, device_class=DEVICE_CLASS_RESTART
        ),
    }
)

FINAL_VALIDATE_SCHEMA = validate_protocol_support(
    {
        key: protocols_with_register((d2_commands, p81_commands))
        for key, (_, d2_commands, p81_commands) in BUTTONS.items()
    }
)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_DALY_BMS_BLE_ID])
    protocol_version = get_hub_protocol_version(config[CONF_DALY_BMS_BLE_ID])
    for key, (function, d2_commands, p81_commands) in BUTTONS.items():
        if key in config:
            conf = config[key]
            var = await button.new_button(conf)
            cg.add(var.set_parent(hub))
            cg.add(var.set_function(function))
            commands = select_for_protocol(
                protocol_version, (d2_commands, p81_commands)
            )
            for address, value in commands or ():
                cg.add(var.add_command(address, value))
