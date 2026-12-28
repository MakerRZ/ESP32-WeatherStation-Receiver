#pragma once

#include <cinttypes>
#include <cmath>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/core/log.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"

#include "bresser_decoder.h"

namespace bresser {

static const char *const TAG = "bresser";

class BresserComponent : public esphome::Component {
 public:
  void set_temperature_sensor(esphome::sensor::Sensor *s) {
    temperature_sensor_ = s;
  }

  void set_humidity_sensor(esphome::sensor::Sensor *s) {
    humidity_sensor_ = s;
  }

  void set_wind_speed_sensor(esphome::sensor::Sensor *s) {
    wind_speed_sensor_ = s;
  }

  void set_wind_gust_sensor(esphome::sensor::Sensor *s) {
    wind_gust_sensor_ = s;
  }

  void set_wind_direction_sensor(esphome::sensor::Sensor *s) {
    wind_direction_sensor_ = s;
  }

  void set_rain_sensor(esphome::sensor::Sensor *s) {
    rain_sensor_ = s;
  }

  void set_uv_sensor(esphome::sensor::Sensor *s) {
    uv_sensor_ = s;
  }

  void set_battery_sensor(esphome::binary_sensor::BinarySensor *s) {
    battery_sensor_ = s;
  }

  // Called from "on_packet" in the YAML. Returns true for a valid telegram of a
  // weather station, false for noise and other devices.
  bool decode(const std::vector<uint8_t> &packet) {
    Reading r;
    switch (bresser::decode(packet, r)) {
      case Result::OK:
        break;
      case Result::TOO_SHORT:
        ESP_LOGW(TAG, "Packet too short, set packet_length to at least %u", (unsigned) FRAME_BYTES);
        return false;
      case Result::OTHER_SENSOR:
        ESP_LOGD(TAG, "Other Bresser sensor, ignored");
        return false;
      default:
        ESP_LOGD(TAG, "Noise or damaged packet, ignored");
        return false;
    }
    log_(r);

    publish_(temperature_sensor_, r.temperature);
    publish_(humidity_sensor_, r.humidity);
    publish_(wind_speed_sensor_, r.wind_speed);
    publish_(wind_gust_sensor_, r.wind_gust);
    publish_(wind_direction_sensor_, r.wind_direction);
    publish_(uv_sensor_, r.uv_index);
    publish_(rain_sensor_, r.rain);

    if (r.battery_low >= 0 && battery_sensor_ != nullptr)
      battery_sensor_->publish_state(r.battery_low != 0);
    return true;
  }

 protected:
  // Temperature and rain are sent in turns, wind is part of every telegram.
  // A value that is not valid is shown as "nan".
  static void log_(const Reading &r) {
    ESP_LOGI(TAG, "Station ID 0x%08" PRIX32 ", wind %.1f m/s, gust %.1f m/s, %.0f°", r.station_id, r.wind_speed,
             r.wind_gust, r.wind_direction);
    if (!std::isnan(r.rain))
      ESP_LOGI(TAG, "Rain total %.1f mm", r.rain);
    if (!std::isnan(r.temperature))
      ESP_LOGI(TAG, "%.1f °C, %.0f %%, battery %s", r.temperature, r.humidity, r.battery_low > 0 ? "low" : "ok");
    if (!std::isnan(r.uv_index))
      ESP_LOGI(TAG, "UV index %.1f", r.uv_index);
  }

  static void publish_(esphome::sensor::Sensor *s, float value) {
    if (s != nullptr && !std::isnan(value))
      s->publish_state(value);
  }

  esphome::sensor::Sensor *temperature_sensor_{nullptr};
  esphome::sensor::Sensor *humidity_sensor_{nullptr};
  esphome::sensor::Sensor *wind_speed_sensor_{nullptr};
  esphome::sensor::Sensor *wind_gust_sensor_{nullptr};
  esphome::sensor::Sensor *wind_direction_sensor_{nullptr};
  esphome::sensor::Sensor *rain_sensor_{nullptr};
  esphome::sensor::Sensor *uv_sensor_{nullptr};

  esphome::binary_sensor::BinarySensor *battery_sensor_{nullptr};
};

}  // namespace bresser
