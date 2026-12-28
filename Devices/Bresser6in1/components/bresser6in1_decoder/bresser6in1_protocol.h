#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Bresser 6-in-1 weather station protocol, no ESPHome dependencies.
// Ported from rtl_433, src/devices/bresser_6in1.c, and modified
//   https://github.com/merbanan/rtl_433
//   Copyright (C) 2019 Christian W. Zuckschwerdt <zany@triq.net>
//
// Payload after the sync word 2D D4, 18 bytes:
//   Digest, station ID, type and wind are part of every telegram. Temperature,
//   humidity and battery take turns with the rain total.

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace esphome {
namespace bresser6in1_decoder {

static constexpr size_t FRAME_BYTES = 18;

enum class Result { OK, BAD_CHECKSUM, OTHER_SENSOR };

// Values that are invalid or not part of the telegram stay NAN.
struct Reading {
  uint32_t station_id{0};
  uint8_t type{0};
  // Rain telegrams do not contain the battery state
  bool has_battery{false};
  bool battery_low{false};
  float temperature{NAN};  // °C
  float humidity{NAN};  // %
  float wind_speed{NAN};  // m/s
  float wind_gust{NAN};  // m/s
  float wind_direction{NAN};  // °
  float rain{NAN};  // mm, running total
  float uv_index{NAN};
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
  uint8_t sum = 0;
  for (size_t i = 2; i < FRAME_BYTES; i++)
    sum += b[i];
  if (sum != 0xFF)
    return Result::BAD_CHECKSUM;
  if (lfsr_digest16(&b[2], 15, 0x5412) != ((uint16_t(b[0]) << 8) | b[1]))
    return Result::BAD_CHECKSUM;

  r.station_id = (uint32_t(b[2]) << 24) | (uint32_t(b[3]) << 16) | (uint32_t(b[4]) << 8) | b[5];
  r.type = b[6] >> 4;
  // Room, pool and soil sensors use the same telegram
  if (r.type != 1)
    return Result::OTHER_SENSOR;

  // Wind, rain and UV are sent inverted, temperature and humidity are not.
  uint8_t inv[FRAME_BYTES];
  for (size_t i = 0; i < FRAME_BYTES; i++)
    inv[i] = b[i] ^ 0xFF;

  const int32_t gust = bcd(inv, 14, 3);
  const int32_t wind_high = bcd(inv, 18, 2);
  const int32_t wind_low = bcd(inv, 17, 1);
  if (gust >= 0 && wind_high >= 0 && wind_low >= 0) {
    r.wind_gust = gust * 0.1f;
    r.wind_speed = (wind_high * 10 + wind_low) * 0.1f;
    r.wind_direction = scaled(bcd(b, 20, 3), 1.0f);
  }

  // Temperature and rain take turns in the same bytes.
  if (b[16] & 0x01) {
    r.rain = scaled(bcd(inv, 24, 6), 0.1f);
    return Result::OK;
  }

  const int32_t temp = bcd(b, 24, 3);
  if (temp >= 0) {
    r.temperature = ((b[13] & 0x08) ? temp - 1000 : temp) * 0.1f;
    // The 3-in-1 wind gauge sends negative values as sign and magnitude.
    if (r.temperature < -50.0f)
      r.temperature = temp * -0.1f;
  }
  r.humidity = scaled(bcd(b, 28, 2), 1.0f);
  if ((b[16] & 0x0F) == 0)
    r.uv_index = scaled(bcd(inv, 30, 3), 0.1f);

  // In rain frames this bit belongs to the rain total.
  r.has_battery = true;
  r.battery_low = (b[13] & 0x02) == 0;
  return Result::OK;
}

}  // namespace bresser6in1_decoder
}  // namespace esphome
