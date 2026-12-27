#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Fine Offset WH1080 / WH3080 protocol, OOK and FSK version.
// Ported from rtl_433, src/devices/fineoffset_wh1080.c. No ESPHome dependencies.
//
// Telegram without the preamble (OOK: 7 or 8 one bits, FSK: sync word 2D D4):
//   weather  AI IT TT HH WW GG ?R RR BD CC    A = type 0xA, I = ID, B = battery, D = direction
//   time     BI IS hh mm ss YY MM DD ?? CC    B = type 0xB, S = 0xA for DCF77, BCD digits
//   light    7I IU SS LL LL LL CC             7 = type 0x7, U = UV index, S = 0x55 if OK (WH3080)

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace esphome {
namespace wh1080_decoder {

static constexpr size_t FRAME_BYTES = 10;       // weather and time
static constexpr size_t LIGHT_FRAME_BYTES = 7;  // UV and light, WH3080 only

enum class Type { NONE, WEATHER, TIME, LIGHT };

// Invalid values are NAN.
struct Reading {
  Type type{Type::NONE};
  uint8_t station_id{0};  // the light sensor of the WH3080 has its own ID
  // Type::WEATHER
  bool battery_low{false};
  float temperature{NAN};     // °C
  float humidity{NAN};        // %
  float wind_direction{NAN};  // °, 16 steps
  float wind_speed{NAN};      // m/s
  float wind_gust{NAN};       // m/s
  float rain{NAN};            // mm, running total
  // Type::LIGHT
  float uv_index{NAN};
  float illuminance{NAN};  // lx
  // Type::TIME
  bool dcf77{false};
  int year{0}, month{0}, day{0}, hour{0}, minute{0}, second{0};
};

// CRC-8, polynomial 0x31, initial value 0x00. The result is 0 if the last byte is the matching CRC.
inline uint8_t crc8(const uint8_t *data, size_t len) {
  uint8_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++)
      crc = (crc & 0x80) ? (uint8_t) ((crc << 1) ^ 0x31) : (uint8_t) (crc << 1);
  }
  return crc;
}

inline int bcd(uint8_t value) { return (value >> 4) * 10 + (value & 0x0F); }

// Checks and decodes one telegram. Returns false if it is damaged or from another device.
inline bool decode(const uint8_t *b, size_t len, bool fsk, Reading &r) {
  r = Reading();
  const uint8_t kind = len > 0 ? b[0] >> 4 : 0;
  const size_t needed = kind == 0x7 ? LIGHT_FRAME_BYTES : FRAME_BYTES;
  if ((kind != 0xA && kind != 0xB && kind != 0x7) || len < needed || crc8(b, needed) != 0)
    return false;

  r.station_id = (uint8_t) (b[0] << 4 | b[1] >> 4);

  if (kind == 0x7) {
    if (b[2] == 0x55) {
      r.uv_index = b[1] & 0x0F;
      r.illuminance = ((uint32_t) b[3] << 16 | (uint32_t) b[4] << 8 | b[5]) * 0.1f;
    }
    r.type = Type::LIGHT;
    return true;
  }

  if (kind == 0xB) {
    r.dcf77 = (b[1] & 0x0F) == 0x0A;
    r.hour = bcd(b[2] & 0x3F);
    r.minute = bcd(b[3]);
    r.second = bcd(b[4]);
    r.year = 2000 + bcd(b[5]);
    r.month = bcd(b[6] & 0x1F);
    r.day = bcd(b[7]);
    if (r.hour > 23 || r.minute > 59 || r.second > 60 || r.month < 1 || r.month > 12 || r.day < 1 || r.day > 31)
      return false;
    r.type = Type::TIME;
    return true;
  }

  if (b[3] > 100 && b[3] != 0xFF)  // the CRC alone lets 1 of 256 noise packets pass
    return false;

  if (fsk) {
    // Sign bit and magnitude
    const int raw = (b[1] & 0x07) << 8 | b[2];
    if (raw != 0x7FF)
      r.temperature = ((b[1] & 0x08) ? -raw : raw) * 0.1f;
  } else {
    // 10 bits, offset 40 °C
    const int raw = (b[1] & 0x03) << 8 | b[2];
    if (raw != 0x3FF)
      r.temperature = (raw - 400) * 0.1f;
  }
  if (b[3] != 0xFF)
    r.humidity = b[3];
  if (b[4] != 0xFF)
    r.wind_speed = b[4] * 0.34f;
  if (b[5] != 0xFF)
    r.wind_gust = b[5] * 0.34f;
  r.rain = ((b[6] & 0x0F) << 8 | b[7]) * 0.3f;
  r.battery_low = (b[8] >> 4) == 1;
  r.wind_direction = (b[8] & 0x0F) * 22.5f;
  r.type = Type::WEATHER;
  return true;
}

// Finds OOK telegrams in a stream of pulses. Pulse 544 us = 1, pulse 1524 us = 0, pause 1036 us.
// Any other length starts over, so noise before the telegram does no harm.
class PulseDecoder {
 public:
  void reset() { this->bits_ = 0; }
  // Number of consecutive valid bits so far
  uint16_t bits() const { return this->bits_; }
  const uint8_t *frame() const { return this->frame_; }
  size_t frame_length() const { return this->frame_length_; }

  // Positive: carrier on, negative: carrier off, in microseconds. Returns true when a telegram is complete.
  bool feed(int32_t us, Reading &r) {
    if (us < 0) {
      if (us > -650 || us < -1450)
        this->reset();
      return false;
    }
    if (us >= 300 && us <= 900) {
      this->push_(1);
    } else if (us >= 1150 && us <= 1900) {
      this->push_(0);
    } else {
      this->reset();
      return false;
    }
    return this->check_(FRAME_BYTES, r) || this->check_(LIGHT_FRAME_BYTES, r);
  }

 protected:
  static constexpr size_t REGISTER_BYTES = FRAME_BYTES + 1;
  static constexpr int PREAMBLE_BITS = 6;  // 7 or 8 are sent, the first ones often get lost

  void push_(uint8_t bit) {
    for (size_t i = 0; i + 1 < REGISTER_BYTES; i++)
      this->register_[i] = (uint8_t) (this->register_[i] << 1 | this->register_[i + 1] >> 7);
    this->register_[REGISTER_BYTES - 1] = (uint8_t) (this->register_[REGISTER_BYTES - 1] << 1 | bit);
    if (this->bits_ < UINT16_MAX)
      this->bits_++;
  }

  bool check_(size_t len, Reading &r) {
    if (this->bits_ < len * 8 + PREAMBLE_BITS)
      return false;
    const uint8_t *start = this->register_ + REGISTER_BYTES - len;
    if ((start[-1] & 0x3F) != 0x3F || ((start[0] >> 4) == 0x7) != (len == LIGHT_FRAME_BYTES))
      return false;
    if (!decode(start, len, false, r))
      return false;
    memcpy(this->frame_, start, len);
    this->frame_length_ = len;
    this->reset();
    return true;
  }

  uint8_t register_[REGISTER_BYTES]{};
  uint8_t frame_[FRAME_BYTES]{};
  size_t frame_length_{0};
  uint16_t bits_{0};
};

}  // namespace wh1080_decoder
}  // namespace esphome
