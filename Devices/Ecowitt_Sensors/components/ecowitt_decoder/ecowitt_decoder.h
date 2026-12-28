#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// ESPHome component: receives Ecowitt sensors through one CC1101 in packet mode.

#include <string>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/cc1101/cc1101.h"
#include "esphome/components/sensor/sensor.h"

#include "ecowitt_protocol.h"

namespace esphome {
namespace ecowitt_decoder {

// One entry of the "devices" list
class EcowittDevice {
 public:
  explicit EcowittDevice(SensorType type) : type_(type) {}

  void set_sensor_id(uint32_t id) {
    this->id_ = id;
    this->any_id_ = false;
  }
  void set_channel(int8_t channel) { this->channel_ = channel; }
  void set_sensor(Field field, sensor::Sensor *s) { this->sensors_[field] = s; }
  void set_rssi_sensor(sensor::Sensor *s) { this->rssi_ = s; }
  void set_frequency_offset_sensor(sensor::Sensor *s) { this->frequency_offset_ = s; }
  void set_battery_low_binary_sensor(binary_sensor::BinarySensor *s) { this->battery_low_ = s; }
  void set_raining_binary_sensor(binary_sensor::BinarySensor *s) { this->raining_ = s; }

  SensorType type() const { return this->type_; }
  bool matches(const Reading &r) const;
  void publish(const Reading &r, float rssi, float freq_offset);
  void dump_config() const;

 protected:
  SensorType type_;
  bool any_id_{true};
  uint32_t id_{0};
  int8_t channel_{-1};

  sensor::Sensor *sensors_[FIELD_COUNT]{};
  sensor::Sensor *rssi_{nullptr};
  sensor::Sensor *frequency_offset_{nullptr};
  binary_sensor::BinarySensor *battery_low_{nullptr};
  binary_sensor::BinarySensor *raining_{nullptr};
};

class EcowittDecoder : public Component, public cc1101::CC1101Listener {
 public:
  void set_json_output(bool enabled) { this->json_output_ = enabled; }
  void add_device(EcowittDevice *device) { this->devices_.push_back(device); }

  float get_setup_priority() const override { return setup_priority::DATA; }
  void dump_config() override;
  void on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) override;

 protected:
  void print_json_(const Reading &r, float rssi);

  bool json_output_{false};
  std::vector<EcowittDevice *> devices_;

  // Some sensors send every telegram twice
  uint32_t last_hash_{0};
  uint32_t last_time_{0};
};

}  // namespace ecowitt_decoder
}  // namespace esphome
