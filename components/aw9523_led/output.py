import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import output
from esphome.const import CONF_ID, CONF_PIN

from . import AW9523LedComponent, aw9523_led_ns

DEPENDENCIES = ["aw9523_led"]

CONF_AW9523_ID = "aw9523_id"

AW9523LedOutput = aw9523_led_ns.class_("AW9523LedOutput", output.FloatOutput)

CONFIG_SCHEMA = output.FLOAT_OUTPUT_SCHEMA.extend(
    {
        cv.Required(CONF_ID): cv.declare_id(AW9523LedOutput),
        cv.GenerateID(CONF_AW9523_ID): cv.use_id(AW9523LedComponent),
        cv.Required(CONF_PIN): cv.int_range(min=0, max=15),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_AW9523_ID])
    var = cg.new_Pvariable(config[CONF_ID])
    await output.register_output(var, config)
    cg.add(var.set_parent(parent))
    cg.add(var.set_pin(config[CONF_PIN]))
    cg.add(parent.register_pin(config[CONF_PIN]))
