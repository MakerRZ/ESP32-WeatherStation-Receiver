#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Ecowitt / Fine Offset sensor protocols (FSK, 58 us per bit, sync word 2D D4).
// Ported from rtl_433: fineoffset*.c, ambientweather_wh31e.c, ecowitt_lds01.c.
// No ESPHome dependencies.

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace esphome {
namespace ecowitt_decoder {

// The longest supported frame (WS90). Shorter frames are followed by noise.
static constexpr size_t FRAME_BYTES = 32;

enum class Result { OK, UNKNOWN_FAMILY, BAD_CHECKSUM };

enum SensorType : uint8_t {
  TYPE_WH65,  // also WS69, WS-2902, HP1000
  TYPE_WH24,  // same telegram as WH65, other wind and rain scale
  TYPE_WH25,  // also WH32B
  TYPE_WH32,
  TYPE_WH31,  // also WH31B
  TYPE_WN34,  // also WN38
  TYPE_WN35,
  TYPE_WH40,
  TYPE_WN20,
  TYPE_WH41,
  TYPE_WH43,
  TYPE_WH45,
  TYPE_WH46,
  TYPE_WH51,
  TYPE_WH52,
  TYPE_LDS01,
  TYPE_WH55,
  TYPE_WH57,
  TYPE_WS68,
  TYPE_WS80,
  TYPE_WS85,
  TYPE_WS90,
};

inline const char *type_name(SensorType type) {
  static const char *const NAMES[] = {"WH65", "WH24", "WH25", "WH32", "WH31", "WN34", "WN35", "WH40",
                                      "WN20", "WH41", "WH43", "WH45", "WH46", "WH51", "WH52", "LDS01",
                                      "WH55", "WH57", "WS68", "WS80", "WS85", "WS90"};
  return NAMES[type];
}

// RSSI and frequency offset are read after FRAME_BYTES bytes. Only a sensor that
// is still sending at that point has valid ones, all others would show noise.
inline bool radio_values_valid(SensorType type) { return type == TYPE_WS90; }

enum Field : uint8_t {
  FIELD_TEMPERATURE,
  FIELD_HUMIDITY,
  FIELD_PRESSURE,
  FIELD_WIND_SPEED,
  FIELD_WIND_GUST,
  FIELD_WIND_DIRECTION,
  FIELD_RAIN,
  FIELD_UV_INDEX,
  FIELD_ILLUMINANCE,
  FIELD_MOISTURE,
  FIELD_MOISTURE_RAW,
  FIELD_CONDUCTIVITY,
  FIELD_LEAF_WETNESS,
  FIELD_PM1,
  FIELD_PM2_5,
  FIELD_PM4,
  FIELD_PM10,
  FIELD_CO2,
  FIELD_DISTANCE,
  FIELD_LEAK_RAW,
  FIELD_LIGHTNING_DISTANCE,
  FIELD_LIGHTNING_COUNT,
  FIELD_BATTERY_VOLTAGE,
  FIELD_COUNT,
};

struct FieldInfo {
  const char *key;
  uint8_t decimals;
};

inline const FieldInfo &field_info(int field) {
  static const FieldInfo INFO[FIELD_COUNT] = {
      {"temperature", 1},      {"humidity", 0},       {"pressure", 1},     {"wind_speed", 1},
      {"wind_gust", 1},        {"wind_direction", 0}, {"rain", 1},         {"uv_index", 1},
      {"illuminance", 0},      {"moisture", 0},       {"moisture_raw", 0}, {"conductivity", 0},
      {"leaf_wetness", 0},     {"pm1", 1},            {"pm2_5", 1},        {"pm4", 1},
      {"pm10", 1},             {"co2", 0},            {"distance", 0},     {"leak_raw", 0},
      {"lightning_distance", 0}, {"lightning_count", 0}, {"battery_voltage", 2},
  };
  return INFO[field];
}

struct Reading {
  SensorType type{TYPE_WH65};
  uint32_t id{0};
  uint8_t id_digits{6};    // hex digits of the ID
  int8_t channel{-1};      // -1: sensor has no channel
  int8_t battery_low{-1};  // -1: not sent by this sensor
  int8_t raining{-1};      // -1: not sent by this sensor
  float values[FIELD_COUNT];

  Reading() {
    for (float &v : this->values)
      v = NAN;
  }
  float &operator[](Field f) { return this->values[f]; }
};

// CRC-8, polynomial 0x31, initial value 0x00
inline uint8_t crc8(const uint8_t *data, size_t len) {
  uint8_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++)
      crc = (crc & 0x80) ? (uint8_t) ((crc << 1) ^ 0x31) : (uint8_t) (crc << 1);
  }
  return crc;
}

