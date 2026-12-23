import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components.mipi_rgb import display as rgb
from esphome.const import CONF_ID, CONF_MODEL

DEPENDENCIES = rgb.DEPENDENCIES
AUTO_LOAD = ["mipi_rgb"]
WallpanelRgb = cg.esphome_ns.namespace("wallpanel_rgb").class_("WallpanelRgb", rgb.mipi_rgb)


def panel_schema(config):
    config = rgb.CONFIG_SCHEMA(config)
    if config[CONF_MODEL] != "RPI":
        raise cv.Invalid("wallpanel_rgb supports only the RPI panel model")
    config[CONF_ID].type = WallpanelRgb
    return config


CONFIG_SCHEMA = panel_schema
FINAL_VALIDATE_SCHEMA = rgb.FINAL_VALIDATE_SCHEMA
to_code = rgb.to_code
