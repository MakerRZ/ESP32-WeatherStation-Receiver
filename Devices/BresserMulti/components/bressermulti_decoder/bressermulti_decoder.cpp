// SPDX-License-Identifier: GPL-2.0-or-later
#include "bressermulti_decoder.h"

#include <cinttypes>
#include <cmath>

#include "esphome/core/log.h"

namespace esphome {
namespace bressermulti_decoder {

static const char *const TAG = "bressermulti";

static void publish_value(sensor::Sensor *s, float value) {
  if (s != nullptr && !std::isnan(value))
    s->publish_state(value);
}

static void log_value(const char *name, const char *label, float value, int decimals, const char *unit) {
  if (!std::isnan(value))
    ESP_LOGI(TAG, "%s: %s %.*f%s", name, label, decimals, value, unit);
}

static void log_reading(const char *name, const Reading &r) {
  log_value(name, "temperature", r.temperature, 1, " °C");
  log_value(name, "humidity", r.humidity, 0, " %");
  log_value(name, "rain total", r.rain, 1, " mm");
  log_value(name, "wind speed", r.wind_speed, 1, " m/s");
  log_value(name, "wind gust", r.wind_gust, 1, " m/s");
  log_value(name, "wind direction", r.wind_direction, 0, "°");
  log_value(name, "UV index", r.uv_index, 1, "");
  log_value(name, "illuminance", r.illuminance, 0, " lx");
  if (r.has_battery)
    ESP_LOGI(TAG, "%s: battery %s", name, r.battery_low ? "low" : "ok");
}

void Station::publish(const Reading &r, float freq_offset, float rssi, uint8_t lqi) {
  publish_value(this->temperature_, r.temperature);
  publish_value(this->humidity_, r.humidity);
  publish_value(this->rain_, r.rain);
  publish_value(this->wind_speed_, r.wind_speed);
  publish_value(this->wind_gust_, r.wind_gust);
  publish_value(this->wind_direction_, r.wind_direction);
  publish_value(this->uv_index_, r.uv_index);
  publish_value(this->illuminance_, r.illuminance);
  publish_value(this->rssi_, rssi);
  publish_value(this->link_quality_, lqi);
  publish_value(this->frequency_offset_, freq_offset / 1000.0f);
  if (this->battery_low_ != nullptr && r.has_battery)
    this->battery_low_->publish_state(r.battery_low);
}

void Station::dump_config(const char *name) {
  if (this->station_id_ != 0) {
    ESP_LOGCONFIG(TAG, "  %s station ID: 0x%" PRIX32, name, this->station_id_);
  } else {
    ESP_LOGCONFIG(TAG, "  %s station ID: any", name);
  }
}

void BresserMultiDecoder::dump_config() {
  ESP_LOGCONFIG(TAG, "Bresser 5-in-1 / 6-in-1 / 7-in-1 decoder:");
  this->station_5in1_.dump_config("5-in-1");
  this->station_6in1_.dump_config("6-in-1");
  this->station_7in1_.dump_config("7-in-1");
}

void BresserMultiDecoder::on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) {
  if (packet.size() < FRAME_BYTES)
    return;

  Reading r;
  if (!decode(packet.data(), r)) {
    // Noise matches the 16-bit sync word every few seconds, so this is normal.
    ESP_LOGD(TAG, "Noise, other device or damaged packet, ignored (%.0f dBm)", rssi);
    return;
  }

  Station *station;
  const char *name;
  switch (r.protocol) {
    case Protocol::BRESSER_5IN1:
      station = &this->station_5in1_;
      name = "5-in-1";
      break;
    case Protocol::BRESSER_6IN1:
      station = &this->station_6in1_;
      name = "6-in-1";
      break;
    default:
      station = &this->station_7in1_;
      name = "7-in-1";
      break;
  }

  const char *note = "";
  if (!r.weather) {
    note = ", not a weather station, ignored";
  } else if (!station->accepts(r.station_id)) {
    note = ", other station, ignored";
  }
  ESP_LOGI(TAG, "%s: station 0x%" PRIX32 ", type %u, %.1f dBm, LQI %u, offset %.1f kHz%s", name, r.station_id, r.type,
           rssi, lqi, freq_offset / 1000.0f, note);
  if (*note != '\0')
    return;

  log_reading(name, r);
  station->publish(r, freq_offset, rssi, lqi);
}

}  // namespace bressermulti_decoder
}  // namespace esphome
