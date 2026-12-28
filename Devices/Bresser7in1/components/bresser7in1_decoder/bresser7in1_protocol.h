#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Bresser 7-in-1 weather station protocol, no ESPHome dependencies.
// Ported from rtl_433, src/devices/bresser_7in1.c, and modified
//   https://github.com/merbanan/rtl_433
//   Copyright (C) 2019 Christian W. Zuckschwerdt <zany@triq.net>
//
// Payload after the sync word 2D D4, 25 bytes:
//   Digest, station ID, wind, type, rain, temperature, humidity, light, UV index
//   Everything except the sensor type is whitened with 0xAA.

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace esphome {
namespace bresser7in1_decoder {

static constexpr size_t FRAME_BYTES = 25;

enum class Result { OK, BAD_CHECKSUM, OTHER_SENSOR };

// Values that are invalid or not part of the telegram stay NAN.
struct Reading {
  uint32_t station_id{0};
  uint8_t type{0};
  bool battery_low{false};
  float temperature{NAN};  // °C
  float humidity{NAN};  // %
  float wind_speed{NAN};  // m/s
  float wind_gust{NAN};  // m/s
  float wind_direction{NAN};  // °
  float rain{NAN};  // mm, running total
  float uv_index{NAN};
  float illuminance{NAN};  // lx
};

// LFSR-16 digest with generator 0x8810.
inline uint16_t lfsr_digest16(const uint8_t *data, int len, uint16_t key) {
  uint16_t sum = 0;
  for (int k = 0; k < len; k++) {
    for (int bit = 7; bit >= 0; bit--) {
      if ((data[k] >> bit) & 1)
        sum ^= key;
      key = (key & 1) ? ((key >> 1) ^ 0x8810) : (key >> 1);
    }
  }
  return sum;
}

// Reads `count` BCD digits starting at nibble `pos`; -1 if a digit is invalid.
inline int32_t bcd(const uint8_t *data, int pos, int count) {
  int32_t value = 0;
  for (int n = pos; n < pos + count; n++) {
    const uint8_t digit = (n & 1) ? (data[n / 2] & 0x0F) : (data[n / 2] >> 4);
    if (digit > 9)
      return -1;
    value = value * 10 + digit;
  }
  return value;
}

inline float scaled(int32_t raw, float scale) { return raw < 0 ? NAN : raw * scale; }

// "b" must hold FRAME_BYTES bytes.
inline Result decode(const uint8_t *b, Reading &r) {
  // Everything except the sensor type is whitened with 0xAA.
  uint8_t m[FRAME_BYTES];
  for (size_t i = 0; i < FRAME_BYTES; i++)
    m[i] = b[i] ^ 0xAA;
  const uint16_t received = (uint16_t(m[0]) << 8) | m[1];
  if ((received ^ lfsr_digest16(&m[2], 23, 0xBA95)) != 0x6DF1)
    return Result::BAD_CHECKSUM;

  r.station_id = (uint32_t(m[2]) << 8) | m[3];
  r.type = b[6] >> 4;
  // 1 = 7-in-1, 12 = 3-in-1, 13 = 8-in-1
  // Air quality sensors use the same telegram
  if (r.type != 1 && r.type != 12 && r.type != 13)
    return Result::OTHER_SENSOR;

  const int32_t temp = bcd(m, 28, 3);
  if (temp >= 0)
    r.temperature = (temp > 600 ? temp - 1000 : temp) * 0.1f;
  r.humidity = scaled(bcd(m, 32, 2), 1.0f);
  r.rain = scaled(bcd(m, 20, 6), 0.1f);

  // The 3-in-1 sensor has neither wind nor light.
  if (r.type != 12) {
    r.wind_direction = scaled(bcd(m, 8, 3), 1.0f);
    r.wind_gust = scaled(bcd(m, 14, 3), 0.1f);
    r.wind_speed = scaled(bcd(m, 17, 3), 0.1f);
    r.illuminance = scaled(bcd(m, 34, 6), 1.0f);
    r.uv_index = scaled(bcd(m, 40, 3), 0.1f);
  }

  r.battery_low = (m[15] & 0x06) == 0x06;
  return Result::OK;
}

}  // namespace bresser7in1_decoder
}  // namespace esphome
