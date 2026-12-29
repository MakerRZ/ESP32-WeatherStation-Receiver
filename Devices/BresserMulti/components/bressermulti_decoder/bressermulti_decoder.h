#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// ESPHome component: receives Bresser 5-in-1, 6-in-1 and 7-in-1 weather
// stations side by side through one CC1101 in packet mode.

#include <string>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/cc1101/cc1101.h"
#include "esphome/components/sensor/sensor.h"

#include "bressermulti_protocol.h"

namespace esphome {
namespace bressermulti_decoder {

// The entities of one station. Entities that are not configured stay nullptr.
class Station {
 public:
  // 0 accepts every station
  void set_station_id(uint32_t id) { this->station_id_ = id; }
  void set_temperature_sensor(sensor::Sensor *s) { this->temperature_ = s; }
  void set_humidity_sensor(sensor::Sensor *s) { this->humidity_ = s; }
  void set_rain_sensor(sensor::Sensor *s) { this->rain_ = s; }
  void set_wind_speed_sensor(sensor::Sensor *s) { this->wind_speed_ = s; }
  void set_wind_gust_sensor(sensor::Sensor *s) { this->wind_gust_ = s; }
  void set_wind_direction_sensor(sensor::Sensor *s) { this->wind_direction_ = s; }
  void set_uv_index_sensor(sensor::Sensor *s) { this->uv_index_ = s; }
  void set_illuminance_sensor(sensor::Sensor *s) { this->illuminance_ = s; }
  void set_rssi_sensor(sensor::Sensor *s) { this->rssi_ = s; }
  void set_link_quality_sensor(sensor::Sensor *s) { this->link_quality_ = s; }
  void set_frequency_offset_sensor(sensor::Sensor *s) { this->frequency_offset_ = s; }
  void set_battery_low_binary_sensor(binary_sensor::BinarySensor *s) { this->battery_low_ = s; }

  bool accepts(uint32_t id) const { return this->station_id_ == 0 || this->station_id_ == id; }
  void publish(const Reading &r, float freq_offset, float rssi, uint8_t lqi);
  void dump_config(const char *name);

 protected:
  uint32_t station_id_{0};
  sensor::Sensor *temperature_{nullptr};
  sensor::Sensor *humidity_{nullptr};
  sensor::Sensor *rain_{nullptr};
  sensor::Sensor *wind_speed_{nullptr};
  sensor::Sensor *wind_gust_{nullptr};
  sensor::Sensor *wind_direction_{nullptr};
  sensor::Sensor *uv_index_{nullptr};
  sensor::Sensor *illuminance_{nullptr};
  sensor::Sensor *rssi_{nullptr};
  sensor::Sensor *link_quality_{nullptr};
  sensor::Sensor *frequency_offset_{nullptr};
  binary_sensor::BinarySensor *battery_low_{nullptr};
};

class BresserMultiDecoder : public Component, public cc1101::CC1101Listener {
 public:
  Station &get_station_5in1() { return this->station_5in1_; }
  Station &get_station_6in1() { return this->station_6in1_; }
  Station &get_station_7in1() { return this->station_7in1_; }

  float get_setup_priority() const override { return setup_priority::DATA; }
  void dump_config() override;
  void on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) override;

 protected:
  Station station_5in1_;
  Station station_6in1_;
  Station station_7in1_;
};

}  // namespace bressermulti_decoder
}  // namespace esphome