inline uint8_t add_bytes(const uint8_t *data, size_t len) {
  uint8_t sum = 0;
  for (size_t i = 0; i < len; i++)
    sum += data[i];
  return sum;
}

// Usual frame end: CRC over n bytes, then the sum of everything before it
inline bool check(const uint8_t *b, size_t n) { return crc8(b, n) == b[n] && add_bytes(b, n + 1) == b[n + 1]; }

inline int u16(const uint8_t *b) { return b[0] << 8 | b[1]; }
inline uint32_t u24(const uint8_t *b) { return (uint32_t) b[0] << 16 | b[1] << 8 | b[2]; }

// Temperature is always sent as tenths of a degree with an offset of 40 degrees
inline float temp(int raw, int invalid) { return raw == invalid ? NAN : (raw - 400) * 0.1f; }
inline float unless(int raw, int invalid, float scale) { return raw == invalid ? NAN : raw * scale; }

// WS68, WS80, WS85, WS90: low bytes in w[0..2], ninth bits in the flag byte
inline void decode_wind(const uint8_t *w, uint8_t flags, Reading &r) {
  r[FIELD_WIND_SPEED] = unless((flags & 0x10) << 4 | w[0], 0x1FF, 0.1f);
  r[FIELD_WIND_DIRECTION] = unless((flags & 0x20) << 3 | w[1], 0x1FF, 1.0f);
  r[FIELD_WIND_GUST] = unless((flags & 0x40) << 2 | w[2], 0x1FF, 0.1f);
}

// WH41, WH43, WH45, WH46: PM2.5, PM10 and battery bars in four bytes.
// Bars: 1 is low, 5 is full, 6 is external power.
inline void decode_pm(const uint8_t *p, Reading &r) {
  r[FIELD_PM2_5] = ((p[0] & 0x3F) << 8 | p[1]) * 0.1f;
  r[FIELD_PM10] = ((p[2] & 0x3F) << 8 | p[3]) * 0.1f;
  r.battery_low = ((p[0] & 0x40) >> 4 | p[2] >> 6) <= 1;
}

