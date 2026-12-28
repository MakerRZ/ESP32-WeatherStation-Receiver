# SPDX-License-Identifier: GPL-2.0-or-later
"""Decoder for Ecowitt / Fine Offset radio sensors in ESPHome."""

import esphome.codegen as cg
from esphome import final_validate as fv
from esphome.components import binary_sensor, cc1101, sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_CHANNEL,
    CONF_ID,
    CONF_TYPE,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_CARBON_DIOXIDE,
    DEVICE_CLASS_DISTANCE,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_ILLUMINANCE,
    DEVICE_CLASS_MOISTURE,
    DEVICE_CLASS_PM1,
    DEVICE_CLASS_PM10,
    DEVICE_CLASS_PM25,
    DEVICE_CLASS_PRECIPITATION,
    DEVICE_CLASS_ATMOSPHERIC_PRESSURE,
    DEVICE_CLASS_SIGNAL_STRENGTH,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_VOLTAGE,
    DEVICE_CLASS_WIND_SPEED,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
)

CODEOWNERS = ["@MakerRZ"]
DEPENDENCIES = ["cc1101"]
AUTO_LOAD = ["sensor", "binary_sensor"]

ecowitt_ns = cg.esphome_ns.namespace("ecowitt_decoder")
EcowittDecoder = ecowitt_ns.class_("EcowittDecoder", cg.Component)
EcowittDevice = ecowitt_ns.class_("EcowittDevice")
SensorType = ecowitt_ns.enum("SensorType")
Field = ecowitt_ns.enum("Field")

CONF_CC1101_ID = "cc1101_id"
CONF_DEVICES = "devices"
CONF_JSON_OUTPUT = "json_output"
CONF_SENSOR_ID = "sensor_id"
CONF_BATTERY_LOW = "battery_low"
CONF_RAINING = "raining"
CONF_RSSI = "rssi"
CONF_FREQUENCY_OFFSET = "frequency_offset"

FRAME_BYTES = 32


def _measurement(unit, decimals, **kwargs):
    if unit is not None:
        kwargs["unit_of_measurement"] = unit
    return sensor.sensor_schema(
        accuracy_decimals=decimals, state_class=STATE_CLASS_MEASUREMENT, **kwargs
    )


def _total(unit, decimals, **kwargs):
    if unit is not None:
        kwargs["unit_of_measurement"] = unit
    return sensor.sensor_schema(
        accuracy_decimals=decimals, state_class=STATE_CLASS_TOTAL_INCREASING, **kwargs
    )


