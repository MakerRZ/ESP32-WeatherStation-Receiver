#pragma once
// Davis Vantage Pro2 (Plus) radio protocol, EU band 868 MHz.
// Has no ESPHome dependencies on purpose, so it can be tested on a PC.

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace davis {

static constexpr size_t PACKET_LEN = 10;  // 6 data bytes, 2 CRC, 2 repeater bytes (otherwise FF FF)

// Measured EU channels in hop order (source: kobuki/VPTools)
static constexpr uint8_t NUM_CHANNELS = 5;
static constexpr float CHANNELS_HZ[NUM_CHANNELS] = {868059900.0f, 868300200.0f, 868540500.0f, 868180050.0f,
                                                    868420350.0f};

static constexpr float MPH_TO_KMH = 1.609344f;

inline uint8_t reverse_bits(uint8_t b) {
  b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
  b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
  b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
  return b;
}

inline uint16_t crc16(const uint8_t *data, size_t len, uint16_t crc = 0) {
  while (len--) {
    crc ^= static_cast<uint16_t>(*data++) << 8;
    for (int i = 0; i < 8; i++)
      crc = (crc & 0x8000) ? static_cast<uint16_t>(crc << 1 ^ 0x1021) : static_cast<uint16_t>(crc << 1);
  }
  return crc;
}

// Expects bytes with the bit order already corrected
inline bool crc_ok(const uint8_t *p) {
  const uint16_t expected = p[6] << 8 | p[7];
  uint16_t crc = crc16(p, 6);
  if (crc == expected)
    return true;
  // Via a repeater: bytes 8 and 9 are part of the checksum
  return !(p[8] == 0xFF && p[9] == 0xFF) && crc16(p + 8, 2, crc) == expected;
}

struct Reading {
  uint8_t id;    // 1-8, as set by DIP switch / shown on the console
  uint8_t type;  // upper nibble of byte 0
  bool battery_low;
  float wind_speed;                  // km/h, in every packet
  float wind_direction = NAN;        // degrees, in every packet
  float temperature = NAN;           // °C
  float humidity = NAN;              // %
  float wind_gust = NAN;             // km/h, maximum of the last 10 minutes
  float uv_index = NAN;
  float solar_radiation = NAN;       // W/m²
  float seconds_between_tips = NAN;  // 0 = no rain
  int rain_count = -1;               // 0-127, wraps around
};

inline float thermistor_celsius(uint16_t raw) {
  // Older ISS with analog sensor (Steinhart-Hart)
  const float kohm = 18.81099f / (1.0f / raw - 0.0009988027f) / 1000.0f;
  return kohm > 0 ? 1.0f / (0.002783573f + 0.0002509406f * std::log(kohm)) - 273.0f : NAN;
}

inline Reading decode(const uint8_t *p) {
  Reading r;
  r.id = (p[0] & 0x07) + 1;
  r.battery_low = p[0] & 0x08;
  r.type = p[0] >> 4;

  r.wind_speed = p[1] * MPH_TO_KMH;
  if (p[2] == 0) {
    // Dead zone at north; together with wind speed 0 it means "no value"
    r.wind_direction = p[1] == 0 ? NAN : 5.0f;
  } else if (p[2] == 255) {
    r.wind_direction = 355.0f;
  } else {
    r.wind_direction = 9.0f + (p[2] - 1) * 342.0f / 253.0f;
  }

  const uint16_t raw10 = p[3] << 2 | p[4] >> 6;
  const bool digital = p[4] & 0x08;

  switch (r.type) {
    case 0x4:
      if (raw10 != 0x3FF)
        r.uv_index = raw10 / 50.0f;
      break;
    case 0x5: {
      const uint16_t raw = (p[4] & 0x30) << 4 | p[3];
      if (raw == 0x3FF) {
        r.seconds_between_tips = 0;
      } else if (raw != 0) {
        r.seconds_between_tips = (p[4] & 0x40) ? raw : raw / 16.0f;
      }
      break;
    }
    case 0x6:
      if (raw10 < 0x3FE)
        r.solar_radiation = raw10 * 1.757936f;
      break;
    case 0x8: {
      const uint16_t raw = p[3] << 4 | p[4] >> 4;
      if (raw == 0xFFC)
        break;  // no sensor
      if (digital) {
        const int16_t tenth_f = raw & 0x800 ? static_cast<int16_t>(raw) - 0x1000 : raw;
        r.temperature = (tenth_f / 10.0f - 32.0f) / 1.8f;
      } else if (raw >> 2) {
        r.temperature = thermistor_celsius(raw >> 2);
      }
      break;
    }
    case 0x9:
      r.wind_gust = p[3] * MPH_TO_KMH;
      break;
    case 0xA: {
      const uint16_t raw = (p[4] >> 4) << 8 | p[3];
      if (raw != 0) {
        const float value = digital ? raw / 10.0f : raw * -0.301f + 710.23f;
        r.humidity = value < 0 ? 0 : value > 100 ? 100 : value;
      }
      break;
    }
    case 0xE:
      if (!(p[3] & 0x80))
        r.rain_count = p[3];
      break;
    default:
      break;
  }
  return r;
}

// Frequency hopping. The transmitter changes channel after every packet,
// its interval depends on the ID: (40 + ID) / 16 seconds.
class Hopper {
 public:
  static constexpr uint32_t LATE_MS = 120;        // keep waiting this long after the due time
  static constexpr uint32_t EARLY_MS = 200;       // packets this early belong to another station
  static constexpr uint8_t MAX_MISSED = 25;       // then search again (about 1 minute)
  static constexpr uint32_t SEARCH_STEP_MS = 33000;  // about two hop cycles per search channel

  explicit Hopper(uint8_t id = 1) { this->set_id(id); }
  void set_id(uint8_t id) { this->interval_us_ = (40 + id) * 62500UL; }
  void start(uint32_t now) { this->search_(now); }

  uint8_t channel() const { return this->channel_; }
  bool tracking() const { return this->tracking_; }
  uint8_t missed() const { return this->missed_; }
  uint32_t received_total() const { return this->received_; }
  uint32_t expected_total() const { return this->expected_; }

  // Valid packet with our ID. false = does not fit the schedule (another station).
  bool on_packet(uint32_t now) {
    if (this->tracking_) {
      const int32_t early = static_cast<int32_t>(this->due_() - now);
      if (early > static_cast<int32_t>(EARLY_MS))
        return false;
    }
    this->tracking_ = true;
    this->missed_ = 0;
    this->received_++;
    this->expected_++;
    this->anchor_ = now;
    this->next_channel_();
    return true;
  }

  // Call regularly. true = channel has changed.
  bool poll(uint32_t now) {
    if (!this->tracking_) {
      if (now - this->search_since_ < SEARCH_STEP_MS)
        return false;
      this->next_channel_();
      this->search_since_ = now;
      return true;
    }
    if (static_cast<int32_t>(now - this->due_()) < static_cast<int32_t>(LATE_MS))
      return false;
    this->missed_++;
    this->expected_++;
    this->next_channel_();
    if (this->missed_ >= MAX_MISSED)
      this->search_(now);
    return true;
  }

 protected:
  // Counted from the last real reception so rounding errors do not add up
  uint32_t due_() const {
    return this->anchor_ + static_cast<uint32_t>(static_cast<uint64_t>(this->interval_us_) * (this->missed_ + 1) / 1000);
  }
  void next_channel_() { this->channel_ = (this->channel_ + 1) % NUM_CHANNELS; }
  void search_(uint32_t now) {
    this->tracking_ = false;
    this->missed_ = 0;
    this->search_since_ = now;
  }

  uint32_t interval_us_;
  uint32_t anchor_{0};
  uint32_t search_since_{0};
  uint32_t received_{0};
  uint32_t expected_{0};
  uint8_t channel_{0};
  uint8_t missed_{0};
  bool tracking_{false};
};

}  // namespace davis
