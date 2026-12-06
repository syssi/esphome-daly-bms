import esphome.codegen as cg
from esphome.components import ble_client
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_PASSWORD
from esphome.core import CORE
import esphome.final_validate as fv

CODEOWNERS = ["@syssi"]
DOMAIN = "daly_bms_ble"
DEPENDENCIES = ["ble_client"]
AUTO_LOAD = ["binary_sensor", "button", "number", "sensor", "text_sensor", "switch"]
MULTI_CONF = True

CONF_DALY_BMS_BLE_ID = "daly_bms_ble_id"
CONF_PROTOCOL_VERSION = "protocol_version"
CONF_STATUS_REGISTERS = "status_registers"
CONF_RESPONSE_TIMEOUT = "response_timeout"

daly_bms_ble_ns = cg.esphome_ns.namespace("daly_bms_ble")
DalyBmsBle = daly_bms_ble_ns.class_(
    "DalyBmsBle", ble_client.BLEClientNode, cg.PollingComponent
)

PROTOCOL_VERSION_D2 = 0xD2
PROTOCOL_VERSION_P81 = 0x81
PROTOCOL_VERSIONS = (PROTOCOL_VERSION_D2, PROTOCOL_VERSION_P81)

# Register address of an entity that the selected protocol doesn't provide.
# Must match DALY_REGISTER_UNSUPPORTED in daly_bms_ble.h.
REGISTER_UNSUPPORTED = 0xFFFF

DALY_BMS_BLE_COMPONENT_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_DALY_BMS_BLE_ID): cv.use_id(DalyBmsBle),
    }
)


def format_protocol_version(protocol_version):
    return f"0x{protocol_version:02X}"


def get_protocol_version(config):
    """Return the protocol_version of the hub an entity config refers to.

    Only usable in FINAL_VALIDATE_SCHEMA.
    """
    full_config = fv.full_config.get()
    hub_path = full_config.get_path_for_id(config[CONF_DALY_BMS_BLE_ID])[:-1]
    hub_config = full_config.get_config_for_path(hub_path)
    return hub_config.get(CONF_PROTOCOL_VERSION, PROTOCOL_VERSION_D2)


def validate_protocol_support(supported_protocols):
    """Reject entities that the hub's protocol_version doesn't provide.

    supported_protocols maps a config key to the protocol versions that provide
    it. Keys that aren't listed are provided by all protocol versions.
    """

    def validator(config):
        protocol_version = get_protocol_version(config)
        for key, protocols in supported_protocols.items():
            if key in config and protocol_version not in protocols:
                supported = ", ".join(format_protocol_version(p) for p in protocols)
                raise cv.Invalid(
                    f"'{key}' is not supported with protocol_version "
                    f"{format_protocol_version(protocol_version)} "
                    f"(supported: {supported})",
                    path=[key],
                )
        return config

    return validator


def protocols_with_register(registers):
    """Return the protocol versions for which registers (d2, p81) holds an address."""
    return tuple(
        protocol
        for protocol, register in zip(PROTOCOL_VERSIONS, registers, strict=True)
        if register is not None
    )


def get_hub_protocol_version(hub_id):
    """Return the protocol_version of the hub with the given ID.

    Usable in to_code, once the whole configuration is validated.
    """
    for hub_config in CORE.config.get(DOMAIN, []):
        if hub_config[CONF_ID].id == hub_id.id:
            return hub_config.get(CONF_PROTOCOL_VERSION, PROTOCOL_VERSION_D2)
    raise ValueError(f"daly_bms_ble hub '{hub_id}' not found")


def select_for_protocol(protocol_version, per_protocol):
    """Pick the entry of per_protocol (d2, p81) for the given protocol version."""
    d2, p81 = per_protocol
    return p81 if protocol_version == PROTOCOL_VERSION_P81 else d2


def select_register(protocol_version, registers):
    """Pick the register of the protocol version from registers (d2, p81).

    Returns REGISTER_UNSUPPORTED if the protocol doesn't provide the register.
    """
    register = select_for_protocol(protocol_version, registers)
    return REGISTER_UNSUPPORTED if register is None else register


CONFIG_SCHEMA = cv.All(
    cv.require_esphome_version(2026, 6, 0),
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(DalyBmsBle),
            cv.Optional(CONF_PASSWORD, default="12345678"): cv.sensitive(cv.uint32_t),
            cv.Optional(CONF_PROTOCOL_VERSION, default=PROTOCOL_VERSION_D2): cv.one_of(
                PROTOCOL_VERSION_D2, PROTOCOL_VERSION_P81, int=True
            ),
            cv.Optional(CONF_STATUS_REGISTERS, default=62): cv.one_of(62, 80, int=True),
            cv.Optional(
                CONF_RESPONSE_TIMEOUT, default="3s"
            ): cv.positive_time_period_milliseconds,
        }
    )
    .extend(ble_client.BLE_CLIENT_SCHEMA)
    .extend(cv.polling_component_schema("10s")),
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await ble_client.register_ble_node(var, config)

    cg.add(var.set_password(config[CONF_PASSWORD]))
    cg.add(var.set_protocol_version(config[CONF_PROTOCOL_VERSION]))
    cg.add(var.set_status_registers(config[CONF_STATUS_REGISTERS]))
    cg.add(var.set_response_timeout(config[CONF_RESPONSE_TIMEOUT]))
