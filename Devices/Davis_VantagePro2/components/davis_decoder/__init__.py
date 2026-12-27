"""Davis Vantage Pro2 (Plus) decoder for ESPHome, EU 868 MHz, CC1101 packet mode."""

import esphome.codegen as cg
from esphome.components import binary_sensor, cc1101, sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_IRRADIANCE,
    DEVICE_CLASS_PRECIPITATION,
    DEVICE_CLASS_PRECIPITATION_INTENSITY,
    DEVICE_CLASS_SIGNAL_STRENGTH,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_WIND_SPEED,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_DECIBEL_MILLIWATT,
    UNIT_DEGREES,
    UNIT_KILOMETER_PER_HOUR,
    UNIT_MILLIMETER,
    UNIT_PERCENT,
)

DEPENDENCIES = ["cc1101"]
AUTO_LOAD = ["sensor", "binary_sensor"]

davis_ns = cg.esphome_ns.namespace("davis_decoder")
DavisDecoder = davis_ns.class_("DavisDecoder", cg.Component)

CONF_CC1101_ID = "cc1101_id"
CONF_TRANSMITTER_ID = "transmitter_id"
CONF_RAIN_PER_TIP = "rain_per_tip"
CONF_BATTERY_LOW = "battery_low"


def _sensor(unit, decimals, device_class=None, icon=None, **kwargs):
    args = {
        "unit_of_measurement": unit,
        "accuracy_decimals": decimals,
        "state_class": STATE_CLASS_MEASUREMENT,
        **kwargs,
    }
    if device_class:
        args["device_class"] = device_class
    if icon:
        args["icon"] = icon
    return sensor.sensor_schema(**args)


SENSORS = {
    "temperature": _sensor(UNIT_CELSIUS, 1, DEVICE_CLASS_TEMPERATURE),
    "humidity": _sensor(UNIT_PERCENT, 1, DEVICE_CLASS_HUMIDITY),
    "wind_speed": _sensor(UNIT_KILOMETER_PER_HOUR, 1, DEVICE_CLASS_WIND_SPEED),
    "wind_gust": _sensor(UNIT_KILOMETER_PER_HOUR, 1, DEVICE_CLASS_WIND_SPEED),
    "wind_direction": _sensor(UNIT_DEGREES, 0, icon="mdi:compass-outline"),
    "rain": _sensor(
        UNIT_MILLIMETER,
        1,
        DEVICE_CLASS_PRECIPITATION,
        state_class=STATE_CLASS_TOTAL_INCREASING,
    ),
    "rain_rate": _sensor("mm/h", 1, DEVICE_CLASS_PRECIPITATION_INTENSITY),
    "uv_index": _sensor("UV", 1, icon="mdi:sun-wireless"),
    "solar_radiation": _sensor("W/m²", 0, DEVICE_CLASS_IRRADIANCE),
    "rssi": _sensor(
        UNIT_DECIBEL_MILLIWATT,
        0,
        DEVICE_CLASS_SIGNAL_STRENGTH,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "frequency_offset": _sensor(
        "kHz", 1, icon="mdi:sine-wave", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
    ),
    "reception": _sensor(
        UNIT_PERCENT, 0, icon="mdi:radio-tower", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
    ),
}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(DavisDecoder),
        cv.GenerateID(CONF_CC1101_ID): cv.use_id(cc1101.CC1101Component),
        cv.Optional(CONF_TRANSMITTER_ID, default=1): cv.int_range(min=1, max=8),
        cv.Optional(CONF_RAIN_PER_TIP, default=0.2): cv.float_range(
            min=0, min_included=False
        ),
        cv.Optional(CONF_BATTERY_LOW): binary_sensor.binary_sensor_schema(
            device_class=DEVICE_CLASS_BATTERY,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        **{cv.Optional(key): schema for key, schema in SENSORS.items()},
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    cg.add(var.set_radio(await cg.get_variable(config[CONF_CC1101_ID])))
    cg.add(var.set_transmitter_id(config[CONF_TRANSMITTER_ID]))
    cg.add(var.set_rain_per_tip(config[CONF_RAIN_PER_TIP]))

    for key in SENSORS:
        if key in config:
            sens = await sensor.new_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(sens))
    if CONF_BATTERY_LOW in config:
        sens = await binary_sensor.new_binary_sensor(config[CONF_BATTERY_LOW])
        cg.add(var.set_battery_low_sensor(sens))
