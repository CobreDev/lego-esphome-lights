import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import i2c
from esphome.const import CONF_ID

CODEOWNERS = ["@CobreDev"]
DEPENDENCIES = ["i2c"]
MULTI_CONF = True

CONF_CURRENT_LIMIT = "current_limit"

aw9523_led_ns = cg.esphome_ns.namespace("aw9523_led")
AW9523LedComponent = aw9523_led_ns.class_(
    "AW9523LedComponent", cg.Component, i2c.I2CDevice
)

# Global LED current limit (GCR ISEL bits). 100% = ~37 mA at full scale.
CURRENT_LIMITS = {100: 0, 75: 1, 50: 2, 25: 3}

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(AW9523LedComponent),
            cv.Optional(CONF_CURRENT_LIMIT, default=100): cv.one_of(
                100, 75, 50, 25, int=True
            ),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(i2c.i2c_device_schema(0x58))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await i2c.register_i2c_device(var, config)
    cg.add(var.set_current_limit(CURRENT_LIMITS[config[CONF_CURRENT_LIMIT]]))
