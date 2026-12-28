#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Bresser 6-in-1 weather station protocol, no ESPHome dependencies.
// Ported from rtl_433, src/devices/bresser_6in1.c
// Copyright (C) 2019 Christian W. Zuckschwerdt <zany@triq.net>
//
// Payload after the sync word 2D D4, 18 bytes, one letter per hex digit:
//   DDDD IIIIIIII T C GGG AAA WWW .  and then one of
//   temperature telegram: TTT S HH UUU 0 KK
//   rain telegram:        RRRRRR   ... 1 KK
//
//   D digest    I station ID   T sensor type   C startup flag and channel
//   G gust      A average wind: digits 1 and 2 follow in byte 9, digit 3 in byte 8
//   W direction S sign (bit 3) and battery good (bit 1)
//   K checksum
// All values are decimal digits. Gust, average wind, UV and rain are inverted.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace bresser {

static constexpr size_t FRAME_BYTES = 18;
static constexpr uint8_t SENSOR_TYPE_WEATHER_STATION = 1;

enum class Result { OK, TOO_SHORT, BAD_DIGEST, BAD_CHECKSUM, OTHER_SENSOR };

// Values that are invalid or not part of the telegram are NAN.
struct Reading {
  uint32_t station_id{0};
  int8_t battery_low{-1};      // -1: not part of this telegram
  float temperature{NAN};      // °C
  float humidity{NAN};         // %
  float wind_speed{NAN};       // m/s
  float wind_gust{NAN};        // m/s
  float wind_direction{NAN};   // °
  float uv_index{NAN};
  float rain{NAN};             // mm, running total
};

// LFSR-16 digest, generator 0x8810, key 0x5412
inline uint16_t digest16(const uint8_t *data, size_t len) {
  uint16_t sum = 0;
  uint16_t key = 0x5412;
  for (size_t bit = 0; bit < len * 8; bit++) {
    if (data[bit / 8] & (0x80 >> (bit % 8)))
      sum ^= key;
    key = (key >> 1) ^ ((key & 1) ? 0x8810 : 0);
  }
  return sum;
}

// Reads "count" decimal digits from the lowest hex digits of "value".
// Returns "scale" times the number, or NAN if one of them is not a decimal digit.
inline float digits(uint32_t value, int count, float scale) {
  int number = 0;
  for (int shift = (count - 1) * 4; shift >= 0; shift -= 4) {
    const int digit = (value >> shift) & 0x0F;
    if (digit > 9)
      return NAN;
    number = number * 10 + digit;
  }
  return number * scale;
}

// The first FRAME_BYTES bytes are decoded, everything after them is ignored.
inline Result decode(const std::vector<uint8_t> &b, Reading &r) {
  if (b.size() < FRAME_BYTES)
    return Result::TOO_SHORT;
  if (digest16(&b[2], 15) != (b[0] << 8 | b[1]))
    return Result::BAD_DIGEST;
  uint8_t sum = 0;
  for (size_t i = 2; i < FRAME_BYTES; i++)
    sum += b[i];
  if (sum != 0xFF)
    return Result::BAD_CHECKSUM;
  // Room, pool and soil sensors use the same telegram
  if (b[6] >> 4 != SENSOR_TYPE_WEATHER_STATION)
    return Result::OTHER_SENSOR;

  r.station_id = (uint32_t) b[2] << 24 | (uint32_t) b[3] << 16 | (uint32_t) b[4] << 8 | b[5];

  // Wind is part of every telegram
  const uint32_t wind = ~((uint32_t) b[7] << 16 | (uint32_t) b[8] << 8 | b[9]);
  r.wind_gust = digits(wind >> 12, 3, 0.1f);
  r.wind_speed = digits((wind & 0xFF) << 4 | (wind >> 8 & 0x0F), 3, 0.1f);
  r.wind_direction = digits(b[10] << 4 | b[11] >> 4, 3, 1.0f);

  // Rain takes the place of temperature, battery and humidity
  if (b[16] & 0x01) {
    r.rain = digits(~((uint32_t) b[12] << 16 | (uint32_t) b[13] << 8 | b[14]), 6, 0.1f);
    return Result::OK;
  }

  r.battery_low = (b[13] & 0x02) == 0;
  r.humidity = digits(b[14], 2, 1.0f);

  // Below zero the station sends 1000 minus the value. The 3-in-1 wind gauge
  // PN 7002531 sends the plain value instead, which would give less than -50 °C.
  const float tenths = digits(b[12] << 4 | b[13] >> 4, 3, 1.0f);
  if (!(b[13] & 0x08)) {
    r.temperature = tenths * 0.1f;
  } else {
    r.temperature = (tenths < 500 ? -tenths : tenths - 1000) * 0.1f;
  }

  if ((b[16] & 0x0F) == 0)
    r.uv_index = digits(~((uint32_t) b[15] << 4 | b[16] >> 4), 3, 0.1f);
  return Result::OK;
}

}  // namespace bresser