# Keys match the C++ enum: "wind_speed" is FIELD_WIND_SPEED
FIELDS = {
    "temperature": _measurement("°C", 1, device_class=DEVICE_CLASS_TEMPERATURE),
    "humidity": _measurement("%", 0, device_class=DEVICE_CLASS_HUMIDITY),
    "pressure": _measurement("hPa", 1, device_class=DEVICE_CLASS_ATMOSPHERIC_PRESSURE),
    "wind_speed": _measurement("m/s", 1, device_class=DEVICE_CLASS_WIND_SPEED),
    "wind_gust": _measurement("m/s", 1, device_class=DEVICE_CLASS_WIND_SPEED),
    "wind_direction": sensor.sensor_schema(
        unit_of_measurement="°", accuracy_decimals=0, icon="mdi:compass-outline"
    ),
    "rain": _total("mm", 1, device_class=DEVICE_CLASS_PRECIPITATION),
    "uv_index": _measurement(None, 1, icon="mdi:sun-wireless"),
    "illuminance": _measurement("lx", 0, device_class=DEVICE_CLASS_ILLUMINANCE),
    "moisture": _measurement("%", 0, device_class=DEVICE_CLASS_MOISTURE),
    "moisture_raw": _measurement(
        None, 0, icon="mdi:water-percent", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
    ),
    "conductivity": _measurement("µS/cm", 0, icon="mdi:flash-triangle-outline"),
    "leaf_wetness": _measurement("%", 0, icon="mdi:leaf"),
    "pm1": _measurement("µg/m³", 1, device_class=DEVICE_CLASS_PM1),
    "pm2_5": _measurement("µg/m³", 1, device_class=DEVICE_CLASS_PM25),
    "pm4": _measurement("µg/m³", 1, icon="mdi:blur"),
    "pm10": _measurement("µg/m³", 1, device_class=DEVICE_CLASS_PM10),
    "co2": _measurement("ppm", 0, device_class=DEVICE_CLASS_CARBON_DIOXIDE),
    "distance": _measurement("mm", 0, device_class=DEVICE_CLASS_DISTANCE),
    "leak_raw": _measurement(None, 0, icon="mdi:water-alert"),
    "lightning_distance": _measurement(
        "km", 0, device_class=DEVICE_CLASS_DISTANCE, icon="mdi:flash"
    ),
    "lightning_count": _total(None, 0, icon="mdi:flash"),
    "battery_voltage": _measurement(
        "V",
        2,
        device_class=DEVICE_CLASS_VOLTAGE,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
}

BINARY = {
    CONF_BATTERY_LOW: binary_sensor.binary_sensor_schema(
        device_class=DEVICE_CLASS_BATTERY, entity_category=ENTITY_CATEGORY_DIAGNOSTIC
    ),
    CONF_RAINING: binary_sensor.binary_sensor_schema(icon="mdi:weather-rainy"),
}

# The CC1101 driver reads both after the last of the 32 bytes. Every other sensor
# has stopped sending by then, so the values would only describe noise.
RADIO_TYPES = ("WS90",)
RADIO = {
    CONF_RSSI: _measurement(
        "dBm",
        0,
        device_class=DEVICE_CLASS_SIGNAL_STRENGTH,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    CONF_FREQUENCY_OFFSET: _measurement(
        "kHz", 1, icon="mdi:sine-wave", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
    ),
}

_WIND = "wind_speed wind_gust wind_direction"
_PM = "pm2_5 pm10 battery_low"

# What each sensor type sends
TYPES = {
    "WH65": f"temperature humidity {_WIND} rain uv_index illuminance battery_low",
    "WH24": f"temperature humidity {_WIND} rain uv_index illuminance battery_low",
    "WH25": "temperature humidity pressure battery_low",
    "WH32": "temperature humidity battery_low",
    "WH31": "temperature humidity battery_low",
    "WN34": "temperature battery_voltage",
    "WN35": "leaf_wetness battery_voltage",
    "WH40": "rain battery_voltage",
    "WN20": "rain battery_voltage",
    "WH41": _PM,
    "WH43": _PM,
    "WH45": f"temperature humidity co2 {_PM}",
    "WH46": f"temperature humidity co2 pm1 pm4 {_PM}",
    "WH51": "moisture moisture_raw battery_voltage",
    "WH52": "temperature moisture moisture_raw conductivity battery_voltage",
    "LDS01": "distance",
    "WH55": "leak_raw battery_low",
    "WH57": "lightning_distance lightning_count battery_low",
    "WS68": f"{_WIND} uv_index illuminance",
    "WS80": f"temperature humidity {_WIND} uv_index illuminance battery_voltage",
    "WS85": f"{_WIND} rain raining battery_voltage",
    "WS90": f"temperature humidity pressure {_WIND} rain raining uv_index "
    "illuminance battery_voltage",
}
CHANNELS = {"WH31": 8, "WH55": 4}


def _device_schema(name):
    schema = {
        cv.GenerateID(): cv.declare_id(EcowittDevice),
        cv.Optional(CONF_SENSOR_ID): cv.All(
            cv.hex_int, cv.Range(min=0, max=0xFFFFFF)
        ),
    }
    if name in CHANNELS:
        schema[cv.Optional(CONF_CHANNEL)] = cv.int_range(min=1, max=CHANNELS[name])
    for key in TYPES[name].split():
        schema[cv.Optional(key)] = FIELDS[key] if key in FIELDS else BINARY[key]
    if name in RADIO_TYPES:
        for key, value in RADIO.items():
            schema[cv.Optional(key)] = value
    return cv.Schema(schema)


def _validate_devices(devices):
    """Two devices of one type must be told apart, or one of them stays silent."""
    seen = {}
    for index, conf in enumerate(devices):
        family = "WH65" if conf[CONF_TYPE] == "WH24" else conf[CONF_TYPE]
        key = (conf.get(CONF_SENSOR_ID), conf.get(CONF_CHANNEL))
        others = seen.setdefault(family, [])
        for other in others:
            if all(a is None or b is None or a == b for a, b in zip(key, other)):
                raise cv.Invalid(
                    f"Several {conf[CONF_TYPE]} devices: give each one its own "
                    f"{CONF_SENSOR_ID}"
                    + (f" or {CONF_CHANNEL}" if family in CHANNELS else ""),
                    path=[index],
                )
        others.append(key)
    return devices


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(EcowittDecoder),
            cv.GenerateID(CONF_CC1101_ID): cv.use_id(cc1101.CC1101Component),
            cv.Optional(CONF_JSON_OUTPUT, default=False): cv.boolean,
            cv.Optional(CONF_DEVICES, default=[]): cv.All(
                cv.ensure_list(
                    cv.typed_schema(
                        {name: _device_schema(name) for name in TYPES}, upper=True
                    )
                ),
                _validate_devices,
            ),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    cv.require_esphome_version(2026, 8, 0),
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
        radio.get("packet_length") == FRAME_BYTES, f"set packet_length: {FRAME_BYTES}"
    )
    need(
        (radio.get("sync1"), radio.get("sync0")) == (0x2D, 0xD4),
        "set sync1: 0x2D and sync0: 0xD4",
    )
    need(
        str(radio.get("modulation_type")) in ("2-FSK", "GFSK"),
        "set modulation_type: 2-FSK",
    )
    for option in ("crc_enable", "whitening", "manchester"):
        need(not radio.get(option, False), f"{option} must be off")
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    radio = await cg.get_variable(config[CONF_CC1101_ID])
    cg.add(radio.register_listener(var))
    cg.add(var.set_json_output(config[CONF_JSON_OUTPUT]))

    for conf in config[CONF_DEVICES]:
        device = cg.new_Pvariable(
            conf[CONF_ID], getattr(SensorType, f"TYPE_{conf[CONF_TYPE]}")
        )
        if CONF_SENSOR_ID in conf:
            cg.add(device.set_sensor_id(conf[CONF_SENSOR_ID]))
        if CONF_CHANNEL in conf:
            cg.add(device.set_channel(conf[CONF_CHANNEL]))
        for key in FIELDS:
            if key in conf:
                sens = await sensor.new_sensor(conf[key])
                cg.add(device.set_sensor(getattr(Field, f"FIELD_{key.upper()}"), sens))
        for key in RADIO:
            if key in conf:
                sens = await sensor.new_sensor(conf[key])
                cg.add(getattr(device, f"set_{key}_sensor")(sens))
        for key in BINARY:
            if key in conf:
                sens = await binary_sensor.new_binary_sensor(conf[key])
                cg.add(getattr(device, f"set_{key}_binary_sensor")(sens))
        cg.add(var.add_device(device))
