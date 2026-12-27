#pragma once

#include "davis_protocol.h"

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/cc1101/cc1101.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"

#include <vector>

namespace esphome::davis_decoder {

struct RainState {
  uint32_t tips;       // accumulated bucket tips
  uint8_t last_count;  // last counter value sent by the station (0-127)
} __attribute__((packed));

class DavisDecoder : public Component, public cc1101::CC1101Listener {
 public:
  void set_radio(cc1101::CC1101Component *radio) { this->radio_ = radio; }
  void set_transmitter_id(uint8_t id) {
    this->id_ = id;
    this->hopper_.set_id(id);
  }
  void set_rain_per_tip(float mm) { this->rain_per_tip_ = mm; }

  void set_temperature_sensor(sensor::Sensor *s) { this->temperature_ = s; }
  void set_humidity_sensor(sensor::Sensor *s) { this->humidity_ = s; }
  void set_wind_speed_sensor(sensor::Sensor *s) { this->wind_speed_ = s; }
  void set_wind_gust_sensor(sensor::Sensor *s) { this->wind_gust_ = s; }
  void set_wind_direction_sensor(sensor::Sensor *s) { this->wind_direction_ = s; }
  void set_rain_sensor(sensor::Sensor *s) { this->rain_ = s; }
  void set_rain_rate_sensor(sensor::Sensor *s) { this->rain_rate_ = s; }
  void set_uv_index_sensor(sensor::Sensor *s) { this->uv_index_ = s; }
  void set_solar_radiation_sensor(sensor::Sensor *s) { this->solar_radiation_ = s; }
  void set_rssi_sensor(sensor::Sensor *s) { this->rssi_ = s; }
  void set_frequency_offset_sensor(sensor::Sensor *s) { this->frequency_offset_ = s; }
  void set_reception_sensor(sensor::Sensor *s) { this->reception_ = s; }
  void set_battery_low_sensor(binary_sensor::BinarySensor *s) { this->battery_low_ = s; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::LATE; }

  void on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) override;

 protected:
  void tune_();
  void publish_(const davis::Reading &r);
  void handle_rain_(uint8_t count);
  void publish_reception_();

  cc1101::CC1101Component *radio_{nullptr};
  davis::Hopper hopper_;
  uint8_t id_{1};
  float rain_per_tip_{0.2f};
  float correction_hz_{0};  // learned offset between transmitter and receiver crystal
  bool retune_{false};
  bool was_tracking_{false};
  uint32_t reported_received_{0};
  uint32_t reported_expected_{0};

  RainState rain_state_{};
  bool rain_valid_{false};
  ESPPreferenceObject rain_pref_;

  sensor::Sensor *temperature_{nullptr};
  sensor::Sensor *humidity_{nullptr};
  sensor::Sensor *wind_speed_{nullptr};
  sensor::Sensor *wind_gust_{nullptr};
  sensor::Sensor *wind_direction_{nullptr};
  sensor::Sensor *rain_{nullptr};
  sensor::Sensor *rain_rate_{nullptr};
  sensor::Sensor *uv_index_{nullptr};
  sensor::Sensor *solar_radiation_{nullptr};
  sensor::Sensor *rssi_{nullptr};
  sensor::Sensor *frequency_offset_{nullptr};
  sensor::Sensor *reception_{nullptr};
  binary_sensor::BinarySensor *battery_low_{nullptr};
};

}  // namespace esphome::davis_decoder
