#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Bresser 5-in-1, 6-in-1 and 7-in-1 weather station protocols.
//
// Pure protocol code without any ESPHome dependency. Ported from the rtl_433
// decoders bresser_5in1.c, bresser_6in1.c and bresser_7in1.c, and modified
//   https://github.com/merbanan/rtl_433 (GPL-2.0-or-later)
//   Copyright (C) 2018 Daniel Krueger
//   Copyright (C) 2019 Christian W. Zuckschwerdt <zany@triq.net>
//
// All three protocols share the radio settings and the sync word 2D D4. They
// are told apart by their checksums.

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace esphome {
namespace bressermulti_decoder {

// Bytes after the sync word. The 5-in-1 frame is the longest of the three.
static const size_t FRAME_BYTES = 26;

enum class Protocol : uint8_t { NONE, BRESSER_5IN1, BRESSER_6IN1, BRESSER_7IN1 };

// Values that a frame does not contain stay NAN.
struct Reading {
  Protocol protocol{Protocol::NONE};
  uint32_t station_id{0};
  uint8_t type{0};
  // False for devices that share a protocol but are not weather stations,
  // such as pool, soil or air quality sensors.
  bool weather{false};

  float temperature{NAN};
  float humidity{NAN};
  float rain{NAN};
  float wind_speed{NAN};
  float wind_gust{NAN};
  float wind_direction{NAN};
  float uv_index{NAN};
  float illuminance{NAN};

  bool has_battery{false};
  bool battery_low{false};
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

inline bool decode_5in1(const uint8_t *b, Reading &r) {
  // Bytes 0-12 are the inverted copy of bytes 13-25, and byte 13 counts the
  // bits set in bytes 14-25.
  int bits_set = 0;
  for (int i = 0; i < 13; i++) {
    if ((b[i] ^ b[i + 13]) != 0xFF)
      return false;
    if (i > 0)
      bits_set += __builtin_popcount(b[i + 13]);
  }
  if (bits_set != b[13])
    return false;

  r.protocol = Protocol::BRESSER_5IN1;
  r.station_id = b[14];
  r.type = b[15] & 0x7F;
  r.weather = true;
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

  r.has_battery = true;
  r.battery_low = (b[25] & 0x80) != 0;
  return true;
}

inline bool decode_6in1(const uint8_t *b, Reading &r) {
  uint8_t sum = 0;
  for (int i = 2; i < 18; i++)
    sum += b[i];
  if (sum != 0xFF)
    return false;
  if (lfsr_digest16(&b[2], 15, 0x5412) != ((uint16_t(b[0]) << 8) | b[1]))
    return false;

  r.protocol = Protocol::BRESSER_6IN1;
  r.station_id = (uint32_t(b[2]) << 24) | (uint32_t(b[3]) << 16) | (uint32_t(b[4]) << 8) | b[5];
  r.type = b[6] >> 4;
  r.weather = r.type == 1;
  if (!r.weather)
    return true;

  // Wind, rain and UV are sent inverted, temperature and humidity are not.
  uint8_t inv[18];
  for (int i = 0; i < 18; i++)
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
    return true;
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
  return true;
}

inline bool decode_7in1(const uint8_t *b, Reading &r) {
  // Everything except the sensor type is whitened with 0xAA.
  uint8_t m[25];
  for (int i = 0; i < 25; i++)
    m[i] = b[i] ^ 0xAA;
  const uint16_t received = (uint16_t(m[0]) << 8) | m[1];
  if ((received ^ lfsr_digest16(&m[2], 23, 0xBA95)) != 0x6DF1)
    return false;

  r.protocol = Protocol::BRESSER_7IN1;
  r.station_id = (uint32_t(m[2]) << 8) | m[3];
  r.type = b[6] >> 4;
  // 1 = 7-in-1, 12 = 3-in-1, 13 = 8-in-1
  r.weather = r.type == 1 || r.type == 12 || r.type == 13;
  if (!r.weather)
    return true;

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

  r.has_battery = true;
  r.battery_low = (m[15] & 0x06) == 0x06;
  return true;
}

// `b` must hold FRAME_BYTES bytes. Returns false if no checksum matches.
inline bool decode(const uint8_t *b, Reading &r) {
  return decode_6in1(b, r) || decode_5in1(b, r) || decode_7in1(b, r);
}

}  // namespace bressermulti_decoder
}  // namespace esphome