// b must hold FRAME_BYTES bytes, starting directly after the sync word.
// Invalid values and values the sensor does not send are NAN.
inline Result decode(const uint8_t *b, Reading &r) {
  switch (b[0]) {
    case 0x24: {
      if (!check(b, 15))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH65;
      r.id = b[1];
      r.id_digits = 2;
      r.battery_low = (b[3] & 0x08) != 0;
      r[FIELD_TEMPERATURE] = temp((b[3] & 0x07) << 8 | b[4], 0x7FF);
      r[FIELD_HUMIDITY] = unless(b[5], 0xFF, 1.0f);
      r[FIELD_WIND_DIRECTION] = unless(b[2] | (b[3] & 0x80) << 1, 0x1FF, 1.0f);
      r[FIELD_WIND_SPEED] = unless(b[6] | (b[3] & 0x10) << 4, 0x1FF, 0.51f / 8);
      r[FIELD_WIND_GUST] = unless(b[7], 0xFF, 0.51f);
      r[FIELD_RAIN] = u16(b + 8) * 0.254f;
      const int uv = u16(b + 10);
      if (uv != 0xFFFF) {
        static const int LIMITS[] = {432, 851, 1210, 1570, 2017, 2450, 2761, 3100, 3512, 3918, 4277, 4650, 5029};
        int index = 0;
        while (index < 13 && LIMITS[index] < uv)
          index++;
        r[FIELD_UV_INDEX] = index;
      }
      r[FIELD_ILLUMINANCE] = unless(u24(b + 12), 0xFFFFFF, 0.1f);
      return Result::OK;
    }

    case 0x30:
    case 0x37:
      if (!check(b, 5))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH31;
      r.id = b[1];
      r.id_digits = 2;
      r.channel = ((b[2] & 0x70) >> 4) + 1;
      r.battery_low = (b[2] & 0x04) != 0;
      r[FIELD_TEMPERATURE] = temp((b[2] & 0x03) << 8 | b[3], 0x3FF);
      r[FIELD_HUMIDITY] = unless(b[4], 0xFF, 1.0f);
      return Result::OK;

    case 0x34:
    case 0x38: {
      if (!check(b, 7))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WN34;
      r.id = u24(b + 1);
      int raw = (b[4] & 0x0F) << 8 | b[5];
      if (raw & 0x800)
        raw -= 0x1000;
      // Sub type 4 (WN34D, WN38) has no offset
      r[FIELD_TEMPERATURE] = (b[4] >> 4) == 4 ? raw * 0.1f : raw * 0.1f - 40.0f;
      r[FIELD_BATTERY_VOLTAGE] = (b[6] & 0x7F) * 0.02f;
      return Result::OK;
    }

    case 0x35:
      if (!check(b, 9))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WN35;
      r.id = u24(b + 1);
      r[FIELD_LEAF_WETNESS] = b[7];
      r[FIELD_BATTERY_VOLTAGE] = b[8] * 0.02f;
      return Result::OK;

    case 0x40:
      if (!check(b, 7))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH40;
      r.id = u24(b + 1) & 0x0FFFFF;
      r[FIELD_RAIN] = u16(b + 5) * 0.1f;
      r[FIELD_BATTERY_VOLTAGE] = unless(b[4] & 0x1F, 0, 0.1f);
      return Result::OK;

    case 0x20:
      if (!check(b, 8))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WN20;
      r.id = u16(b + 2);
      r[FIELD_RAIN] = u16(b + 5) * 0.1f;
      r[FIELD_BATTERY_VOLTAGE] = b[4] * 0.02f;
      return Result::OK;

    case 0x41:
    case 0x42:
      if (!check(b, 6))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH41;
      r.id = b[1];
      r.id_digits = 2;
      decode_pm(b + 2, r);
      return Result::OK;

    case 0x43:
      if (!check(b, 8))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH43;
      r.id = u24(b + 1);
      decode_pm(b + 4, r);
      return Result::OK;

    case 0x45:
    case 0x46:
      if (!check(b, b[0] == 0x45 ? 13 : 19))
        return Result::BAD_CHECKSUM;
      r.type = b[0] == 0x45 ? TYPE_WH45 : TYPE_WH46;
      r.id = u24(b + 1);
      r[FIELD_TEMPERATURE] = temp((b[4] & 0x07) << 8 | b[5], 0x7FF);
      r[FIELD_HUMIDITY] = unless(b[6], 0xFF, 1.0f);
      decode_pm(b + 7, r);
      r[FIELD_CO2] = u16(b + 11);
      if (r.type == TYPE_WH46) {
        r[FIELD_PM1] = u16(b + 13) * 0.1f;
        r[FIELD_PM4] = u16(b + 15) * 0.1f;
      }
      return Result::OK;

    case 0x51:
      if (!check(b, 12))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH51;
      r.id = u24(b + 1);
      r[FIELD_MOISTURE] = b[6];
      r[FIELD_MOISTURE_RAW] = (b[7] & 0x01) << 8 | b[8];
      r[FIELD_BATTERY_VOLTAGE] = (b[4] & 0x1F) * 0.1f;
      return Result::OK;

    case 0xA2:
      if (!check(b, 22))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH52;
      r.id = u24(b + 1);
      r[FIELD_TEMPERATURE] = temp((b[4] & 0x1F) << 8 | b[5], 0x1FFF);
      r[FIELD_MOISTURE] = b[6];
      r[FIELD_MOISTURE_RAW] = (b[8] & 0xF0) << 4 | b[7];
      r[FIELD_CONDUCTIVITY] = (u24(b + 8) & 0x0FFFFF) / 25.6f;
      r[FIELD_BATTERY_VOLTAGE] = b[20] * 0.02f;
      return Result::OK;

    case 0x54:
      if (!check(b, 17))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_LDS01;
      r.id = u24(b + 1);
      r[FIELD_DISTANCE] = u16(b + 6);
      return Result::OK;

    case 0x55:
      // CRC only, the bytes after it are not a known checksum
      if (crc8(b, 8) != b[8] || b[1] > 0x3F || b[4] > 6)
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH55;
      r.id = u24(b + 1) & 0x0FFFFF;
      r.id_digits = 5;
      r.channel = (b[1] >> 4) + 1;
      r.battery_low = b[4] <= 1;
      r[FIELD_LEAK_RAW] = u16(b + 5);
      return Result::OK;

    case 0x57:
      if (!check(b, 7))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WH57;
      r.id = u24(b + 1) & 0x0FFFFF;
      r.battery_low = (b[4] & 0x06) == 0;
      r[FIELD_LIGHTNING_DISTANCE] = unless(b[5] & 0x3F, 0x3F, 1.0f);
      r[FIELD_LIGHTNING_COUNT] = b[6];
      return Result::OK;

    case 0x68:
      if (!check(b, 14))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WS68;
      r.id = u16(b + 2);
      r[FIELD_ILLUMINANCE] = unless(u16(b + 4), 0xFFFF, 10.0f);
      decode_wind(b + 10, b[7], r);
      r[FIELD_UV_INDEX] = unless(b[13], 0xFF, 0.1f);
      return Result::OK;

    case 0x80:
    case 0x90:
      if (!check(b, b[0] == 0x80 ? 16 : 30))
        return Result::BAD_CHECKSUM;
      r.type = b[0] == 0x80 ? TYPE_WS80 : TYPE_WS90;
      r.id = u24(b + 1);
      r[FIELD_ILLUMINANCE] = unless(u16(b + 4), 0xFFFF, 10.0f);
      r[FIELD_BATTERY_VOLTAGE] = b[6] * 0.02f;
      r[FIELD_TEMPERATURE] = temp((b[7] & 0x03) << 8 | b[8], 0x3FF);
      r[FIELD_HUMIDITY] = unless(b[9], 0xFF, 1.0f);
      decode_wind(b + 10, b[7], r);
      r[FIELD_UV_INDEX] = unless(b[13], 0xFF, 0.1f);
      if (r.type == TYPE_WS90) {
        r[FIELD_PRESSURE] = unless((b[14] & 0x3F) << 8 | b[15], 0x3FFF, 0.1f);
        r[FIELD_RAIN] = u16(b + 19) * 0.1f;
        r.raining = (b[21] >> 6) != 0;
      }
      return Result::OK;

    case 0x85:
      if (!check(b, 26))
        return Result::BAD_CHECKSUM;
      r.type = TYPE_WS85;
      r.id = u24(b + 1);
      r[FIELD_BATTERY_VOLTAGE] = b[4] * 0.02f;
      decode_wind(b + 7, b[5], r);
      r[FIELD_RAIN] = u16(b + 15) * 0.1f;
      r.raining = (b[12] & 0x10) != 0;
      return Result::OK;

    default:
      break;
  }

  // WH25 / WH32B (0xE?) and WH32 (0xD?): the low nibble belongs to the ID.
  // They only have a sum, so the values must be plausible as well.
  const uint8_t family = b[0] >> 4;
  if (family != 0x0D && family != 0x0E)
    return Result::UNKNOWN_FAMILY;
  const int pressure = u16(b + 4);
  if (add_bytes(b, 6) != b[6] || (b[3] > 100 && b[3] != 0xFF))
    return Result::BAD_CHECKSUM;
  if (pressure != 0xFFFF && (family == 0x0D || pressure < 5000 || pressure > 11000))
    return Result::BAD_CHECKSUM;
  r.type = family == 0x0D ? TYPE_WH32 : TYPE_WH25;
  r.id = (b[0] & 0x0F) << 4 | b[1] >> 4;
  r.id_digits = 2;
  r.battery_low = (b[1] & 0x08) != 0;
  r[FIELD_TEMPERATURE] = temp((b[1] & 0x03) << 8 | b[2], 0x3FF);
  r[FIELD_HUMIDITY] = unless(b[3], 0xFF, 1.0f);
  r[FIELD_PRESSURE] = unless(pressure, 0xFFFF, 0.1f);
  return Result::OK;
}

// WH24 sends the same telegram as WH65, only the scale differs
inline void convert_to_wh24(Reading &r) {
  r.type = TYPE_WH24;
  r[FIELD_WIND_SPEED] *= 1.12f / 0.51f;
  r[FIELD_WIND_GUST] *= 1.12f / 0.51f;
  r[FIELD_RAIN] *= 0.3f / 0.254f;
}

}  // namespace ecowitt_decoder
}  // namespace esphome
