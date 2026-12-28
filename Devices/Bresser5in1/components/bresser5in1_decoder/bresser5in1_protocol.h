#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Bresser 5-in-1 weather station protocol, no ESPHome dependencies.
// Ported from rtl_433, src/devices/bresser_5in1.c, and modified
//   https://github.com/merbanan/rtl_433
//   Copyright (C) 2018 Daniel Krueger
//   Copyright (C) 2019 Christian W. Zuckschwerdt <zany@triq.net>
//
// Payload after the sync word 2D D4, 26 bytes:
//   Bytes 0-12 are the inverted copy of bytes 13-25.
//   Byte 13 is the number of bits set in bytes 14-25.
//   Bytes 14-25: station ID, type, wind, temperature, humidity, rain, battery

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace esphome {
namespace bresser5in1_decoder {

static constexpr size_t FRAME_BYTES = 26;

enum class Result { OK, BAD_CHECKSUM };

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
};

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
  // Bytes 0-12 are the inverted copy of bytes 13-25, and byte 13 counts the
  // bits set in bytes 14-25.
  int bits_set = 0;
  for (int i = 0; i < 13; i++) {
    if ((b[i] ^ b[i + 13]) != 0xFF)
      return Result::BAD_CHECKSUM;
    if (i > 0)
      bits_set += __builtin_popcount(b[i + 13]);
  }
  if (bits_set != b[13])
    return Result::BAD_CHECKSUM;

  r.station_id = b[14];
  r.type = b[15] & 0x7F;
  // The professional rain gauge uses the same frame without wind and humidity.
  const bool rain_gauge = r.type >= 0x39 && r.type <= 0x3B;

  // The digits are sent out of order; 0xF marks an error.
  const int32_t temp_low = bcd(b, 40, 2);
  const int32_t temp_high = bcd(b, 43, 1);
  if (temp_low >= 0 && temp_high >= 0) {
    const float temperature = (temp_high * 100 + temp_low) * 0.1f;
    r.temperature = (b[25] & 0x0F) ? -temperature : temperature;
  }

  const int32_t rain_low = bcd(b, 46, 2);
  const int32_t rain_high = bcd(b, 48, 2);
  if (rain_low >= 0 && rain_high >= 0)
    r.rain = (rain_high * 100 + rain_low) * (rain_gauge ? 0.25f : 0.1f);

  if (!rain_gauge) {
    r.humidity = scaled(bcd(b, 44, 2), 1.0f);
    // Gust is plain binary, average wind is BCD.
    r.wind_gust = (((b[17] & 0x0F) << 8) | b[16]) * 0.1f;
    const int32_t wind_low = bcd(b, 36, 2);
    const int32_t wind_high = bcd(b, 39, 1);
    if (wind_low >= 0 && wind_high >= 0)
      r.wind_speed = (wind_high * 100 + wind_low) * 0.1f;
    r.wind_direction = (b[17] >> 4) * 22.5f;
  }

  r.battery_low = (b[25] & 0x80) != 0;
  return Result::OK;
}

}  // namespace bresser5in1_decoder
}  // namespace esphome
