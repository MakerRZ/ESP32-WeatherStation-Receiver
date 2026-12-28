#pragma once

#include <cmath>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"

#include "bresser_decoder.h"

namespace bresser {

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

  // Called from "on_packet" in the YAML
  void decode(const std::vector<uint8_t> &packet) {
    Reading r;
    if (bresser::decode(packet, r) != Result::OK)
      return;

    publish_(temperature_sensor_, r.temperature);
    publish_(humidity_sensor_, r.humidity);
    publish_(wind_speed_sensor_, r.wind_speed);
    publish_(wind_gust_sensor_, r.wind_gust);
    publish_(wind_direction_sensor_, r.wind_direction);
    publish_(uv_sensor_, r.uv_index);
    publish_(rain_sensor_, r.rain);

    if (r.battery_low >= 0 && battery_sensor_ != nullptr)
      battery_sensor_->publish_state(r.battery_low != 0);
  }

 protected:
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
