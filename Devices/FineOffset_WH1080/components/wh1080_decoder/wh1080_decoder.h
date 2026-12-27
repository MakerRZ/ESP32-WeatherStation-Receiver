#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// ESPHome component: receives the WH1080 / WH3080 outdoor unit through one CC1101,
// either OOK through remote_receiver or FSK through the packet mode of the CC1101.

#include <vector>

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#ifdef USE_WH1080_FSK
#include "esphome/components/cc1101/cc1101.h"
#else
#include "esphome/components/remote_base/remote_base.h"
#endif

#include "wh1080_protocol.h"

namespace esphome {
namespace wh1080_decoder {

#ifdef USE_WH1080_FSK
class WH1080Decoder : public Component, public cc1101::CC1101Listener {
#else
class WH1080Decoder : public Component, public remote_base::RemoteReceiverListener {
#endif
 public:
  // 0 accepts every station
  void set_station_id(uint8_t id) { this->station_id_ = id; }
  void set_light_sensor_id(uint8_t id) { this->light_sensor_id_ = id; }
  void set_json_output(bool enabled) { this->json_output_ = enabled; }

  void set_temperature_sensor(sensor::Sensor *s) { this->temperature_ = s; }
  void set_humidity_sensor(sensor::Sensor *s) { this->humidity_ = s; }
  void set_rain_sensor(sensor::Sensor *s) { this->rain_ = s; }
  void set_wind_speed_sensor(sensor::Sensor *s) { this->wind_speed_ = s; }
  void set_wind_gust_sensor(sensor::Sensor *s) { this->wind_gust_ = s; }
  void set_wind_direction_sensor(sensor::Sensor *s) { this->wind_direction_ = s; }
  void set_uv_index_sensor(sensor::Sensor *s) { this->uv_index_ = s; }
  void set_illuminance_sensor(sensor::Sensor *s) { this->illuminance_ = s; }
  void set_rssi_sensor(sensor::Sensor *s) { this->rssi_ = s; }
  void set_frequency_offset_sensor(sensor::Sensor *s) { this->frequency_offset_ = s; }
  void set_battery_low_binary_sensor(binary_sensor::BinarySensor *s) { this->battery_low_ = s; }

  float get_setup_priority() const override { return setup_priority::DATA; }
  void dump_config() override;
#ifdef USE_WH1080_FSK
  void on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) override;
#else
  bool on_receive(remote_base::RemoteReceiveData data) override;
#endif

 protected:
  // Returns false if the telegram is a repetition or from another station
  bool handle_(const Reading &r, const uint8_t *frame, size_t len, float rssi);
  void print_json_(const Reading &r, float rssi);

  uint8_t station_id_{0};
  uint8_t light_sensor_id_{0};
  bool json_output_{false};

  uint8_t last_frame_[FRAME_BYTES]{};
  size_t last_length_{0};
  uint32_t last_time_{0};

  sensor::Sensor *temperature_{nullptr};
  sensor::Sensor *humidity_{nullptr};
  sensor::Sensor *rain_{nullptr};
  sensor::Sensor *wind_speed_{nullptr};
  sensor::Sensor *wind_gust_{nullptr};
  sensor::Sensor *wind_direction_{nullptr};
  sensor::Sensor *uv_index_{nullptr};
  sensor::Sensor *illuminance_{nullptr};
  sensor::Sensor *rssi_{nullptr};
  sensor::Sensor *frequency_offset_{nullptr};
  binary_sensor::BinarySensor *battery_low_{nullptr};
};

}  // namespace wh1080_decoder
}  // namespace esphome
