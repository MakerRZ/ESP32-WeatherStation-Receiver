#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// ESPHome component: receives WS80 and WS90 outdoor units through one CC1101 in packet mode.

#include <vector>

#include "esphome/core/component.h"
#include "esphome/components/cc1101/cc1101.h"
#include "esphome/components/sensor/sensor.h"

#include "ws80_ws90_protocol.h"

namespace esphome {
namespace ws80_ws90_decoder {

class WS80WS90Decoder : public Component, public cc1101::CC1101Listener {
 public:
  // 0 accepts every station
  void set_station_id(uint32_t id) { this->station_id_ = id; }

  void set_temperature_sensor(sensor::Sensor *s) { this->temperature_ = s; }
  void set_humidity_sensor(sensor::Sensor *s) { this->humidity_ = s; }
  void set_wind_speed_sensor(sensor::Sensor *s) { this->wind_speed_ = s; }
  void set_wind_gust_sensor(sensor::Sensor *s) { this->wind_gust_ = s; }
  void set_wind_direction_sensor(sensor::Sensor *s) { this->wind_direction_ = s; }
  void set_uv_index_sensor(sensor::Sensor *s) { this->uv_index_ = s; }
  void set_illuminance_sensor(sensor::Sensor *s) { this->illuminance_ = s; }
  void set_rain_sensor(sensor::Sensor *s) { this->rain_ = s; }
  void set_pressure_sensor(sensor::Sensor *s) { this->pressure_ = s; }
  void set_battery_level_sensor(sensor::Sensor *s) { this->battery_level_ = s; }
  void set_battery_voltage_sensor(sensor::Sensor *s) { this->battery_voltage_ = s; }
  void set_rssi_sensor(sensor::Sensor *s) { this->rssi_ = s; }
  void set_frequency_offset_sensor(sensor::Sensor *s) { this->frequency_offset_ = s; }

  float get_setup_priority() const override { return setup_priority::DATA; }
  void dump_config() override;
  void on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) override;

 protected:
  uint32_t station_id_{0};

  sensor::Sensor *temperature_{nullptr};
  sensor::Sensor *humidity_{nullptr};
  sensor::Sensor *wind_speed_{nullptr};
  sensor::Sensor *wind_gust_{nullptr};
  sensor::Sensor *wind_direction_{nullptr};
  sensor::Sensor *uv_index_{nullptr};
  sensor::Sensor *illuminance_{nullptr};
  sensor::Sensor *rain_{nullptr};
  sensor::Sensor *pressure_{nullptr};
  sensor::Sensor *battery_level_{nullptr};
  sensor::Sensor *battery_voltage_{nullptr};
  sensor::Sensor *rssi_{nullptr};
  sensor::Sensor *frequency_offset_{nullptr};
};

}  // namespace ws80_ws90_decoder
}  // namespace esphome
