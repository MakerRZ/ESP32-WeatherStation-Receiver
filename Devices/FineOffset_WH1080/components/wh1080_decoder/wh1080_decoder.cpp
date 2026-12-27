// SPDX-License-Identifier: GPL-2.0-or-later
#include "wh1080_decoder.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace wh1080_decoder {

static const char *const TAG = "wh1080";

// The outdoor unit repeats each telegram within less than a second
static constexpr uint32_t REPEAT_WINDOW_MS = 1000;

static std::string to_hex(const uint8_t *data, size_t len) {
  std::string out;
  char buf[4];
  for (size_t i = 0; i < len; i++) {
    snprintf(buf, sizeof(buf), i == 0 ? "%02X" : " %02X", data[i]);
    out += buf;
  }
  return out;
}

static void publish_value(sensor::Sensor *s, float value) {
  if (s != nullptr && !std::isnan(value))
    s->publish_state(value);
}

static void add_json(std::string &line, const char *key, float value, int decimals) {
  char buf[48];
  if (std::isnan(value)) {
    snprintf(buf, sizeof(buf), ",\"%s\":null", key);
  } else {
    snprintf(buf, sizeof(buf), ",\"%s\":%.*f", key, decimals, value);
  }
  line += buf;
}

void WH1080Decoder::print_json_(const Reading &r, float rssi) {
  std::string line = "{\"model\":\"wh1080\"";
  if (r.type == Type::WEATHER) {
    line += ",\"type\":\"weather\"";
    add_json(line, "id", r.station_id, 0);
    add_json(line, "temperature", r.temperature, 1);
    add_json(line, "humidity", r.humidity, 0);
    add_json(line, "rain", r.rain, 1);
    add_json(line, "wind_speed", r.wind_speed, 1);
    add_json(line, "wind_gust", r.wind_gust, 1);
    add_json(line, "wind_direction", r.wind_direction, 1);
    line += r.battery_low ? ",\"battery_low\":true" : ",\"battery_low\":false";
  } else if (r.type == Type::LIGHT) {
    line += ",\"type\":\"light\"";
    add_json(line, "id", r.station_id, 0);
    add_json(line, "uv_index", r.uv_index, 0);
    add_json(line, "illuminance", r.illuminance, 0);
  } else {
    char buf[64];
    line += ",\"type\":\"time\"";
    add_json(line, "id", r.station_id, 0);
    snprintf(buf, sizeof(buf), ",\"time\":\"%04d-%02d-%02dT%02d:%02d:%02d\"", r.year, r.month, r.day, r.hour, r.minute,
             r.second);
    line += buf;
  }
  if (!std::isnan(rssi))
    add_json(line, "rssi", rssi, 1);
  line += "}";
  printf("%s\n", line.c_str());
  fflush(stdout);
}

void WH1080Decoder::dump_config() {
  ESP_LOGCONFIG(TAG, "WH1080 decoder:");
#ifdef USE_WH1080_FSK
  ESP_LOGCONFIG(TAG, "  Radio version: FSK");
#else
  ESP_LOGCONFIG(TAG, "  Radio version: OOK");
#endif
  if (this->station_id_ == 0) {
    ESP_LOGCONFIG(TAG, "  Station ID: any");
  } else {
    ESP_LOGCONFIG(TAG, "  Station ID: %u", this->station_id_);
  }
  if (this->light_sensor_id_ != 0)
    ESP_LOGCONFIG(TAG, "  Light sensor ID: %u", this->light_sensor_id_);
  ESP_LOGCONFIG(TAG, "  JSON output: %s", YESNO(this->json_output_));
}

bool WH1080Decoder::handle_(const Reading &r, const uint8_t *frame, size_t len, float rssi) {
  const uint32_t now = millis();
  const bool repeated = len == this->last_length_ && now - this->last_time_ < REPEAT_WINDOW_MS &&
                        memcmp(frame, this->last_frame_, len) == 0;
  memcpy(this->last_frame_, frame, len);
  this->last_length_ = len;
  this->last_time_ = now;
  if (repeated)
    return false;

  ESP_LOGD(TAG, "Raw: %s", to_hex(frame, len).c_str());

  const bool light = r.type == Type::LIGHT;
  const uint8_t wanted = light ? this->light_sensor_id_ : this->station_id_;
  const char *const label = light ? "Light sensor" : "Station";
  if (wanted != 0 && r.station_id != wanted) {
    ESP_LOGI(TAG, "%s ID %u, other station, ignored", label, r.station_id);
    return false;
  }
  if (r.type == Type::TIME) {
    ESP_LOGI(TAG, "%s ID %u, %s time %04d-%02d-%02d %02d:%02d:%02d", label, r.station_id, r.dcf77 ? "DCF77" : "radio",
             r.year, r.month, r.day, r.hour, r.minute, r.second);
  } else {
    ESP_LOGI(TAG, "%s ID %u", label, r.station_id);
  }

  if (this->json_output_)
    this->print_json_(r, rssi);

  publish_value(this->temperature_, r.temperature);
  publish_value(this->humidity_, r.humidity);
  publish_value(this->rain_, r.rain);
  publish_value(this->wind_speed_, r.wind_speed);
  publish_value(this->wind_gust_, r.wind_gust);
  publish_value(this->wind_direction_, r.wind_direction);
  publish_value(this->uv_index_, r.uv_index);
  publish_value(this->illuminance_, r.illuminance);
  publish_value(this->rssi_, rssi);
  if (r.type == Type::WEATHER && this->battery_low_ != nullptr)
    this->battery_low_->publish_state(r.battery_low);
  return true;
}

#ifdef USE_WH1080_FSK

void WH1080Decoder::on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) {
  Reading r;
  if (!decode(packet.data(), packet.size(), true, r)) {
    ESP_LOGD(TAG, "Noise or other device: %s, %.0f dBm", to_hex(packet.data(), packet.size()).c_str(), rssi);
    return;
  }
  const size_t len = r.type == Type::LIGHT ? LIGHT_FRAME_BYTES : FRAME_BYTES;
  if (!this->handle_(r, packet.data(), len, rssi))
    return;
  ESP_LOGD(TAG, "%.0f dBm, LQI %u, offset %.1f kHz", rssi, lqi, freq_offset / 1000.0f);
  publish_value(this->frequency_offset_, freq_offset / 1000.0f);
}

#else

bool WH1080Decoder::on_receive(remote_base::RemoteReceiveData data) {
  PulseDecoder pulses;
  Reading r;
  bool found = false;
  uint16_t longest = 0;
  const int32_t size = data.size();
  for (int32_t i = 0; i < size; i++) {
    if (pulses.feed(data[i], r)) {
      found = true;
      this->handle_(r, pulses.frame(), pulses.frame_length(), NAN);
    }
    if (pulses.bits() > longest)
      longest = pulses.bits();
  }
  // Helps to tell "wrong frequency" from "weak signal"
  if (!found && longest >= 24)
    ESP_LOGD(TAG, "Damaged telegram, only %u matching bits in a row", longest);
  return found;
}

#endif

}  // namespace wh1080_decoder
}  // namespace esphome
