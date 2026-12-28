# SPDX-License-Identifier: GPL-2.0-or-later
"""Decoder for the Bresser 7-in-1 weather station in ESPHome."""

import logging

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import final_validate as fv
from esphome.components import binary_sensor, cc1101, sensor
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_ILLUMINANCE,
    DEVICE_CLASS_PRECIPITATION,
    DEVICE_CLASS_SIGNAL_STRENGTH,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_WIND_SPEED,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_DECIBEL_MILLIWATT,
    UNIT_DEGREES,
    UNIT_LUX,
    UNIT_MILLIMETER,
    UNIT_PERCENT,
)

_LOGGER = logging.getLogger(__name__)

CODEOWNERS = ["@MakerRZ"]
DEPENDENCIES = ["cc1101"]
AUTO_LOAD = ["sensor", "binary_sensor"]

bresser7in1_ns = cg.esphome_ns.namespace("bresser7in1_decoder")
Bresser7in1Decoder = bresser7in1_ns.class_("Bresser7in1Decoder", cg.Component)

CONF_CC1101_ID = "cc1101_id"
CONF_STATION_ID = "station_id"
CONF_BATTERY_LOW = "battery_low"

FRAME_BYTES = 25
MAX_STATION_ID = 0xFFFF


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
    "rain": sensor.sensor_schema(
        unit_of_measurement=UNIT_MILLIMETER,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_PRECIPITATION,
        state_class=STATE_CLASS_TOTAL_INCREASING,
    ),
    "wind_speed": _measurement("m/s", 1, device_class=DEVICE_CLASS_WIND_SPEED),
    "wind_gust": _measurement("m/s", 1, device_class=DEVICE_CLASS_WIND_SPEED),
    "wind_direction": sensor.sensor_schema(
        unit_of_measurement=UNIT_DEGREES,
        accuracy_decimals=0,
        icon="mdi:compass-outline",
    ),
    "uv_index": _measurement(None, 1, icon="mdi:sun-wireless"),
    "illuminance": _measurement(UNIT_LUX, 0, device_class=DEVICE_CLASS_ILLUMINANCE),
    "rssi": _measurement(
        UNIT_DECIBEL_MILLIWATT,
        1,
        device_class=DEVICE_CLASS_SIGNAL_STRENGTH,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "link_quality": _measurement(
        None,
        0,
        icon="mdi:signal",
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "frequency_offset": _measurement(
        "kHz",
        1,
        icon="mdi:sine-wave",
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
}

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(Bresser7in1Decoder),
            cv.GenerateID(CONF_CC1101_ID): cv.use_id(cc1101.CC1101Component),
            # 0 accepts every station
            cv.Optional(CONF_STATION_ID, default=0): cv.All(
                cv.hex_int, cv.Range(min=0, max=MAX_STATION_ID)
            ),
            cv.Optional(CONF_BATTERY_LOW): binary_sensor.binary_sensor_schema(
                device_class=DEVICE_CLASS_BATTERY,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            **{cv.Optional(key): schema for key, schema in SENSORS.items()},
        }
    ).extend(cv.COMPONENT_SCHEMA),
    cv.require_esphome_version(2026, 2, 0),
)


def _final_validate(config):
    """Reject cc1101 settings that would silently receive nothing."""
    full = fv.full_config.get()
    path = full.get_path_for_id(config[CONF_CC1101_ID])[:-1]
    radio = full.get_config_for_path(path)

    def need(ok, message):
        if not ok:
            raise cv.Invalid(f"cc1101: {message}")

    need(radio.get("packet_mode", False), "set packet_mode: true")
    need(
        radio.get("packet_length") == FRAME_BYTES,
        f"set packet_length: {FRAME_BYTES}",
    )
    need(
        (radio.get("sync1"), radio.get("sync0")) == (0x2D, 0xD4),
        "set sync1: 0x2D and sync0: 0xD4",
    )
    need(
        str(radio.get("modulation_type")) in ("2-FSK", "GFSK"),
        "set modulation_type: 2-FSK",
    )
    need(not radio.get("crc_enable", False), "crc_enable must be off")
    need(not radio.get("whitening", False), "whitening must be off")
    need(not radio.get("manchester", False), "manchester must be off")

    # Not fatal, but weak stations lose most of their telegrams.
    if radio.get("foc_bs_cs_gate", True):
        _LOGGER.warning(
            "cc1101: set foc_bs_cs_gate: false. With the gate on, frequency offset "
            "compensation and clock recovery stay frozen while the signal is weak"
        )
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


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
    if CONF_BATTERY_LOW in config:
        sens = await binary_sensor.new_binary_sensor(config[CONF_BATTERY_LOW])
        cg.add(var.set_battery_low_binary_sensor(sens))
