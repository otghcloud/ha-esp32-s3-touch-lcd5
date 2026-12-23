from PIL import Image

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import image
from esphome.const import CONF_FILE, CONF_ID, CONF_RAW_DATA_ID, CONF_RESIZE

AUTO_LOAD = ["image"]
DEPENDENCIES = ["lvgl"]
IndexedBackground = cg.esphome_ns.namespace("wallpanel_background").class_("IndexedBackground", image.Image_)

CONFIG_SCHEMA = cv.Schema({
    cv.Required(CONF_ID): cv.declare_id(IndexedBackground),
    cv.Required(CONF_FILE): cv.file_,
    cv.GenerateID(CONF_RAW_DATA_ID): cv.declare_id(cg.uint8),
    cv.Optional(CONF_RESIZE): cv.dimensions,
})


async def to_code(config):
    with Image.open(config[CONF_FILE]) as source:
        pixels = source.convert("RGB")
        red, green, blue = pixels.split()
        if not red.tobytes() == green.tobytes() == blue.tobytes():
            raise cv.Invalid("Indexed backgrounds require grayscale artwork")
        if CONF_RESIZE in config:
            pixels = pixels.resize(config[CONF_RESIZE])
        width, height = pixels.size
        palette = bytes(channel for value in range(256) for channel in (value, value, value, 255))
        data = cg.progmem_array(config[CONF_RAW_DATA_ID], list(palette + pixels.convert("L").tobytes()))
        cg.new_Pvariable(config[CONF_ID], data, width, height)
        image.add_metadata(config[CONF_ID], width, height, "GRAYSCALE", "opaque")
