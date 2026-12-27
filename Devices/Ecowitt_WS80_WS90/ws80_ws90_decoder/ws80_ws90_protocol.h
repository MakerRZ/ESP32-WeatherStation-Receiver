#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Fine Offset / Ecowitt WS80 and WS90 (Wittboy) protocol.
// Ported from rtl_433, src/devices/fineoffset_ws80.c and fineoffset_ws90.c.
// Copyright (C) 2022 Christian W. Zuckschwerdt <zany@triq.net>
// Protocol description by @davidefa, WS90 changes by John Pochmara <john@zoiedog.com>
// No ESPHome dependencies.
//
// Payload after the sync word 2D D4:
//   WS80 (18 bytes): 80 II II II LL LL BB FF TT HH WW DD GG VV UU UU CC SS
//   WS90 (32 bytes): 90 II II II LL LL BB FF TT HH WW DD GG VV PP PP
//                    R0 R1 R2 RR RR S0 UU UU UU UU UU UU UU ZZ CC SS
// CC is a CRC-8 over all bytes before it, SS the sum of all bytes before it.
// Newer WS90 firmware appends 7 bytes. The first 32 bytes are unchanged.

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace esphome {
namespace ws80_ws90_decoder {

static constexpr uint8_t FAMILY_WS80 = 0x80;
static constexpr uint8_t FAMILY_WS90 = 0x90;
static constexpr size_t FRAME_BYTES_WS80 = 18;
static constexpr size_t FRAME_BYTES_WS90 = 32;

enum class Result { OK, OTHER_FAMILY, TOO_SHORT, BAD_CHECKSUM };

// Invalid or missing values are NAN.
struct Reading {
  bool is_ws90{false};
  uint32_t station_id{0};     // 24 bit
  float battery_voltage{NAN};  // V
  float battery_level{NAN};    // %, 1.4 V to 3.0 V
  float temperature{NAN};      // °C
  float humidity{NAN};         // %
  float wind_direction{NAN};   // °
  float wind_speed{NAN};       // m/s
  float wind_gust{NAN};        // m/s
  float uv_index{NAN};
  float illuminance{NAN};  // lx
  float rain{NAN};         // mm, running total, WS90 only
  float pressure{NAN};     // hPa, only WS90 with barometer
};

// Frame length of a family, 0 if it is neither WS80 nor WS90
inline size_t frame_bytes(uint8_t family) {
  if (family == FAMILY_WS80)
    return FRAME_BYTES_WS80;
  if (family == FAMILY_WS90)
    return FRAME_BYTES_WS90;
  return 0;
}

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

// "size" may be larger than the frame. Everything after the frame is ignored.
inline Result decode(const uint8_t *b, size_t size, Reading &r) {
  const size_t len = size > 0 ? frame_bytes(b[0]) : 0;
  if (len == 0)
    return Result::OTHER_FAMILY;
  if (size < len)
    return Result::TOO_SHORT;

  uint8_t sum = 0;
  for (size_t i = 0; i < len - 1; i++)
    sum += b[i];
  if (crc8(b, len - 2) != b[len - 2] || sum != b[len - 1])
    return Result::BAD_CHECKSUM;

  // Bytes 0 to 13 are the same for both models
  const int light = b[4] << 8 | b[5];
  const int battery_mv = b[6] * 20;
  const int temperature = (b[7] & 0x03) << 8 | b[8];
  const int wind = (b[7] & 0x10) << 4 | b[10];
  const int direction = (b[7] & 0x20) << 3 | b[11];
  const int gust = (b[7] & 0x40) << 2 | b[12];

  r.is_ws90 = b[0] == FAMILY_WS90;
  r.station_id = (uint32_t) b[1] << 16 | (uint32_t) b[2] << 8 | b[3];
  r.battery_voltage = battery_mv * 0.001f;
  int level = battery_mv < 1400 ? 0 : (battery_mv - 1400) / 16;
  r.battery_level = level > 100 ? 100 : level;
  if (temperature != 0x3FF)
    r.temperature = (temperature - 400) * 0.1f;
  if (b[9] != 0xFF)
    r.humidity = b[9];
  if (direction != 0x1FF)
    r.wind_direction = direction;
  if (wind != 0x1FF)
    r.wind_speed = wind * 0.1f;
  if (gust != 0x1FF)
    r.wind_gust = gust * 0.1f;
  if (b[13] != 0xFF)
    r.uv_index = b[13] * 0.1f;
  if (light != 0xFFFF)
    r.illuminance = light * 10.0f;

  if (r.is_ws90) {
    const int pressure = (b[14] & 0x3F) << 8 | b[15];
    if (pressure != 0x3FFF)
      r.pressure = pressure * 0.1f;
    r.rain = (b[19] << 8 | b[20]) * 0.1f;
  }
  return Result::OK;
}

}  // namespace ws80_ws90_decoder
}  // namespace esphome
