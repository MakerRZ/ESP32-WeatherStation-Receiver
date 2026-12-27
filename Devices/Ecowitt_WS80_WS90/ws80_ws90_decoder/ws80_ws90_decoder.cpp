// SPDX-License-Identifier: GPL-2.0-or-later
#include "ws80_ws90_decoder.h"

#include <cinttypes>
#include <cmath>

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

// format_hex_pretty moved to this header in newer ESPHome versions
#if __has_include("esphome/core/alloc_helpers.h")
#include "esphome/core/alloc_helpers.h"
#endif

namespace esphome {
namespace ws80_ws90_decoder {

static const char *const TAG = "ws80_ws90";

static void publish_value(sensor::Sensor *s, float value) {
  if (s != nullptr && !std::isnan(value))
    s->publish_state(value);
}

void WS80WS90Decoder::dump_config() {
  ESP_LOGCONFIG(TAG, "WS80 / WS90 decoder:");
  if (this->station_id_ == 0) {
    ESP_LOGCONFIG(TAG, "  Station ID: any");
  } else {
    ESP_LOGCONFIG(TAG, "  Station ID: %" PRIu32, this->station_id_);
  }
}

void WS80WS90Decoder::on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) {
  if (packet.empty())
    return;

  ESP_LOGD(TAG, "Raw: %s", format_hex_pretty(packet.data(), packet.size()).c_str());

  Reading r;
  switch (decode(packet.data(), packet.size(), r)) {
    case Result::OTHER_FAMILY:
      ESP_LOGD(TAG, "Noise or other device (family 0x%02X), ignored", packet[0]);
      return;
    case Result::TOO_SHORT:
      ESP_LOGW(TAG, "Possible WS90 packet, but packet_length is too short. Set it to 32");
      return;
    case Result::BAD_CHECKSUM:
      ESP_LOGD(TAG, "Checksum mismatch, packet dropped");
      return;
    case Result::OK:
      break;
  }

  const char *model = r.is_ws90 ? "WS90" : "WS80";
  if (this->station_id_ != 0 && r.station_id != this->station_id_) {
    ESP_LOGI(TAG, "%s, station ID %" PRIu32 ", other station, ignored", model, r.station_id);
    return;
  }

  // The CC1101 driver reads RSSI and frequency offset after the last byte of the packet.
  // A WS80 has stopped sending by then if packet_length is 32, so both would describe noise.
  const bool radio_values_valid = r.is_ws90 || packet.size() <= FRAME_BYTES_WS80;
  if (radio_values_valid) {
    ESP_LOGI(TAG, "%s, station ID %" PRIu32 ", %.0f dBm, offset %.1f kHz, LQI %u", model, r.station_id, rssi,
             freq_offset / 1000.0f, lqi);
  } else {
    ESP_LOGI(TAG, "%s, station ID %" PRIu32 " (set packet_length to 18 for RSSI and offset)", model, r.station_id);
  }
  ESP_LOGD(TAG, "%.1f °C, %.0f %%, wind %.1f m/s, gust %.1f m/s, %.0f°, UV %.1f, %.0f lx, battery %.2f V",
           r.temperature, r.humidity, r.wind_speed, r.wind_gust, r.wind_direction, r.uv_index, r.illuminance,
           r.battery_voltage);
  if (r.is_ws90)
    ESP_LOGD(TAG, "Rain total %.1f mm", r.rain);
  if (!std::isnan(r.pressure))
    ESP_LOGD(TAG, "Pressure %.1f hPa", r.pressure);

  publish_value(this->temperature_, r.temperature);
  publish_value(this->humidity_, r.humidity);
  publish_value(this->wind_speed_, r.wind_speed);
  publish_value(this->wind_gust_, r.wind_gust);
  publish_value(this->wind_direction_, r.wind_direction);
  publish_value(this->uv_index_, r.uv_index);
  publish_value(this->illuminance_, r.illuminance);
  publish_value(this->rain_, r.rain);
  publish_value(this->pressure_, r.pressure);
  publish_value(this->battery_level_, r.battery_level);
  publish_value(this->battery_voltage_, r.battery_voltage);
  if (radio_values_valid) {
    publish_value(this->rssi_, rssi);
    publish_value(this->frequency_offset_, freq_offset / 1000.0f);
  }
}

}  // namespace ws80_ws90_decoder
}  // namespace esphome
