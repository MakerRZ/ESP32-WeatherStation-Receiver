# SPDX-License-Identifier: GPL-2.0-or-later
"""Decoder for the Fine Offset / Ecowitt WS80 and WS90 (Wittboy) in ESPHome."""

import esphome.codegen as cg
from esphome.components import cc1101, sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_ATMOSPHERIC_PRESSURE,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_ILLUMINANCE,
    DEVICE_CLASS_PRECIPITATION,
    DEVICE_CLASS_SIGNAL_STRENGTH,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_VOLTAGE,
    DEVICE_CLASS_WIND_SPEED,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_DECIBEL_MILLIWATT,
    UNIT_DEGREES,
    UNIT_HECTOPASCAL,
    UNIT_LUX,
    UNIT_MILLIMETER,
    UNIT_PERCENT,
    UNIT_VOLT,
)

CODEOWNERS = ["@MakerRZ"]
DEPENDENCIES = ["cc1101"]
AUTO_LOAD = ["sensor"]

ws80_ws90_ns = cg.esphome_ns.namespace("ws80_ws90_decoder")
WS80WS90Decoder = ws80_ws90_ns.class_("WS80WS90Decoder", cg.Component)

CONF_CC1101_ID = "cc1101_id"
CONF_STATION_ID = "station_id"


def _measurement(unit, decimals, **kwargs):
    if unit is not None:
        kwargs["unit_of_measurement"] = unit
    return sensor.sensor_schema(
        accuracy_decimals=decimals, state_class=STATE_CLASS_MEASUREMENT, **kwargs
    )


SENSORS = {
    "temperature": _measurement(
        UNIT_CELSIUS, 1, device_class=DEVICE_CLASS_TEMPERATURE
    ),
    "humidity": _measurement(UNIT_PERCENT, 0, device_class=DEVICE_CLASS_HUMIDITY),
    "wind_speed": _measurement("m/s", 1, device_class=DEVICE_CLASS_WIND_SPEED),
    "wind_gust": _measurement("m/s", 1, device_class=DEVICE_CLASS_WIND_SPEED),
    "wind_direction": sensor.sensor_schema(
        unit_of_measurement=UNIT_DEGREES,
        accuracy_decimals=0,
        icon="mdi:compass-outline",
    ),
    "uv_index": _measurement(None, 1, icon="mdi:sun-wireless"),
    "illuminance": _measurement(UNIT_LUX, 0, device_class=DEVICE_CLASS_ILLUMINANCE),
    # WS90 only
    "rain": sensor.sensor_schema(
        unit_of_measurement=UNIT_MILLIMETER,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_PRECIPITATION,
        state_class=STATE_CLASS_TOTAL_INCREASING,
    ),
    # Only WS90 with barometer
    "pressure": _measurement(
        UNIT_HECTOPASCAL, 1, device_class=DEVICE_CLASS_ATMOSPHERIC_PRESSURE
    ),
    "battery_level": _measurement(
        UNIT_PERCENT,
        0,
        device_class=DEVICE_CLASS_BATTERY,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "battery_voltage": _measurement(
        UNIT_VOLT,
        2,
        device_class=DEVICE_CLASS_VOLTAGE,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "rssi": _measurement(
        UNIT_DECIBEL_MILLIWATT,
        0,
        device_class=DEVICE_CLASS_SIGNAL_STRENGTH,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "frequency_offset": _measurement(
        "kHz", 1, icon="mdi:sine-wave", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
    ),
}

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(WS80WS90Decoder),
            cv.GenerateID(CONF_CC1101_ID): cv.use_id(cc1101.CC1101Component),
            cv.Optional(CONF_STATION_ID, default=0): cv.int_range(
                min=0, max=0xFFFFFF
            ),
            **{cv.Optional(key): schema for key, schema in SENSORS.items()},
        }
    ).extend(cv.COMPONENT_SCHEMA),
    cv.require_esphome_version(2026, 2, 0),
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    radio = await cg.get_variable(config[CONF_CC1101_ID])
    cg.add(radio.register_listener(var))

    cg.add(var.set_station_id(config[CONF_STATION_ID]))

    for key in SENSORS:
        if key in config:
            sens = await sensor.new_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(sens))
