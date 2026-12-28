// SPDX-License-Identifier: GPL-2.0-or-later
#include "bresser7in1_decoder.h"

#include <cinttypes>
#include <cmath>

#include "esphome/core/log.h"

namespace esphome {
namespace bresser7in1_decoder {

static const char *const TAG = "bresser7in1";

static void publish_value(sensor::Sensor *s, float value) {
  if (s != nullptr && !std::isnan(value))
    s->publish_state(value);
}

static void log_value(const char *label, float value, int decimals, const char *unit) {
  if (!std::isnan(value))
    ESP_LOGI(TAG, "  %s %.*f%s", label, decimals, value, unit);
}

void Bresser7in1Decoder::dump_config() {
  ESP_LOGCONFIG(TAG, "Bresser 7-in-1 decoder:");
  if (this->station_id_ == 0) {
    ESP_LOGCONFIG(TAG, "  Station ID: any");
  } else {
    ESP_LOGCONFIG(TAG, "  Station ID: 0x%04" PRIX32, this->station_id_);
  }
}

void Bresser7in1Decoder::on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) {
  if (packet.size() < FRAME_BYTES)
    return;

  Reading r;
  switch (decode(packet.data(), r)) {
    case Result::BAD_CHECKSUM:
      // Noise matches the 16-bit sync word every now and then, so this is normal.
      ESP_LOGD(TAG, "Noise, other device or damaged packet, ignored (%.0f dBm)", rssi);
      return;
    case Result::OTHER_SENSOR:
      ESP_LOGD(TAG, "Other Bresser sensor (type %u), ignored", r.type);
      return;
    case Result::OK:
      break;
  }

  if (this->station_id_ != 0 && r.station_id != this->station_id_) {
    ESP_LOGI(TAG, "Station ID 0x%04" PRIX32 ", other station, ignored", r.station_id);
    return;
  }
  ESP_LOGI(TAG, "Station ID 0x%04" PRIX32 ", %.1f dBm, LQI %u, offset %.1f kHz", r.station_id, rssi, lqi,
           freq_offset / 1000.0f);
  log_value("temperature", r.temperature, 1, " °C");
  log_value("humidity", r.humidity, 0, " %");
  log_value("wind speed", r.wind_speed, 1, " m/s");
  log_value("wind gust", r.wind_gust, 1, " m/s");
  log_value("wind direction", r.wind_direction, 0, "°");
  log_value("rain total", r.rain, 1, " mm");
  log_value("UV index", r.uv_index, 1, "");
  log_value("illuminance", r.illuminance, 0, " lx");
  ESP_LOGI(TAG, "  battery %s", r.battery_low ? "low" : "ok");

  publish_value(this->temperature_, r.temperature);
  publish_value(this->humidity_, r.humidity);
  publish_value(this->wind_speed_, r.wind_speed);
  publish_value(this->wind_gust_, r.wind_gust);
  publish_value(this->wind_direction_, r.wind_direction);
  publish_value(this->rain_, r.rain);
  publish_value(this->uv_index_, r.uv_index);
  publish_value(this->illuminance_, r.illuminance);
  publish_value(this->rssi_, rssi);
  publish_value(this->link_quality_, lqi);
  publish_value(this->frequency_offset_, freq_offset / 1000.0f);
  if (this->battery_low_ != nullptr)
    this->battery_low_->publish_state(r.battery_low);
}

}  // namespace bresser7in1_decoder
}  // namespace esphome
